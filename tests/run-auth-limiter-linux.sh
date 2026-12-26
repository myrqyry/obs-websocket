#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
version=$(awk -F'[ ()]+' '/^set\(obs-websocket_VERSION / {print $3}' CMakeLists.txt)
rpc_version=$(awk -F'[ ()]+' '/^set\(OBS_WEBSOCKET_RPC_VERSION / {print $3}' CMakeLists.txt)
sed -e "s/@obs-websocket_VERSION@/$version/g" -e "s/@OBS_WEBSOCKET_RPC_VERSION@/$rpc_version/g" src/plugin-macros.h.in > "$scratch/plugin-macros.generated.h"
g++ -std=c++17 -O1 -Wall -Wextra -fPIC -I. -I"$scratch" $(pkg-config --cflags Qt6Core) $(pkg-config --cflags-only-I libobs) -I"$(pkg-config --variable=includedir libobs)/obs" tests/auth-limiter.cpp src/utils/Crypto.cpp $(pkg-config --libs Qt6Core libobs) -o "$scratch/auth-limiter"
"$scratch/auth-limiter"
