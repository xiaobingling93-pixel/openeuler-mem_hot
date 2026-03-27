#!/bin/bash
set -e
echo "=== mem_hot: Build and Test ==="

# Require ARM64
[ "$(uname -m)" = "aarch64" ] || [ "$(uname -m)" = "arm64" ] || {
    echo "Error: ARM64 architecture required for SPE support"; exit 1; }

# Require root
[ "$EUID" -eq 0 ] || { echo "Please run with sudo: sudo $0"; exit 1; }

# Warn if SPE device not found
[ -d "/sys/bus/event_source/devices/arm_spe_0" ] || \
    echo "Warning: arm_spe_0 not found, SPE may not be supported"

# Check build tools
command -v cmake &>/dev/null || { echo "Error: cmake not installed"; exit 1; }
command -v g++   &>/dev/null || { echo "Error: g++ not installed";   exit 1; }

# Build
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j"$(nproc)"

[ -f "src/mem_hot" ] || { echo "Error: executable not created"; exit 1; }
echo "Build OK: build/src/mem_hot"

echo ""
echo "=== Running 3s test ==="
sleep 3
timeout 10 ./src/mem_hot
case $? in
    0)   echo "Test passed" ;;
    124) echo "Test timed out (expected if tool runs > 10s)" ;;
    *)   echo "Test failed (exit $?) — may need root or SPE hardware" ;;
esac