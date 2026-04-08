/******************************************************************************
 * Copyright (c) 2026. All rights reserved.
 * Command Line Interface Implementation
 *
 * Description: Command line argument parsing implementation
 ******************************************************************************/
#include "CLI/CLI.hpp"
#include <iostream>
#include <sstream>
#include <algorithm>
#include "../include/CLI.h"

using namespace std;

Config CLI::ParseArgs(const vector<string>& args)
{
    Config config;  // Initialize with default values

    ::CLI::App app{"Memory Heat Analysis Tool\nARM SPE-based memory page heat identification and analysis"};
    app.set_help_flag("-h,--help", "Show help information");

    // Basic Options
    app.add_option("-t,--time", config.samplingDuration, "Sampling duration");
    app.add_option("-o,--output", config.outputFile, "Output file");
    app.add_option("-p,--period", config.samplingPeriod, "SPE sampling period");
    app.add_option("-T,--total-time", config.totalRunTime, "Total runtime (0=single run)");

    // Analysis Scope
    auto kernelOnly = app.add_flag("-k,--kernel-only", "Analyze kernel space access only");
    auto userOnly = app.add_flag("-u,--user-only", "Analyze user space access only");
    app.add_option("-n,--top", config.topPagesCount, "Number of TOP pages to display");

    // Running Modes
    app.add_flag("-v,--verbose", config.verbose, "Verbose output mode");
    app.add_flag("-c,--continuous", "Continuous monitoring mode");
    app.add_flag("-C,--compact", config.compactOutput, "Compact output format");
    app.add_option("-i,--interval", config.displayInterval, "Display interval");
    app.add_flag("-M", "Placeholder M");

    // Algorithm Parameters
    app.add_option("-a,--alpha", config.emaAlpha, "EMA smoothing factor");

    // Memory Management
    app.add_flag("-m,--memory", config.enableMemMgmt, "Enable memory management analysis");
    app.add_option("-P,--promote-threshold", config.promotionThreshold, "Promotion threshold");
    app.add_option("-D,--demote-threshold", config.demotionThreshold, "Demotion threshold");

    vector<string> argsCopy = args;
    if (!argsCopy.empty()) {
        app.name(argsCopy.front());
        argsCopy.erase(argsCopy.begin());
    }
    std::reverse(argsCopy.begin(), argsCopy.end());

    try {
        app.parse(argsCopy);
    } catch (const ::CLI::ParseError &e) {
        cerr << e.what() << endl;
        config.showHelp = true;
        return config;
    }

    if (*kernelOnly) {
        config.includeKernel = true;
        config.includeUser = false;
    } else if (*userOnly) {
        config.includeKernel = false;
        config.includeUser = true;
    }

    return config;
}

void CLI::ShowHelp(const char* programName) const
{
    cout << "Memory Heat Analysis Tool\n";
    cout << "ARM SPE-based memory page heat identification and analysis\n\n";

    cout << "Usage: " << programName << " [options]\n\n";

    cout << "Basic Options:\n";
    cout << "  -h, --help                Show help information\n";
    cout << "  -t, --time <seconds>      Sampling duration (default: "
        << Config::defaultSamplingDuration << " seconds)\n";
    cout << "  -o, --output <file>       Output file (default: "
        << Config::defaultOutputFile << ")\n";
    cout << "  -p, --period <period>     SPE sampling period (default: "
        << Config::defaultSamplingPeriod << ")\n";
    cout << "  -T, --total-time <sec>    Total runtime (0=single run)\n\n";

    cout << "Analysis Scope:\n";
    cout << "  -k, --kernel-only         Analyze kernel space access only\n";
    cout << "  -u, --user-only           Analyze user space access only\n";
    cout << "  -n, --top <count>         Number of TOP pages to display (default: "
        << Config::defaultTopPages << ")\n\n";

    cout << "Running Modes:\n";
    cout << "  -v, --verbose             Verbose output mode\n";
    cout << "  -c, --continuous          Continuous monitoring mode\n";
    cout << "  -C, --compact             Compact output format\n";
    cout << "  -i, --interval <sec>      Display interval (default: "
        << Config::defaultDisplayInterval << " seconds)\n\n";

    cout << "Algorithm Parameters:\n";
    cout << "  -a, --alpha <value>       EMA smoothing factor ("
        << Config::minAlgoFactor << "-" << Config::maxAlgoFactor
        << ", default: " << Config::defaultEmaAlpha << ")\n\n";

    cout << "Memory Management (Experimental):\n";
    cout << "  -m, --memory              Enable memory management analysis\n";
    cout << "  -P, --promote-threshold   Promotion threshold (default: "
        << Config::defaultPromotionThreshold << ")\n";
    cout << "  -D, --demote-threshold    Demotion threshold (default: "
        << Config::defaultDemotionThreshold << ")\n\n";

    cout << "Usage Examples:\n";
    cout << "  sudo " << programName << " -t 5 -o results.csv     # Sample for 5 seconds and export\n";
    cout << "  sudo " << programName << " -c -v -i 3             # Continuous monitoring mode\n";
    cout << "  sudo " << programName << " -m -v -t 10            # Enable memory management analysis\n";
    cout << "  sudo " << programName << " -a 0.2 -v              # Use EMA algorithm with alpha=0.2\n\n";

    cout << "Notes:\n";
    cout << "  - Requires root privileges to run\n";
    cout << "  - Requires ARM SPE hardware support\n";
    cout << "  - Use with caution in production environments\n";
}

void CLI::ShowConfig(const Config& config) const
{
    cout << "\n=== Configuration Information ===\n";
    cout << "Sampling duration: " << config.samplingDuration << " seconds\n";
    cout << "Sampling period: " << config.samplingPeriod << "\n";
    cout << "Output file: " << config.outputFile << "\n";
    cout << "TOP pages count: " << config.topPagesCount << "\n";

    if (config.totalRunTime > 0) {
        cout << "Total runtime: " << config.totalRunTime << " seconds\n";
    }

    cout << "Analysis scope: ";
    if (config.includeKernel && config.includeUser) {
        cout << "Kernel + User space\n";
    } else if (config.includeKernel) {
        cout << "Kernel space only\n";
    } else if (config.includeUser) {
        cout << "User space only\n";
    }

    cout << "EMA factor: " << config.emaAlpha << "\n";

    if (config.enableMemMgmt) {
        cout << "Memory management: Enabled\n";
        cout << "Promotion threshold: " << config.promotionThreshold << "\n";
        cout << "Demotion threshold: " << config.demotionThreshold << "\n";
    } else {
        cout << "Memory management: Disabled\n";
    }

    cout << "Output mode: ";
    if (config.verbose) {
        cout << "Verbose ";
    }
    if (config.compactOutput) {
        cout << "Compact ";
    }
    cout << "\n";
}

bool CLI::ValidateConfig(const Config& config) const
{
    // Validate sampling duration
    if (config.samplingDuration < Config::minSamplingDuration ||
        config.samplingDuration > Config::maxSamplingDuration) {
        cerr << "Sampling duration must be between " << Config::minSamplingDuration
            << "-" << Config::maxSamplingDuration << " seconds" << endl;
        return false;
    }

    // Validate sampling period
    if (config.samplingPeriod < Config::minSamplingPeriod || config.samplingPeriod > Config::maxSamplingPeriod) {
        cerr << "Sampling period must be between " << Config::minSamplingPeriod
            << "-" << Config::maxSamplingPeriod << endl;
        return false;
    }

    // Validate TOP pages count
    if (config.topPagesCount < Config::minTopPages || config.topPagesCount > Config::maxTopPages) {
        cerr << "TOP pages count must be between " << Config::minTopPages << "-" << Config::maxTopPages << endl;
        return false;
    }

    // Validate EMA factor
    if (config.emaAlpha < Config::minAlgoFactor || config.emaAlpha > Config::maxAlgoFactor) {
        cerr << "EMA smoothing factor must be between " << Config::minAlgoFactor
            << "-" << Config::maxAlgoFactor << endl;
        return false;
    }

    // Validate display interval
    if (config.displayInterval < Config::minDisplayInterval || config.displayInterval > Config::maxDisplayInterval) {
        cerr << "Display interval must be between " << Config::minDisplayInterval
            << "-" << Config::maxDisplayInterval << " seconds" << endl;
        return false;
    }

    // Validate memory management thresholds
    if (config.enableMemMgmt) {
        if (config.promotionThreshold < Config::minAlgoFactor || config.promotionThreshold > Config::maxAlgoFactor) {
            cerr << "Promotion threshold must be between " << Config::minAlgoFactor
                << "-" << Config::maxAlgoFactor << endl;
            return false;
        }

        if (config.demotionThreshold < Config::minAlgoFactor || config.demotionThreshold > Config::maxAlgoFactor) {
            cerr << "Demotion threshold must be between " << Config::minAlgoFactor
                << "-" << Config::maxAlgoFactor << endl;
            return false;
        }

        if (config.promotionThreshold <= config.demotionThreshold) {
            cerr << "Promotion threshold must be greater than demotion threshold" << endl;
            return false;
        }
    }

    // Validate analysis scope
    if (!config.includeKernel && !config.includeUser) {
        cerr << "Must include at least kernel or user space analysis" << endl;
        return false;
    }

    return true;
}