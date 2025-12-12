#!/bin/bash

set -e

# Set Android environment variables
export ANDROID_HOME=~/Library/Android/sdk
export ANDROID_NDK_HOME=~/Library/Android/sdk/ndk/28.2.13676358

# Activate Matter environment
source scripts/activate.sh

# Build Android CHIPTool for arm64
./scripts/build/build_examples.py --target android-arm64-chip-tool build

echo ""
echo "Build completed successfully!"
echo "APK location: out/android-arm64-chip-tool/outputs/apk/debug/app-debug.apk"
