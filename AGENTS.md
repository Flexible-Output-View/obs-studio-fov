# AGENTS.md — obs-studio-fov (FOV Software)

Instructions for AI agents working in this repository. Human contributors: see
[`contributing.md`](contributing.md) (redirects to the official FOV
documentation). When this file and the documentation disagree, trust the code
and the CI workflows, then fix this file.

## What this repo is

A customized fork of **OBS Studio** for the Flexible Output View (FOV)
ecosystem: streamers publish several independent video/audio tracks in one
SRT stream, and viewers mix them in the browser (see the `web-fov` repo).

**Almost everything here is upstream OBS Studio** (`libobs/`, Qt 6 frontend,
~35 plugins, `deps/`, `shared/`, `test/`). The FOV layer is small but touches
the frontend. Do not rewrite, reformat, or "modernize" upstream code as part
of a FOV change. There is no `obsproject` git remote configured by default —
upstream syncs are manual (see "Upstream sync" below).

Licence: fork source is **GPL-2.0-or-later** (`COPYING`, file headers);
shipped binaries end up under GPL-3 because some bundled parts require it.
See [`docs/licenses.md`](docs/licenses.md) before adding any dependency.

## The FOV-specific code (the only part you should normally touch)

| Zone | Files | Role |
|---|---|---|
| OBS module | `plugins/flexible-output-view/fov.cpp`, `CMakeLists.txt` (registered in `plugins/CMakeLists.txt`) | Module entry point; links `OBS::libobs`, `OBS::frontend-api`, `CURL::libcurl` |
| Custom service | `plugins/flexible-output-view/service/fov_service.{cpp,hpp}`, `service/curl_wrapper.{cpp,hpp}` | Service id `fov_service`; HTTP register/stop calls to the web backend; protocol `SRT`; output type `ffmpeg_mpegts_muxer` (upstream output, **not** a custom FOV output) |
| Multi-track system | `frontend/utility/FOVSystem.{cpp,hpp}`, owned by `frontend/utility/BasicOutputHandler.hpp` (`fov` + `fovRecording`) | One isolated `OBSView` + encoder per video source, one dedicated mixer per audio track; thread-safe (`systemMutex`); dimensions aligned to 16 bytes (`OUT_ALIGN`) |
| Output wiring | `frontend/utility/SimpleOutput.cpp`, `frontend/utility/AdvancedOutput.cpp` | `checkIsFOV(service)` → `fov.initSystem(...)` + `syncSources()`; separate `fovRecording` for local multi-track recording (only `hybrid_mp4`/`hybrid_mov`) |
| UI guards | `OBSBasic::FOVUIGuards()` (`frontend/widgets/OBSBasic.hpp`, `OBSBasic_Scenes.cpp` + callers in Streaming/Preview/Transitions/SceneItems/MainControls) | While a FOV stream is live, scene/source/transition/setting changes are blocked |
| Settings UI | `frontend/settings/OBSBasicSettings_Stream.cpp` (`IsFOV()`, `ListOpt::FOV`, per-track encoder dropdowns), `OBSBasicSettings.{cpp,hpp}`, `frontend/forms/OBSBasicSettings.ui` | Track encoder selection stored per track (`streamEncoder{i}.json`), `[FOV]` config section, `fovMultiTrackRec` key |
| Integration test plugin | `plugins/flexible-output-view/integration_test/` (compiled only with `FOV_INTEGRATION_TEST`) | Creates 2 `ffmpeg_source` inputs from the bundled Big Buck Bunny sample and auto-starts a stream after ~10 s |
| Branding | `build-aux/com.flexible_output_view.FOV.json`, `frontend/cmake/linux/com.flexible_output_view.FOV.*`, bundle id in `cmake/macos/helpers.cmake`, `AUTHORS` | Cosmetic only — keep in sync when renaming |

Defaults: video encoder `obs_x264`, audio encoder `ffmpeg_aac` (both stock
upstream encoders; there is no custom FOV encoder).

### How a FOV stream works

1. `FOVService::activate()` POSTs (libcurl, synchronous) to the web backend:
   `POST {backend}/ffmpeg/register` with
   `{"streamId", "tracks", "videoTrackNames", "audioTracks", "audioTrackNames"}`.
   The answer `{"srtUrl": "srt://…"}` is the ingest URL. HTTP 409 = session
   already registered (reuse cache or send stop to clean up). With
   `ENABLE_FOV_DEBUG_SRT`, the route is `/ffmpeg/register/debug`.
2. `FOVSystem` attaches one encoder per track to the upstream
   `ffmpeg_mpegts_muxer` output, which sends multi-track MPEG-TS over SRT
   (libsrt, upstream `plugins/obs-ffmpeg/`). There is **no FOV transport code**
   in `plugins/obs-ffmpeg/` or `plugins/obs-outputs/` on `dev`/`master`.
3. On stop: `POST /ffmpeg/stop` with `{"streamId": …}`.

**This HTTP contract is shared with `web-fov`.** Any change to the routes,
payload fields, track names, or status codes must be coordinated with
`web-fov` and validated by the integration test (below). Branch pairing:
obs `dev` ↔ web `dev`, obs `master` ↔ web `main`, same release tag on both
sides (e.g. `v1.3` ↔ `v1.3`).

### Things that look FOV but are not

- **RTMP multi-track video** (`UpdateMultitrackVideo`, `MultitrackVideoOutput`,
  `rtmp-services`) is upstream OBS (YouTube etc.). FOV does not use it.
- **Media-over-QUIC / MOQ** exists only on the unmerged `poc-media-over-quic`
  branch. Do not document or extend it as shipped functionality here.
- Old experiment branches (`43-…`, `54-…`, `56-…`, `68-…`) are archives; their
  results were merged into `FOVSystem`/`fov_service`. `dev` is the reference.
- The word `fov` in `libobs/graphics/graphics.c` (`fovy`) is upstream.

## Build

CMake ≥ 3.28, C++17, Qt 6. Prebuilt deps (obs-deps/Qt6 `2025-08-23`, CEF
`6533`) are pinned in `buildspec.json`; on Linux they come from the system
(`requirements.sh`). Always init submodules first
(`plugins/obs-browser`, `plugins/obs-websocket`, `deps/libdshowcapture/src`):

```bash
git submodule update --init --recursive
```

Use the FOV scripts — they hard-code the preset output directories
(`build_x64/`, `build/`, `build_macos/`) that CI expects. Do not configure
CMake by hand into a random directory:

| Platform | Debug | Release |
|---|---|---|
| Windows | `build_windows.bat` | `.github/scripts/FOV/build_windows_release.ps1` |
| Linux | `bash .github/scripts/FOV/build_linux.sh` | `bash .github/scripts/FOV/build_linux_release.sh` |
| macOS | `bash .github/scripts/FOV/build_macos.sh` | `bash .github/scripts/FOV/build_macos_release.sh` (+ `package_dmg.sh`) |
| Integration test | `bash .github/scripts/FOV/build_integration_test.sh` | — |

CMake options (FOV): `ENABLE_FOV_DEBUG_SRT=OFF`, `FOV_INTEGRATION_TEST=OFF`,
`FOV_INTEGRATION_TEST_KEY`, `FOV_INTEGRATION_TEST_SERVER` (the last two are
**build-time** values baked into the test plugin, not runtime config).

`requirements.bat` runs with admin rights and pulls a remote winget script —
only run it if you understand it. Windows/Linux CI builds run on
**self-hosted runners**; locally, build with the scripts above.

## Tests

- There are **no FOV unit tests**. Upstream tests (`test/cmocka`,
  `test/test-input`, behind `ENABLE_UNIT_TESTS`/`ENABLE_TEST_INPUT`) are not
  FOV coverage — do not present them as such.
- The only FOV test is the E2E CI job `fov-integration-test.yml`: it clones
  `web-fov@dev`, starts it with Docker Compose, creates a test user/stream
  key, builds OBS with that key baked in, runs OBS headless (`xvfb-run …
  --portable`), and checks the stream via the web API. It needs ~90 min and
  the repo variable `vars.FOV_INTEGRATION_TEST_SERVER`. A web-side change can
  break it without any OBS change.
- Local minimum before pushing: build successfully **and** start a real FOV
  stream against a local `web-fov` stack (register → tracks visible → stop),
  including the local multi-track recording path if you touched it.

## Formatting and style

- `.clang-format` and `.editorconfig` are **upstream OBS** (tabs, column
  limit 120). Never reformat upstream files; a whole-file reformat buried in
  a FOV diff will be rejected.
- CI (`fov-format.yml` + `.github/scripts/FOV/check_clang_format.sh`)
  enforces clang-format **19.1.1** (pip `clang-format==19.1.1`) on FOV files
  only: `frontend/utility/FOVSystem.{cpp,hpp}` and everything under
  `plugins/flexible-output-view/` (`.c/.cpp/.h/.hpp`). Pin that version
  locally or you will get false diffs:
  `pip install clang-format==19.1.1` then
  `clang-format -i --style=file <FOV files>`.
- New FOV files must carry Doxygen headers: `@file`, `@author The FOV Team`,
  `@brief`, `@version`, `@date` (copy the pattern from `fov.cpp` /
  `FOVSystem.hpp`).
- Threading: `FOVSystem` is called from frontend output handlers while OBS
  callbacks fire on other threads (`systemMutex`). Deadlocks and
  stream-vs-recording conflicts already happened once (PR #68) — keep the
  streaming and recording instances (`fov` vs `fovRecording`) independent and
  never hold the mutex across an HTTP call.

## Git workflow

- Target branch is **`dev`**; direct merges to `master` are prohibited.
  Promotion `dev` → `master` and releases are by PR. Use a dedicated
  feature/bugfix branch and the PR template (`.github/pull_request_template.md`).
- Commit subjects: `PREFIX: Short description` with
  `ADD`, `FIX`, `RM`, `DOCS`, `REFACT`, `TEST`, `UPDATE`, `MERGE`
  (e.g. `FIX: re-register FOV stream after a failed start`). CI lint
  (`.github/scripts/FOV/commit_lint.sh`) only checks the last 10 commits with
  an unanchored regex — upstream sync commits legitimately do not match;
  **never rewrite upstream history just to pass this lint**, but do check it
  before pushing your own commits.
- Mirror changes in `web-fov` when you change the `/ffmpeg/*` contract: same
  branch pairing (`dev`↔`dev`, `master`↔`main`), and run both repos' tests.
- If you add or bump a dependency (`buildspec.json`, `build-aux/modules/`,
  Flatpak manifest): re-read [`docs/licenses.md`](docs/licenses.md), update
  the inventory and `frontend/data/license/third-party-notices.txt`, and
  check the SBOM (Dependency-Track). Known exception: **FDK AAC is
  GPL-incompatible and only enabled in the Flatpak** (`ENABLE_LIBFDK=ON`) —
  do not enable it elsewhere; the default FOV audio encoder is `ffmpeg_aac`.

## Upstream sync (when rebasing/merging obsproject)

1. Add the `obsproject` remote yourself; it is not configured.
2. Re-check every FOV zone listed above after the sync — historically fragile
   spots: `frontend/utility/*Output.cpp`, `OBSBasicSettings_Stream.cpp`,
   `plugins/CMakeLists.txt`, `FOVSystem.*`.
3. `checkIsFOV()` / `FOVUIGuards()` must stay no-ops for non-FOV services:
   stock OBS behaviour must be unchanged when the service is not `fov_service`.
4. Re-run the clang-format check on FOV files and rebuild before pushing.

## Hard rules

- No secrets in code, commits, or logs: stream keys and backend URLs are
  user/CI-supplied config. The test key/server are CMake cache variables —
  never hard-code real values.
- Do not commit build output (`build/`, `build_x64/`, `build_macos/`,
  `sbom/`); they are git-ignored and CI artifacts depend on fresh builds.
- Keep GPL headers/notices on FOV files (`@author The FOV Team`); do not
  relicense upstream files.
- If a change needs the upstream OBS workflows (`.github/workflows/` upstream
  were removed), say so explicitly instead of silently adding one back —
  this fork intentionally ships only the `fov-*.yml` workflows plus
  Dependency-Track.

## CI at a glance

| Workflow | What it proves |
|---|---|
| `fov-build-win-mac.yml` | Windows (self-hosted) + macOS builds; release upload on tag |
| `fov-build-scan-linux.yml` | Linux debug build (self-hosted), cppcheck + CodeChecker on changed files |
| `fov-build-flatpak.yml` | Flatpak build from `build-aux/com.flexible_output_view.FOV.json` |
| `fov-integration-test.yml` | OBS ↔ web-fov E2E stream (see Tests) |
| `fov-format.yml` | clang-format 19.1.1 on FOV files only |
| `fov-commits.yml` | Commit-prefix lint (last 10 commits) |
| `dependency-track.yml` | CycloneDX SBOM upload (silent no-op without secrets) |

Official documentation (install, build from source, contributing):
<https://flexible-output-view.github.io/documentation-fov>.
