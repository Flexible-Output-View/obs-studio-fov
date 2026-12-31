# Licenses — OBS Fork Dependencies

> Last verified: December 13, 2026, against the files in this repository and
> the license files of each library.
> This document complements [`DEPENDENCY-TRACK.md`](./DEPENDENCY-TRACK.md),
> which tracks components for vulnerabilities (SBOM), not licenses.

## In short

- **Every dependency can be used in a GPL project, except one:** FDK AAC,
  which is only in our Flatpak ([details](#known-exception-fdk-aac-in-the-flatpak)).
- **Our source code stays under GPL-2.0-or-later. The programs we release
  are under GPL version 3**, because some of the parts they contain need
  it ([details](#why-our-releases-are-under-gpl-version-3)).
- One old Microsoft header, which comes with OBS Studio, has no license text
  (`shared/obs-d3d8-api/d3d8.h`).

Compatibility with the GPL is taken from the
[license list of the Free Software Foundation](https://www.gnu.org/licenses/license-list.html).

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

## Code from other projects in this repository

Read from the license file or the file headers of each part:

| Component | Where | License | Evidence |
| :--- | :--- | :--- | :--- |
| obs-browser (submodule) | `plugins/obs-browser/` | GPL-2.0-or-later | [`COPYING`](https://github.com/obsproject/obs-browser/blob/a776dd6a1a0ded4a8a723f2f572f3f8a9707f5a8/COPYING) and headers of the version we use |
| obs-websocket (submodule) | `plugins/obs-websocket/` | GPL-2.0-or-later | [`LICENSE`](https://github.com/obsproject/obs-websocket/blob/1c9306b1e200704ebe192e06c893dfc06b097c43/LICENSE) and headers of the version we use |
| libdshowcapture (submodule) | `deps/libdshowcapture/src/` | LGPL-2.1-or-later | [`COPYING`](https://github.com/obsproject/libdshowcapture/blob/8878638324393815512f802640b0d5ce940161f1/COPYING) and headers of the version we use |
| glad (OpenGL loader) | `deps/glad/` | MIT for glad; Khronos parts under MIT or Apache-2.0 | glad [`LICENSE`](https://github.com/Dav1dde/glad/blob/master/LICENSE); `deps/glad/include/KHR/khrplatform.h`, `deps/glad/include/EGL/eglplatform.h` |
| BLAKE2 | `deps/blake2/` | CC0-1.0, OpenSSL License or Apache-2.0, at our choice | `deps/blake2/LICENSE.blake2` |
| json11 | `deps/json11/` | MIT | `deps/json11/LICENSE.txt` |
| libcaption | `deps/libcaption/` | MIT | `deps/libcaption/LICENSE.txt` |
| pthreads-win32 | `deps/w32-pthreads/` | LGPL-2.1 | `deps/w32-pthreads/COPYING.LIB` |
| librtmp | `plugins/obs-outputs/librtmp/` | LGPL-2.1-or-later | `COPYING` and headers in the folder |
| RNNoise | `plugins/obs-filters/rnnoise/` | BSD-3-Clause | `COPYING` in the folder |
| DeckLink SDK | `plugins/decklink/*/decklink-sdk/` | BSL-1.0 | `plugins/decklink/LICENSE.decklink-sdk` |
| Syphon | `plugins/mac-syphon/` | BSD-2-Clause | `plugins/mac-syphon/data/syphon_license.txt` |
| Intel Quick Sync encoder | `plugins/obs-qsv11/` | BSD-3-Clause or GPL-2.0, at our choice | `plugins/obs-qsv11/obs-qsv11-LICENSE.txt` |
| VST header (VeSTige) | `plugins/obs-vst/vst_header/` | GPL-2.0-or-later | Header of `aeffectx.h` |
| libnsgif | `libobs/graphics/libnsgif/` | MIT | `LICENSE.libnsgif` in the folder |
| Utility code of OBS | `libobs/util/`, `libobs/callback/`, `shared/media-playback/`, `shared/ipc-util/`, `frontend/updater/` | ISC | File headers |
| happy-eyeballs | `shared/happy-eyeballs/` | MIT | File headers |
| Open Sans (font) | `frontend/forms/fonts/` | Apache-2.0 | License field of the font files |
| Direct3D 8 header | `shared/obs-d3d8-api/d3d8.h` | Microsoft copyright, no license text | Comes from OBS Studio. Windows only, to capture old games. |
| Big Buck Bunny (video) | `plugins/flexible-output-view/integration_test/` | CC BY 3.0, (c) copyright 2008, Blender Foundation / www.bigbuckbunny.org | [Project page](https://peach.blender.org/about/). Used by the end-to-end test only, not in our releases. |

The other plugins are part of OBS Studio and have its GPL-2.0-or-later
header. The FOV plugin `flexible-output-view` is written by the FOV Team
and distributed under the license of the fork.

## Libraries we link to

They are not in this repository. CMake finds them when the program is
built. On Windows and macOS they come from
[obs-deps](https://github.com/obsproject/obs-deps/tree/2025-08-23), version
2025-08-23 (`buildspec.json`). In the Flatpak they come from
`build-aux/modules/` and the KDE runtime. On Linux without Flatpak, they are
the ones of the system.

| Library | Used by | License | Read in |
| :--- | :--- | :--- | :--- |
| FFmpeg | libobs, obs-ffmpeg, frontend | LGPL-2.1-or-later, or GPL when built with `--enable-gpl` ([our case](#ffmpeg-in-our-releases)) | [LICENSE.md](https://github.com/FFmpeg/FFmpeg/blob/n7.1/LICENSE.md) |
| x264 | obs-x264, FFmpeg | GPL-2.0-or-later | [x264.h](https://github.com/mirror/x264/blob/master/x264.h) |
| Qt 6 | frontend | LGPL-3.0, GPL-2.0 or GPL-3.0, at our choice | [qglobal.h](https://github.com/qt/qtbase/blob/6.8/src/corelib/global/qglobal.h) |
| libcurl | frontend, obs-webrtc, FOV plugin | curl license (MIT style) | [COPYING](https://github.com/curl/curl/blob/master/COPYING) |
| jansson | libobs, rtmp-services | MIT | [LICENSE](https://github.com/akheron/jansson/blob/master/LICENSE) |
| nlohmann/json | frontend, FOV plugin | MIT | [LICENSE.MIT](https://github.com/nlohmann/json/blob/develop/LICENSE.MIT) |
| Mbed TLS 3 | obs-outputs, frontend | Apache-2.0 or GPL-2.0-or-later, at our choice | [LICENSE](https://github.com/Mbed-TLS/mbedtls/blob/mbedtls-3.6/LICENSE) |
| libsrt | obs-ffmpeg (the SRT output used by FOV) | MPL-2.0 | [LICENSE](https://github.com/Haivision/srt/blob/v1.5.3/LICENSE) |
| librist | obs-ffmpeg | BSD-2-Clause | [Debian copyright file](https://metadata.ftp-master.debian.org/changelogs/main/libr/librist/librist_0.2.7+dfsg-1_copyright) |
| libdatachannel, libjuice | obs-webrtc | MPL-2.0 | [LICENSE](https://github.com/paullouisageneau/libdatachannel/blob/master/LICENSE) |
| usrsctp, libsrtp, plog | obs-webrtc, through libdatachannel | BSD-3-Clause, BSD-3-Clause, MIT | [usrsctp](https://github.com/sctplab/usrsctp/blob/master/LICENSE.md), [libsrtp](https://github.com/cisco/libsrtp/blob/main/LICENSE), [plog](https://github.com/SergiusTheBest/plog/blob/master/LICENSE) |
| Chromium Embedded Framework | obs-browser | BSD-3-Clause (Chromium adds the notices of its own parts) | [LICENSE.txt](https://github.com/chromiumembedded/cef/blob/master/LICENSE.txt) |
| Asio | obs-websocket | BSL-1.0 | [LICENSE_1_0.txt](https://github.com/chriskohlhoff/asio/blob/master/LICENSE_1_0.txt) |
| WebSocket++ | obs-websocket | BSD-3-Clause | [COPYING](https://github.com/zaphoyd/websocketpp/blob/master/COPYING) |
| QR Code generator | obs-websocket | MIT | [qrcodegen.hpp](https://github.com/nayuki/QR-Code-generator/blob/master/cpp/qrcodegen.hpp) |
| LuaJIT | scripting | MIT | [COPYRIGHT](https://github.com/LuaJIT/LuaJIT/blob/v2.1/COPYRIGHT) |
| Python 3 | scripting | PSF-2.0 | [LICENSE](https://github.com/python/cpython/blob/3.12/LICENSE) |
| RNNoise | obs-filters | BSD-3-Clause | [COPYING](https://github.com/xiph/rnnoise/blob/master/COPYING) |
| SpeexDSP | obs-filters | BSD-3-Clause | [COPYING](https://github.com/xiph/speexdsp/blob/master/COPYING) |
| FreeType | text-freetype2 | FreeType License or GPL-2.0-or-later, at our choice | [LICENSE.TXT](https://github.com/freetype/freetype/blob/master/LICENSE.TXT) |
| zlib | libobs, obs-outputs | Zlib | [LICENSE](https://github.com/madler/zlib/blob/master/LICENSE) |
| uthash | libobs | BSD-1-Clause | [LICENSE](https://github.com/troydhanson/uthash/blob/master/LICENSE) |
| SIMDe | libobs | MIT | [COPYING](https://github.com/simd-everywhere/simde/blob/master/COPYING) |
| NVENC headers | obs-nvenc, obs-ffmpeg | MIT | [nvEncodeAPI.h](https://github.com/FFmpeg/nv-codec-headers/blob/master/include/ffnvcodec/nvEncodeAPI.h) |
| AMF headers | obs-ffmpeg (Windows) | MIT | [LICENSE.txt](https://github.com/GPUOpen-LibrariesAndSDKs/AMF/blob/master/LICENSE.txt) |
| Intel oneVPL | obs-qsv11 | MIT | [LICENSE](https://github.com/intel/libvpl/blob/main/LICENSE) |
| AJA NTV2 | aja | MIT | [LICENSE](https://github.com/aja-video/libajantv2/blob/main/LICENSE) |
| Detours, Vulkan headers | win-capture (Windows) | MIT; Apache-2.0 or MIT | [Detours](https://github.com/microsoft/Detours/blob/main/LICENSE), [vulkan.h](https://github.com/KhronosGroup/Vulkan-Headers/blob/main/include/vulkan/vulkan.h) |
| zstd | updater (Windows) | BSD-3-Clause or GPL-2.0, at our choice | [zstd.h](https://github.com/facebook/zstd/blob/v1.5.6/lib/zstd.h) |
| Sparkle | frontend (macOS) | MIT | [LICENSE](https://github.com/sparkle-project/Sparkle/blob/2.6.4/LICENSE) |
| libVLC | vlc-video, loaded only if the user has VLC | LGPL-2.1-or-later | [libvlc.h](https://github.com/videolan/vlc/blob/master/include/vlc/libvlc.h) |
| **FDK AAC** | obs-libfdk, **Flatpak only** | Fraunhofer FDK AAC license: ⚠️ **not compatible with the GPL**, [see below](#known-exception-fdk-aac-in-the-flatpak) | [NOTICE](https://github.com/mstorsjo/fdk-aac/blob/master/NOTICE) |

Linux only:

| Library | License | Read in |
| :--- | :--- | :--- |
| ALSA, JACK, PulseAudio (client libraries) | LGPL-2.1-or-later | [ALSA](https://github.com/alsa-project/alsa-lib/blob/master/include/pcm.h), [JACK](https://github.com/jackaudio/jack2/blob/develop/common/jack/jack.h), [PulseAudio](https://metadata.ftp-master.debian.org/changelogs/main/p/pulseaudio/pulseaudio_16.1+dfsg1-2_copyright) |
| libudev, libv4l2, GLib/GIO | LGPL-2.1-or-later | [libudev](https://github.com/systemd/systemd/blob/main/src/libudev/libudev.c), [libv4l2](https://github.com/gjasny/v4l-utils/blob/master/lib/libv4l2/libv4l2.c), [GIO](https://gitlab.gnome.org/GNOME/glib/-/blob/main/gio/gio.h) |
| libpci | GPL-2.0-or-later | [pci.h](https://github.com/pciutils/pciutils/blob/master/lib/pci.h) |
| PipeWire, libdrm, libva, Wayland, X11, XCB, xkbcommon, Fontconfig | MIT or the same style | [libva](https://github.com/intel/libva/blob/master/COPYING), [xkbcommon](https://github.com/xkbcommon/libxkbcommon/blob/master/LICENSE); the others from their Debian copyright files |
| libuuid | BSD-3-Clause | [COPYING](https://github.com/util-linux/util-linux/blob/master/libuuid/COPYING) |

NVIDIA's Audio and Video Effects (`nv-filters`, Windows) are not free
software. We do not ship them: the plugin loads them only if the user has
installed them. CMocka (Apache-2.0) and SWIG are used to test and to build,
and are not in the releases.

### FFmpeg in our releases

FFmpeg changes license with its build options, so we checked the ones of
each release:

| Release | Options | License of FFmpeg |
| :--- | :--- | :--- |
| Windows, macOS | `--enable-gpl --enable-version3` ([obs-deps script](https://github.com/obsproject/obs-deps/blob/2025-08-23/deps.ffmpeg/99-ffmpeg.zsh)) | GPL-3.0-or-later |
| Flatpak | `--enable-gpl` (`build-aux/modules/30-ffmpeg.json`) | GPL-2.0-or-later |

No release uses `--enable-nonfree`, which would forbid us to distribute it.
The codecs inside FFmpeg (Opus, Vorbis, libvpx, SVT-AV1, libaom) have BSD
licenses.

## Why our releases are under GPL version 3

Two kinds of parts cannot be mixed with code under GPL version 2 only, but
can be mixed with GPL version 3:

- FFmpeg on Windows and macOS, built under GPL version 3;
- parts under Apache-2.0 (Khronos headers, Open Sans).

OBS Studio is under "version 2 **or any later version**", so we are allowed
to choose version 3 for the whole program. No part is under GPL version 2
only: where a file offers it (Quick Sync, Qt, zstd), we use its other
choice.

In practice, nothing changes for people who use or modify FOV Software:
they must still keep the notices, give the source code, and stay under the
GPL.

## Known exception: FDK AAC in the Flatpak

`build-aux/com.flexible_output_view.FOV.json` has `-DENABLE_LIBFDK=ON`, like
the Flatpak of OBS Studio. It adds an audio encoder that uses the FDK AAC
library. The Free Software Foundation says that its license is
["incompatible with any version of the GNU GPL"](https://www.gnu.org/licenses/license-list.html#fdk).

- **Where:** only the Flatpak. The option is off by default, so the Windows
  and macOS releases do not have it.
- **Our choice:** we know about it, and we keep the same setup as OBS Studio.
- **If you distribute your own Flatpak** and want to avoid the question, set
  the option to `OFF`. The program then uses the AAC encoder of FFmpeg, which
  is already the default one for FOV streams (`frontend/utility/FOVSystem.hpp`).

## Notices shipped with the program

The license texts are in `frontend/data/license/`, which is copied into every
release:

| File | Content |
| :--- | :--- |
| `gplv2.txt` | GPL version 2, shown in the About window |
| `gplv3.txt` | GPL version 3, the license of the programs we release |
| `third-party-notices.txt` | Copyright and license of each part made by other projects |

Check this page and `third-party-notices.txt` again when the OBS version,
`buildspec.json` or `build-aux/modules/` changes.
