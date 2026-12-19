#!/usr/bin/env bash
# Requires GCC and the OBS SDK, plus the normal websocket header dependencies and Qt6Core.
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
g++ $(pkg-config --cflags-only-I libobs) $(pkg-config --cflags Qt6Core) -std=c++17 -O1 -fPIC \
    -DASIO_STANDALONE -I. -I"$scratch" -I"$obs_include/obs" \
    tests/parallel-batch.cpp src/requesthandler/RequestBatchHandler.cpp \
    src/requesthandler/rpc/{Request,RequestResult,RequestBatchRequest}.cpp src/utils/Compat.cpp \
    $(pkg-config --libs libobs Qt6Core) -o "$scratch/parallel-batch"
timeout 15 "$scratch/parallel-batch"
