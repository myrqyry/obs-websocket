#!/usr/bin/env bash
# Requires GCC, Xvfb, libobs, Qt6Core/Qt6Gui/Qt6Widgets, and nlohmann-json headers.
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
frontend_cflags=$(pkg-config --cflags obs-frontend-api 2>/dev/null || pkg-config --cflags libobs-frontend-api 2>/dev/null || true)
frontend_cflags=$(printf '%s\n' "$frontend_cflags" | tr ' ' '\n' | sed -E '/^(-std=|-Werror$)/d' | tr '\n' ' ')
frontend_libs=$(pkg-config --libs obs-frontend-api 2>/dev/null || pkg-config --libs libobs-frontend-api 2>/dev/null || echo "-lobs-frontend-api")
g++ $(pkg-config --cflags-only-I libobs) $frontend_cflags $(pkg-config --cflags Qt6Core Qt6Gui Qt6Widgets) -std=c++17 -O1 -fPIC \
    -ffunction-sections -fdata-sections -fno-access-control -DASIO_STANDALONE -DPLUGIN_TESTS \
    -I. -Ilib -Isrc -I"$scratch" -I"$obs_include/obs" \
    tests/vendor-api.cpp src/WebSocketApi.cpp src/requesthandler/RequestHandler_General.cpp \
    src/requesthandler/rpc/{Request,RequestResult}.cpp src/utils/{Json,Obs_StringHelper,Obs_ObjectHelper,Obs_ArrayHelper,Obs_SearchHelper}.cpp \
    -Wl,--gc-sections $(pkg-config --libs libobs Qt6Core Qt6Gui Qt6Widgets) $frontend_libs -o "$scratch/vendor-api"
xvfb-run -a "$scratch/vendor-api"
