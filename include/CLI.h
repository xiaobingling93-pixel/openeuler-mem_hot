/******************************************************************************
 * Copyright (c) 2026. All rights reserved.
 * Command Line Interface for Memory Heat Analysis
 *
 * Description: Command line argument parsing and configuration management
 ******************************************************************************/
#ifndef CLI_H
#define CLI_H

#include <string>
#include <vector>

using namespace std;

struct Config {
    // Validation limits
    static constexpr int minSamplingDuration = 1;
    static constexpr int maxSamplingDuration = 3600;
    static constexpr int minSamplingPeriod = 64;
    static constexpr int maxSamplingPeriod = 65536;
    static constexpr int minTopPages = 1;
    static constexpr int maxTopPages = 1000;
    static constexpr int minDisplayInterval = 1;
    static constexpr int maxDisplayInterval = 3600;
    static constexpr double minAlgoFactor = 0.0;
    static constexpr double maxAlgoFactor = 1.0;

    // Default values
    static constexpr int defaultSamplingDuration = 3;
    static constexpr int defaultTotalRunTime = 0;
    static constexpr int defaultDisplayInterval = 5;
    static constexpr int defaultSamplingPeriod = 2048;
    static constexpr int defaultTopPages = 10;
    static constexpr const char* defaultOutputFile = "mem_heat_analysis.csv";
    static constexpr double defaultEmaAlpha = 0.7;
    static constexpr double defaultPromotionThreshold = 0.7;
    static constexpr double defaultDemotionThreshold = 0.3;

    // Basic sampling options
    int samplingDuration = defaultSamplingDuration;    // Sampling duration (seconds)
    int totalRunTime = defaultTotalRunTime;           // Total runtime (0=single run)
    int displayInterval = defaultDisplayInterval;     // Display interval (seconds)
    string outputFile = defaultOutputFile;
    int samplingPeriod = defaultSamplingPeriod;       // SPE sampling period
    int targetPid = 0;                                  // Target process ID (0=all processes)

    // Analysis scope options
    bool includeKernel = true;                          // Include kernel space
    bool includeUser = true;                            // Include user space
    int topPagesCount = defaultTopPages;              // Number of TOP pages to display

    // Mode options
    bool verbose = false;                               // Verbose output
    bool compactOutput = false;                          // Compact output format
    bool showHelp = false;                              // Show help

    // Memory management options
    double emaAlpha = defaultEmaAlpha;                // ema alpha
    bool enableMemMgmt = false;                         // Enable memory management
    double promotionThreshold = defaultPromotionThreshold; // Promotion threshold
    double demotionThreshold = defaultDemotionThreshold;   // Demotion threshold
};

// Command Line Interface Class
class CLI {
public:
    CLI() = default;
    ~CLI() = default;

    /**
     * Parse command line arguments
     * @param argc Argument count
     * @param argv Argument array
     * @return Parsed configuration
     */
    Config ParseArgs(const vector<string>& args);

    /**
     * Display help information
     * @param programName Program name
     */
    void ShowHelp(const char* programName) const;

    /**
     * Display configuration summary
     * @param config Configuration information
     */
    void ShowConfig(const Config& config) const;

    /**
     * Validate configuration parameters
     * @param config Configuration to validate
     * @return true if configuration is valid
     */
    bool ValidateConfig(const Config& config) const;
};

#endif // CLI_H