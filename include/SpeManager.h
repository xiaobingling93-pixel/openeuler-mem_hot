/******************************************************************************
 * Copyright (c) 2026. All rights reserved.
 * SPE Manager for Memory Heat Analysis
 *
 * Description: ARM SPE hardware sampling and data collection management
 ******************************************************************************/
#ifndef SPE_MGR_H
#define SPE_MGR_H

#include <pmu.h>
#include <vector>
#include <cstdint>
#include "CLI.h"

using namespace std;

// SPE sampling state
using SpeState = int;
constexpr SpeState SPE_STOPPED = 0;     // Sampling stopped
constexpr SpeState SPE_STARTING = 1;    // Starting sampling
constexpr SpeState SPE_RUNNING = 2;     // Sampling running
constexpr SpeState SPE_STOPPING = 3;    // Stopping sampling
constexpr SpeState SPE_ERROR = 4;       // Error state

// SPE configuration
struct SpeConfig {
    uint32_t samplingPeriod = 2048;  // Sampling period
    uint32_t minLatency = 10;        // Minimum latency (ns)
    bool enableTS = true;            // Enable timestamp
    bool enablePA = true;            // Enable physical address
};

// SPE statistics
struct SpeStats {
    uint64_t totalRecords = 0;       // Total record count
    uint64_t validSamples = 0;       // Valid sample count
    uint64_t droppedSamples = 0;     // Dropped sample count
    uint64_t totalSamples = 0;       // Total sample count
    double avgSampleRate = 0.0;      // Average sample rate
};

// SPE Manager
class SpeManager {
public:
    SpeManager() = default;
    ~SpeManager();

    /**
     * Initialize SPE manager
     * @param config Application configuration
     * @return true if initialization succeeds
     */
    bool Init(const Config& config);

    /**
     * Start SPE sampling
     * @return true if start succeeds
     */
    bool EnableSampling();

    /**
     * Stop SPE sampling
     * @return true if stop succeeds
     */
    bool DisableSampling();

    /**
     * Collect sample data
     * @param maxSamples Maximum sample count (0=all)
     * @return Number of collected samples
     */
    size_t CollectSamples(size_t maxSamples = 0);

    /**
     * Get current PmuData samples
     * @return Pointer to PmuData array
     */
    const struct PmuData* GetPmuData() const { return currentPmuData; }

    /**
     * Get current sample count
     * @return Number of samples in current PmuData
     */
    int GetCurrentSampleCount() const { return currentSampleCount; }

    /**
     * Clear current data and free memory
     */
    void ClearData();

    /**
     * Get SPE state
     * @return Current SPE state
     */
    SpeState GetState() const { return currentState; }

    /**
     * Get statistics information
     * @return SPE statistics information
     */
    const SpeStats& GetStats() const { return stats; }

    /**
     * Check SPE hardware support
     * @return true if hardware supports SPE
     */
    static bool CheckHardwareSupport();

    /**
     * Check SPE permissions
     * @return true if has sufficient permissions
     */
    static bool CheckPermissions();

private:
    // Configuration and state
    SpeConfig speConfig;
    Config appConfig;
    SpeState currentState = SPE_STOPPED;

    // libkperf integration
    int pmuTaskId = -1;              // PMU task ID from libkperf
    struct PmuAttr pmuAttr;          // PMU attributes for SPE configuration

    // Data management - direct PmuData pointer
    struct PmuData* currentPmuData = nullptr;  // Current PmuData from libkperf
    int currentSampleCount = 0;                // Number of samples in current data

    // Statistics information
    SpeStats stats;

    // Internal methods
    bool InitPmuSession();
    void UpdateStats();
    void HandleError(const string& error);

    // Data processing
    size_t ProcessPmuSamples(struct PmuData* samples, int sampleCount, size_t maxSamples);

    // Debug and logging
    void LogSpeEvent(const string& event) const;
    string StateToString(SpeState state) const;
    
    // Sample collection validation and debugging
    void LogSampleCollectionResult(int sampleCount) const;
    void LogNoSamplesDiagnostics() const;
    void LogSampleCollectionError(int sampleCount) const;
};

#endif // SPE_MGR_H