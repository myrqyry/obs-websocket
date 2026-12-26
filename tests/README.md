# obs-websocket Test Harnesses

Standalone Linux test scripts compile targeted slices against `libobs`, `obs-frontend-api`, and `Qt6` without requiring a full OBS application build:

- `tests/run-scene-requests-linux.sh` (`tests/scene-requests.cpp`): Verifies multi-canvas scene listing and last-main-scene removal protection (`603`).
- `tests/run-parallel-batch-linux.sh` (`tests/parallel-batch.cpp`): Verifies parallel batch response ordering and batch variable validation.
- `tests/run-vendor-api-linux.sh` (`tests/vendor-api.cpp`): Verifies `WebSocketApi::call_request` returns `RequestStatus::InvalidRequestField` with a comment on malformed JSON, and exercises `GetVendorList` and `GetVendorRequestList` under shared vendor/request registry locks.

- `tests/run-auth-limiter-linux.sh` compiles the production authentication check and per-IP limiter, exercising successful/failed authentication and lockout expiration.
- `tests/run-persistent-data-linux.sh` exercises the actual serialized read/modify/write functions against isolated temporary storage, checking 80 concurrent slot writes.

## Build Flags

- `run-vendor-api-linux.sh` resolves `obs-frontend-api` / `libobs-frontend-api` via `pkg-config` (with a `-lobs-frontend-api` fallback), strips C-only flags (`-std=*`, `-Werror`) from `frontend_cflags`, links `Qt6Core`, `Qt6Gui`, and `Qt6Widgets`, passes `-DPLUGIN_TESTS`, and executes the binary under `xvfb-run`.
