#!/usr/bin/env bash
# Requires GCC with automatic variable initialization, Xvfb, and an OBS SDK
# with canvas support (including the frontend library), plus the normal
# websocket header dependencies and Qt6Core.
set -euo pipefail
cd "$(dirname "$0")/.."
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
version=$(awk -F'[ ()]+' '/^set\(obs-websocket_VERSION / {print $3}' CMakeLists.txt)
rpc_version=$(awk -F'[ ()]+' '/^set\(OBS_WEBSOCKET_RPC_VERSION / {print $3}' CMakeLists.txt)
test -n "$version" && test -n "$rpc_version"
sed -e "s/@obs-websocket_VERSION@/$version/g" \
    -e "s/@OBS_WEBSOCKET_RPC_VERSION@/$rpc_version/g" \
    src/plugin-macros.h.in > "$scratch/plugin-macros.generated.h"
obs_include=$(pkg-config --variable=includedir libobs)
# Keep the compiled handlers and libobs real; discard unrelated handler code
# at link time. Pattern initialization makes the original counter bug repeatable.
g++ $(pkg-config --cflags-only-I libobs) $(pkg-config --cflags Qt6Core) -std=c++17 -O1 -fPIC \
    -ffunction-sections -fdata-sections -ftrivial-auto-var-init=pattern \
    -fno-access-control -DASIO_STANDALONE -I. -I"$scratch" -I"$obs_include/obs" \
    tests/scene-requests.cpp src/requesthandler/RequestHandler_Scenes.cpp \
    src/requesthandler/rpc/{Request,RequestResult}.cpp src/utils/{Obs_NumberHelper,Obs_ArrayHelper}.cpp \
    -Wl,--gc-sections $(pkg-config --libs libobs Qt6Core) -lobs-frontend-api -o "$scratch/scene-requests"
xvfb-run -a "$scratch/scene-requests"
