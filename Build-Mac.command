#!/bin/zsh
set -eu
cd "$(dirname "$0")"
export PATH="/Applications/CMake.app/Contents/bin:/usr/local/bin:/opt/homebrew/bin:$PATH"
export CMAKE_BUILD_PARALLEL_LEVEL=4
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build-mac --target GravityTests Gravity_All
ctest --test-dir build-mac --output-on-failure
for bundle in build-mac/Gravity_artefacts/Release/{AU/Gravity.component,VST3/Gravity.vst3}; do
    codesign --force --sign - "$bundle"
    codesign --verify --strict "$bundle"
done
echo "Gotowe w build-mac/Gravity_artefacts/Release"
