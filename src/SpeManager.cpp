/******************************************************************************
 * Copyright (c) 2026. All rights reserved.
 * SPE Manager Implementation
 *
 * Description: ARM SPE hardware management implementation using libkperf
 ******************************************************************************/
#include <pmu.h>
#include <iostream>
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <cstdlib>
#include <ctime>
#include <cerrno>
#include "../include/SpeManager.h"

using namespace std;

SpeManager::~SpeManager()
{
    if (currentState != SPE_STOPPED) {
        DisableSampling();
    }

    // Free current PmuData if exists
    ClearData();

    // Close libkperf session if open
    if (pmuTaskId != -1) {
        PmuClose(pmuTaskId);
        pmuTaskId = -1;
    }

    // Free allocated pidList memory
    if (pmuAttr.pidList != nullptr) {
        delete[] pmuAttr.pidList;
        pmuAttr.pidList = nullptr;
    }

    // Free allocated cpuList memory if any
    if (pmuAttr.cpuList != nullptr) {
        delete[] pmuAttr.cpuList;
        pmuAttr.cpuList = nullptr;
    }
}

bool SpeManager::Init(const Config& config)
{
    appConfig = config;
    currentState = SPE_STOPPED;
    pmuTaskId = -1;
    currentPmuData = nullptr;
    currentSampleCount = 0;

    // Configure SPE parameters
    speConfig.samplingPeriod = config.samplingPeriod;
    speConfig.minLatency = 10;  // Default 10ns
    speConfig.enableTS = true;
    speConfig.enablePA = true;

    // Configure PMU attributes for SPE sampling
    errno_t ret = memset_s(&pmuAttr, sizeof(pmuAttr), 0, sizeof(pmuAttr));
    if (ret != 0) {
        std::cerr << "Failed to initialize pmuAttr" << std::endl;
        return false;
    }

    // For SPE sampling, evtList should be NULL
    pmuAttr.evtList = nullptr;
    pmuAttr.numEvt = 0;

    // Configure process/CPU monitoring
    if (config.targetPid > 0) {
        // Monitor specific process
        pmuAttr.pidList = new int[1]; // support multiple processes
        pmuAttr.pidList[0] = config.targetPid;
        pmuAttr.numPid = 1;
        pmuAttr.cpuList = nullptr;
        pmuAttr.numCpu = 0;
    } else {
        // Monitor all processes on all CPUs
        pmuAttr.pidList = nullptr;
        pmuAttr.numPid = 0;
        pmuAttr.cpuList = nullptr;
        pmuAttr.numCpu = 0;
    }

    // Configure SPE-specific settings
    pmuAttr.period = config.samplingPeriod;
    pmuAttr.useFreq = 0;  // Use period, not frequency
    pmuAttr.excludeUser = config.includeUser ? 0 : 1;
    pmuAttr.excludeKernel = config.includeKernel ? 0 : 1;
    pmuAttr.symbolMode = NO_SYMBOL_RESOLVE;  // We don't need symbol resolution for heat analysis
    pmuAttr.callStack = 0;  // Don't collect call stacks

    // SPE data filter - collect load/store operations
    pmuAttr.dataFilter = SPE_DATA_ALL;

    // SPE event filter - collect retired events
    pmuAttr.evFilter = SPE_EVENT_RETIRED;

    // Minimum latency filter
    pmuAttr.minLatency = speConfig.minLatency;

    // Initialize libkperf session
    if (!InitPmuSession()) {
        HandleError("Failed to initialize SPE PMU session");
        return false;
    }

    if (appConfig.verbose) {
        LogSpeEvent("SPE manager initialized successfully");
    }

    return true;
}

bool SpeManager::EnableSampling()
{
    if (currentState == SPE_RUNNING) {
        if (appConfig.verbose) {
            LogSpeEvent("SPE is already running");
        }
        return true;
    }

    currentState = SPE_STARTING;

    // Enable PMU collection
    if (PmuEnable(pmuTaskId) != 0) {
        currentState = SPE_ERROR;
        HandleError("Failed to enable SPE profiling with libkperf");
        return false;
    }

    currentState = SPE_RUNNING;

    if (appConfig.verbose) {
        LogSpeEvent("SPE sampling started");
    }

    return true;
}

bool SpeManager::DisableSampling()
{
    if (currentState == SPE_STOPPED) {
        return true;
    }

    currentState = SPE_STOPPING;

    // Disable PMU collection
    if (pmuTaskId != -1 && PmuDisable(pmuTaskId) != 0) {
        HandleError("Failed to stop SPE profiling");
        // Continue with stop process even if failed
    }

    currentState = SPE_STOPPED;

    if (appConfig.verbose) {
        LogSpeEvent("SPE sampling stopped");
    }

    return true;
}

size_t SpeManager::CollectSamples(size_t maxSamples)
{
    if (pmuTaskId == -1) {
        if (appConfig.verbose) {
            LogSpeEvent("Cannot collect samples - invalid task ID");
        }
        return 0;
    }

    // Allow reading data even if sampling has stopped, as buffer may contain collected data
    if (currentState != SPE_RUNNING && currentState != SPE_STOPPED) {
        if (appConfig.verbose) {
            LogSpeEvent("Cannot collect samples - SPE not in valid state for reading");
        }
        return 0;
    }

    if (appConfig.verbose) {
        LogSpeEvent("Starting SPE sample collection...");
    }

    // Free previous data before reading new data
    ClearData();

    // Read samples from libkperf
    struct PmuData* samples = nullptr;
    int sampleCount = PmuRead(pmuTaskId, &samples);

    LogSampleCollectionResult(sampleCount);
    
    if (sampleCount == 0) {
        LogNoSamplesDiagnostics();
    }

    if (sampleCount <= 0) {
        LogSampleCollectionError(sampleCount);
        return 0;
    }

    // Store the PmuData directly without copying
    currentPmuData = samples;
    currentSampleCount = sampleCount;

    // Process the samples to update statistics
    size_t processed = ProcessPmuSamples(samples, sampleCount, maxSamples);

    UpdateStats();

    if (appConfig.verbose) {
        LogSpeEvent("Successfully collected " + to_string(processed) + " SPE samples");
        LogSpeEvent("Total samples in current data: " + to_string(currentSampleCount));
    }

    return processed;
}

void SpeManager::ClearData()
{
    if (currentPmuData != nullptr) {
        PmuDataFree(currentPmuData);
        currentPmuData = nullptr;
        currentSampleCount = 0;
        
        if (appConfig.verbose) {
            LogSpeEvent("Freed previous PmuData");
        }
    }
}

bool SpeManager::CheckHardwareSupport()
{
    return access("/sys/bus/event_source/devices/arm_spe_0", F_OK) == 0;
}

bool SpeManager::CheckPermissions()
{
    // Check if running as root user
    if (getuid() != 0) {
        cerr << "Warning: Running as non-root user (uid=" << getuid() << ")" << endl;
        cerr << "SPE may require root privileges for system-wide monitoring" << endl;
    }

    return true;
}

bool SpeManager::InitPmuSession()
{
    if (appConfig.verbose) {
        LogSpeEvent("Initializing SPE hardware");
    }

    // Initialize libkperf PMU session for SPE
    pmuTaskId = PmuOpen(SPE_SAMPLING, &pmuAttr);
    if (pmuTaskId < 0) {
        HandleError("Failed to open SPE session with libkperf: " + to_string(pmuTaskId));
        return false;
    }

    if (appConfig.verbose) {
        LogSpeEvent("SPE session opened successfully (task_id=" + to_string(pmuTaskId) + ")");
    }

    return true;
}

size_t SpeManager::ProcessPmuSamples(struct PmuData* samples, int sampleCount, size_t maxSamples)
{
    if (!samples || sampleCount <= 0) {
        return 0;
    }

    size_t processed = 0;
    size_t limit = (maxSamples > 0) ? min(static_cast<size_t>(sampleCount), maxSamples) : sampleCount;

    for (size_t i = 0; i < limit; i++) {
        struct PmuData& sample = samples[i];

        // Verify this is a valid SPE sample with extension data
        if (!sample.ext || !sample.ext->va) {
            stats.droppedSamples++;
            continue;
        }

        processed++;
    }

    return processed;
}

void SpeManager::UpdateStats()
{
    stats.totalRecords++;
    stats.validSamples = currentSampleCount;
    stats.totalSamples = stats.validSamples + stats.droppedSamples;

    if (stats.totalSamples > 0) {
        stats.avgSampleRate = static_cast<double>(stats.validSamples) / stats.totalSamples;
    }
}

void SpeManager::HandleError(const string& error)
{
    cerr << "SPE error: " << error << endl;
    currentState = SPE_ERROR;
}

void SpeManager::LogSampleCollectionResult(int sampleCount) const
{
    if (!appConfig.verbose) {
        return;
    }
    
    LogSpeEvent("PmuRead returned " + to_string(sampleCount) + " samples");
}

void SpeManager::LogNoSamplesDiagnostics() const
{
    if (!appConfig.verbose) {
        return;
    }
    
    LogSpeEvent("Possible reasons for no samples:");
    LogSpeEvent("  1. SPE hardware may not be generating events");
    LogSpeEvent("  2. Sample period (" + to_string(speConfig.samplingPeriod) + ") may be too high");
    LogSpeEvent("  3. Memory activity may be insufficient");
    LogSpeEvent("  4. libkperf configuration may need adjustment");

    // Try to get some system information
    if (access("/proc/sys/kernel/perf_event_paranoid", R_OK) == 0) {
        ifstream paranoid("/proc/sys/kernel/perf_event_paranoid");
        int level;
        paranoid >> level;
        LogSpeEvent("  Current perf_event_paranoid level: " + to_string(level));
    }
}

void SpeManager::LogSampleCollectionError(int sampleCount) const
{
    if (sampleCount < 0) {
        LogSpeEvent("Error reading SPE samples: " + to_string(sampleCount));
        LogSpeEvent("This could indicate a libkperf error or permission issue");
    } else if (appConfig.verbose) {
        LogSpeEvent("No SPE samples available in this cycle");
    }
}

void SpeManager::LogSpeEvent(const string& event) const
{
    if (appConfig.verbose) {
        cout << "[SPE] " << event << " (State: " << StateToString(currentState) << ")" << endl;
    }
}

string SpeManager::StateToString(SpeState state) const
{
    switch (state) {
        case SPE_STOPPED: return "Stopped";
        case SPE_STARTING: return "Starting";
        case SPE_RUNNING: return "Running";
        case SPE_STOPPING: return "Stopping";
        case SPE_ERROR: return "Error";
        default: return "Unknown";
    }
}