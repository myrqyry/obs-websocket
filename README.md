<!-- markdownlint-disable no-inline-html -->

# obs-websocket

<p align="center">
  <img src="/.github/images/obsws_logo.png" alt="OBS WebSocket logo" width=150 align="center">
</p>

WebSocket API for OBS Studio.

[![Discord](https://img.shields.io/discord/715691013825364120.svg?label=&logo=discord&logoColor=ffffff&color=7389D8&labelColor=6A7EC2)](https://discord.gg/WBaSQ3A)
[![Financial Contributors on Open Collective](https://opencollective.com/obs-websocket-dev/all/badge.svg?label=financial+contributors)](https://opencollective.com/obs-websocket-dev)

## Downloads

**obs-websocket is now included by default with OBS Studio 28.0.0 and above. As such, there should be no need to download obs-websocket if you have OBS Studio > 28.0.0.**

Binaries **for OBS Studio < 28.0.0** on Windows, MacOS, and Linux are available in the [Releases](https://github.com/obsproject/obs-websocket/releases) section.

## Using obs-websocket

It is **highly recommended** to keep obs-websocket protected with a password against unauthorized control. obs-websocket generates a password for you automatically when you load it for the first time. To change this, open the "obs-websocket Settings" dialog under OBS' "Tools" menu. In the settings dialog, you can enable or disable authentication and set a password for it.

(Psst. You can use `--websocket_port`(value), `--websocket_password`(value), `--websocket_debug`(flag) and `--websocket_ipv4_only`(flag) on the command line to override the configured values.)

### Capabilities & Protocol Highlights

- **Vendor Introspection & Safe Proc Calls:** Registered vendors and their request types are discoverable through `GetVendorList` and `GetVendorRequestList`, complementing `CallVendorRequest`. `WebSocketApi::call_request` validates `request_data` JSON and returns `RequestStatus::InvalidRequestField` with a descriptive comment when parsing fails.
- **Request Batching & Ordering:** Serial, frame-synced, and parallel request batches validate variable containers as objects and preserve request-indexed result ordering on parallel execution.
- **Multi-Canvas Scene Safeguards:** Scene listings include multi-canvas inventories, and removal guards prevent deleting the final main scene (`603`).
- **Standalone Linux Test Runners:** Targeted harnesses under `tests/` (`run-scene-requests-linux.sh`, `run-parallel-batch-linux.sh`, and `run-vendor-api-linux.sh`) compile and verify scene requests, parallel batch ordering, and vendor API error handling against `libobs`, `obs-frontend-api`, and `Qt6`.

### Possible use cases

- Remote control OBS from a phone or tablet on the same local network
- Change your stream overlay/graphics based on the current scene
- Automate scene switching with a third-party program (e.g. : auto-pilot, foot pedal, ...)

### Capabilities and architecture

- **WebSocket RPC and PubSub events:** Control scenes, scene items, inputs, filters, transitions, outputs, canvases, and request batches over JSON or MsgPack.
- **Vendor discovery and safe proc calls:** Enumerate registered vendors with `GetVendorList`, inspect per-vendor request types with `GetVendorRequestList`, and invoke vendor requests through `CallVendorRequest`. `WebSocketApi::call_request` validates JSON payloads and returns `RequestStatus::InvalidRequestField` with a descriptive comment when parsing fails, while `WebSocketApi::GetVendorList` and `WebSocketApi::GetVendorRequestList` acquire shared locks across vendor and request registries.
- **Batch execution and ordering:** Execute serial, frame-synced, or parallel request batches via `RequestBatchHandler`. Batch variable containers are validated as objects, and parallel batch responses preserve request-indexed ordering.
- **Multi-canvas scene safeguards:** Scene listing and removal handlers preserve secondary-canvas scene inventories and enforce last-main-scene removal guards (`603`).

### Linux test runners

Standalone Linux test scripts compile targeted slices against `libobs`, `obs-frontend-api`, and `Qt6`:

- `tests/run-scene-requests-linux.sh` — scene listing, canvas filtering, and last-main-scene guard verification (`tests/scene-requests.cpp`).
- `tests/run-parallel-batch-linux.sh` — parallel batch response ordering and variable validation (`tests/parallel-batch.cpp`).
- `tests/run-vendor-api-linux.sh` — `WebSocketApi::call_request` malformed-JSON handling, `GetVendorList`, and `GetVendorRequestList` verification (`tests/vendor-api.cpp`), filtering C-only flags (`-std=*`, `-Werror`) out of `frontend_cflags` and compiling with `-DPLUGIN_TESTS`.

### Client software

- [Macro Deck](https://macrodeck.org/)
- [Touch Portal](https://www.touch-portal.com/)
- [Twitchat](https://twitchat.fr/)
- [OBS-web](https://github.com/Niek/obs-web) - hosted client at [obs-web.niek.tv/](http://obs-web.niek.tv/)
- [Streamer.bot](https://streamer.bot/)
- [Deckboard](https://deckboard.app/)
- [OBS Blade](https://github.com/Kounex/obs_blade)
- [Aitum](https://aitum.tv/)
- [Kruiz Control](https://github.com/Kruiser8/Kruiz-Control)
- [Bitfocus Companion Module](https://bitfocus.io/companion/)
- [MacroGraph](https://github.com/Brendonovich/macrograph) - hosted client [here](https://macrograph.brendonovich.dev/)
- [MATRIC](https://matricapp.com/)

### Client libraries (for developers)

Here's a list of available language APIs for obs-websocket:

- Python 3.7+ (Asyncio): [simpleobsws](https://github.com/IRLToolkit/simpleobsws/tree/master) by IRLToolkit
- Python 3.10+ (Non-Asyncio): [obsws-python](https://pypi.org/project/obsws-python) by aatikturk and onyx-and-iris
- Rust: [obws](https://github.com/dnaka91/obws) by dnaka91
- Godot 4.0.x: [obs-websocket-gd](https://github.com/you-win/obs-websocket-gd) by you-win
- Javascript (Node and web): [obs-websocket-js](https://github.com/obs-websocket-community-projects/obs-websocket-js) by OBS Websocket Community
  - C (uses obs-websocket-js): [v8-libwebsocket-obs-websocket](https://github.com/dgatwood/v8-libwebsocket-obs-websocket)
- Go: [goobs](https://github.com/andreykaipov/goobs) by andreykaipov
- Dart/Flutter (can target all supported platforms): [obs_websocket](https://github.com/faithoflifedev/obs_websocket) by faithoflifedev
- Java: [obs-websocket-java](https://github.com/obs-websocket-community-projects/obs-websocket-java) by OBS Websocket Community
- AutoHotKey: [OBSWebSocketAHK](https://github.com/5ony/OBSWebSocketAHK) by 5ony

The 5.x server is a typical WebSocket server running by default on port 4455 (the port number can be changed in the Settings dialog under `Tools`).
The protocol we use is documented in [PROTOCOL.md](docs/generated/protocol.md).

We'd like to know what you're building with obs-websocket! If you do something in this fashion, feel free to drop a message in `#project-showoff` in the [discord server!](https://discord.gg/WBaSQ3A)

## Contributors

### Code Contributors

This project exists thanks to [all the people](https://github.com/obsproject/obs-websocket/graphs/contributors) who contribute. [Contribute Code](https://github.com/obsproject/obs-websocket/wiki/Contributing-Guidelines).

### Financial Contributors

Become a financial contributor and help us sustain our community. [Contribute Financially](https://opencollective.com/obs-websocket-dev/contribute)

#### Individuals

<a href="https://opencollective.com/obs-websocket-dev"><img src="https://opencollective.com/obs-websocket-dev/individuals.svg?width=890" alt="Individual contributors to obs-websocket-dev on Open Collective"></a>

#### Organizations

Support this project with your organization. Your logo will show up here with a link to your website. [Contribute](https://opencollective.com/obs-websocket-dev/contribute)

<a href="https://opencollective.com/obs-websocket-dev/organization/0/website"><img src="https://opencollective.com/obs-websocket-dev/organization/0/avatar.svg" alt="OBS WebSocket supporting organization 0"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/1/website"><img src="https://opencollective.com/obs-websocket-dev/organization/1/avatar.svg" alt="OBS WebSocket supporting organization 1"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/2/website"><img src="https://opencollective.com/obs-websocket-dev/organization/2/avatar.svg" alt="OBS WebSocket supporting organization 2"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/3/website"><img src="https://opencollective.com/obs-websocket-dev/organization/3/avatar.svg" alt="OBS WebSocket supporting organization 3"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/4/website"><img src="https://opencollective.com/obs-websocket-dev/organization/4/avatar.svg" alt="OBS WebSocket supporting organization 4"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/5/website"><img src="https://opencollective.com/obs-websocket-dev/organization/5/avatar.svg" alt="OBS WebSocket supporting organization 5"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/6/website"><img src="https://opencollective.com/obs-websocket-dev/organization/6/avatar.svg" alt="OBS WebSocket supporting organization 6"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/7/website"><img src="https://opencollective.com/obs-websocket-dev/organization/7/avatar.svg" alt="OBS WebSocket supporting organization 7"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/8/website"><img src="https://opencollective.com/obs-websocket-dev/organization/8/avatar.svg" alt="OBS WebSocket supporting organization 8"></a>
<a href="https://opencollective.com/obs-websocket-dev/organization/9/website"><img src="https://opencollective.com/obs-websocket-dev/organization/9/avatar.svg" alt="OBS WebSocket supporting organization 9"></a>
