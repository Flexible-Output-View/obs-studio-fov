# OBS Studio for FOV

This repository contains a customized distribution of **OBS Studio**, specifically optimized for seamless integration with the **Flexible Output View (FOV)** ecosystem.


## Quick Links

* 📥 **Downloads:** Grab precompiled binaries via the [GitHub Releases Page](https://github.com/Flexible-Output-View/obs-studio-fov/releases).
* 📚 **Documentation:** Step-by-step guides for installation, building, and contributing are available in the [Official FOV Documentation](https://flexible-output-view.github.io/documentation-fov).
* 🌐 **Web Stack:** Designed to work hand-in-hand with the [FOV Web Stack](https://github.com/Flexible-Output-View/web-fov).
* 🔗 **Upstream Source:** For the official, unmodified project, refer to the [Upstream OBS Studio Repository](https://github.com/obsproject/obs-studio).
* 🛡️ **Dependency Tracking:** See [docs/DEPENDENCY-TRACK.md](docs/DEPENDENCY-TRACK.md) for the OWASP Dependency-Track SBOM pipeline.

---

## CI Status
| Component / Pipeline | Main (Production) | Dev (Development) |
| ---: | :--- | :--- |
| **FOV Integration Test** | [![FOV Integration Test](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-integration-test.yml/badge.svg?branch=master)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-integration-test.yml) | [![FOV Integration Test](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-integration-test.yml/badge.svg?branch=dev)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-integration-test.yml) |
| **Code Analysis** | [![FOV Linux CI & Analysis](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-scan-linux.yml/badge.svg?branch=master)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-scan-linux.yml) | [![FOV Linux CI & Analysis](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-scan-linux.yml/badge.svg?branch=dev)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-scan-linux.yml) |
| **Windows and macOS Build** | [![FOV Windows & macOS Builds](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-win-mac.yml/badge.svg?branch=master)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-win-mac.yml) | [![FOV Windows & macOS Builds](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-win-mac.yml/badge.svg?branch=dev)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-win-mac.yml) |
| **Linux Flatpak Build** | [![FOV Flatpak Build](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-flatpak.yml/badge.svg?branch=master)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-flatpak.yml) | [![FOV Flatpak Build](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-flatpak.yml/badge.svg?branch=dev)](https://github.com/Flexible-Output-View/obs-studio-fov/actions/workflows/fov-build-flatpak.yml) |


---

## 📄 License

This fork is distributed under **GPL-2.0-or-later**: the `COPYING` file is
the GPL version 2 text, and the source headers (e.g. `libobs/obs.c`) grant
the code under version 2 or any later version. Upstream OBS code remains
under its authors' copyright; FOV modifications are by The FOV Team (see
`AUTHORS`). Bundled and linked dependencies keep their own licenses —
see [docs/licenses.md](./docs/licenses.md) for the verified inventory.

---

## 👥 Maintainers

| Name | GitHub |
|------|--------|
| Raphael Scandella | [@RaphxelS](https://github.com/RaphxelS) |
| Samy Nasset | [@Slymoz](https://github.com/Slymoz) |
| Lucas Loustalot | [@LucasLoustalot](https://github.com/LucasLoustalot) |

---

> [!IMPORTANT]
> To learn how to install, build from source, or contribute to this repository, please visit our [Official Documentation Hub](https://flexible-output-view.github.io/documentation-fov).