# Licenses — OBS Fork Dependencies

> Last verified: December 12, 2026, against the files in this repository.
> This document complements [`DEPENDENCY-TRACK.md`](./DEPENDENCY-TRACK.md),
> which tracks components for vulnerabilities (SBOM), not licenses.

## Ownership and project license

- **Upstream OBS code** remains under its authors' copyright, per file
  (for example `libobs/obs.c`: "Copyright (C) 2023 by Lain Bailey").
- **FOV modifications** (`plugins/flexible-output-view/`,
  `frontend/utility/FOVSystem.*`, integration test) are by **The FOV Team**
  (`@author The FOV Team` headers; `AUTHORS`: FOV Software — EPITECH EIP
  2027 Toulouse, core team LucasLoustalot, RaphxelS, Slymoz).
- **License of the fork:** GPL-2.0-or-later. The `COPYING` file is the GPL
  version 2 text, and the source headers grant the code "either version 2
  of the License, or (at your option) any later version" (e.g.
  `libobs/obs.c`, lines 4–7).

What GPL-2.0-or-later means in short: you may use, study, modify and
redistribute the fork, including commercially. If you distribute it (or a
modified version), you must do so under GPL terms, keep copyright/license
notices, and provide the complete corresponding source code. You may not
distribute a modified version under a closed-source license or add further
restrictions. There is no warranty.

## Bundled dependencies (vendored in this repository)

Verified against the license file shipped in each directory:

| Component | Where | License | Evidence |
| :--- | :--- | :--- | :--- |
| BLAKE2 | `deps/blake2/` | CC0-1.0, OpenSSL License, or Apache-2.0, at the user's option | `deps/blake2/LICENSE.blake2` |
| json11 | `deps/json11/` | MIT (Copyright (c) 2013 Dropbox, Inc.) | `deps/json11/LICENSE.txt` |
| libcaption | `deps/libcaption/` | MIT (Copyright 2016-2017 Twitch Interactive, Inc.) | `deps/libcaption/LICENSE.txt` |
| libdshowcapture (submodule) | `deps/libdshowcapture/src/` | LGPL-2.1 | `deps/libdshowcapture/src/COPYING` (LGPL 2.1 text) |
| pthreads-win32 (`w32-pthreads`) | `deps/w32-pthreads/` | LGPL-2.1 | `deps/w32-pthreads/COPYING.LIB` (release 2.9.0 per `ANNOUNCE`) |
| obs-websocket (submodule) | `plugins/obs-websocket/` | GPL-2.0 | `plugins/obs-websocket/LICENSE` (GPL version 2 text) |
| obs-browser (submodule) | `plugins/obs-browser/` | ⚠️ **Not verified** — no `LICENSE`/`COPYING` file found in this checkout | Re-check against the upstream `obs-browser` repository before redistributing builds that include it |
| glad (generated OpenGL loader) | `deps/glad/` | ⚠️ **Not verified in-repo** — no license file is vendored with the generated code | Generated sources under `deps/glad/src/`; verify the upstream glad license and notices before redistribution |

## System libraries (linked, not vendored)

These are found by CMake at build time; their upstream licenses apply and
their notices must ship with distributed binaries. "Upstream" means the
license is the library project's own — it is not vendored in this
repository.

| Library | Used by | License (upstream) | Evidence in this repo |
| :--- | :--- | :--- | :--- |
| FFmpeg (`avformat`, `avutil`, `avcodec`, `swscale`, `swresample`) | libobs, frontend | LGPL-2.1-or-later in default builds; GPL-2.0-or-later only for components enabled with `--enable-gpl` — check your build flags per release | `libobs/CMakeLists.txt` (`find_package(FFmpeg 6.1 ...)`) |
| Qt 6 | frontend (UI) | LGPL-3.0-or-later / GPL-3.0 / commercial (upstream Qt offering) | `frontend/CMakeLists.txt` ("requires Qt6") |
| libcurl | frontend, FOV plugin | curl license (MIT-like) | `frontend/CMakeLists.txt` (`find_package(CURL)`); `plugins/flexible-output-view/CMakeLists.txt` links `CURL::libcurl` |
| jansson | libobs | MIT | `libobs/CMakeLists.txt` (`find_package(jansson REQUIRED)`) |
| nlohmann/json | FOV plugin | MIT | `<nlohmann/json.hpp>` in `plugins/flexible-output-view/service/fov_service.hpp`; Linux packaging lists `devel/nlohmann-json` (`cmake/linux/cpackconfig.cmake`) |
| Mbed TLS (`mbedtls`) | obs-outputs plugin | Apache-2.0 **or** GPL-2.0 (dual license, user's choice) | `plugins/obs-outputs/CMakeLists.txt` (`find_package(MbedTLS REQUIRED)`) |
| libsrt | obs-ffmpeg (MPEG-TS output, conditional) | MPL-2.0 | `plugins/obs-ffmpeg/CMakeLists.txt` (`Libsrt::Libsrt`) |

## Plugins shipped in `plugins/`

The upstream OBS plugins in this directory keep their own per-file license
headers — for libobs and most plugins that is the same GPL-2.0-or-later
notice quoted above. Two are git submodules and are listed with the
bundled dependencies (`obs-websocket`, `obs-browser`). The FOV plugin
`flexible-output-view` is FOV Team code distributed with the fork.

## Actions

1. Before the next upstream sync, add the missing license evidence for
   `obs-browser` and `glad` (see "Not verified" rows) and re-check this
   file.
2. Ship third-party license notices with distributed binaries (the SBOM in
   [`DEPENDENCY-TRACK.md`](./DEPENDENCY-TRACK.md) identifies components;
   this file identifies their licenses).
3. FFmpeg: record whether release builds enable any `--enable-gpl`
   components, since that changes the obligations for the resulting
   binary.
