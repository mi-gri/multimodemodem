# Building MultiModeModem 0.27.1

Build from the root of the m³ source tree. You need CMake 3.16 or later, a
C++17 compiler that supports `-ftrivial-auto-var-init=zero`, Qt 6.5 or later,
Hamlib, double-precision FFTW3 and zlib development libraries. Qt 5 builds
are no longer supported on this branch.

The required Qt modules are Widgets, Network, Multimedia, SerialPort,
OpenGLWidgets and PrintSupport. The QSO map uses m³'s built-in renderer.
It fetches OpenStreetMap tiles through Qt Network and uses the bundled world
map when online tiles are unavailable.
Qt Help and `qhelpgenerator` are optional for the compiled help collections.
The Linux and macOS installer workflows use Qt 6.12.1 from the Qt archives.
Windows uses the Qt 6 packages from MSYS2 UCRT64. The installer workflows
build and link the Hamlib source included under `third_party/hamlib_lgpl`.

## Ubuntu 24.04 / Mint 22.x (x86-64)

Install the prerequisites and the same Qt kit used for the Linux installers.
If you already have this Qt kit, use its installation directory as `qt_root`.

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config python3 python3-venv \
  autoconf automake libtool zlib1g-dev libfftw3-dev libgl1-mesa-dev libegl1 libopengl0 \
  libfontconfig1 libdbus-1-3 libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 \
  libxcb-image0 libxcb-keysyms1 libxcb-render-util0 libxcb-shape0 libxcb-xkb1 \
  libpulse0 libva2 libva-drm2 libwayland-client0 libwayland-cursor0 libwayland-egl1

python3 -m venv "$HOME/.venvs/m3-aqt"
"$HOME/.venvs/m3-aqt/bin/python" -m pip install --require-hashes -r .github/aqt-requirements.txt
"$HOME/.venvs/m3-aqt/bin/python" -m aqt install-qt linux desktop 6.12.1 linux_gcc_64 \
  -m qtmultimedia qtserialport qtpositioning qtimageformats qtshadertools -O "$HOME/Qt"
qt_root="$HOME/Qt/6.12.1/gcc_64"

cmake -S . -B build-qt6 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$qt_root" -DM3_REQUIRE_HAMLIB=ON -DM3_AUTOBUILD_HAMLIB=ON \
  -DBUILD_TESTING=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build-qt6 --parallel 2
```

The executable is `build-qt6/MultiModeModem`. Start with a fresh build directory
when switching from Qt 5 or changing the CMake generator. If you already have a
Qt 6 build directory, reuse its generator and Qt kit. The Fedora 43 dependency
list and packaging steps are in the [installer workflow](../.github/workflows/build-distribution.yml).

## Windows and macOS

- **Windows x64.** In an MSYS2 **UCRT64** shell, install the packages listed in
  the [installer workflow](../.github/workflows/build-distribution.yml) and run
  `bash scripts/build_windows_msys2.sh`. It builds the baseline and AVX2 variants.
- **macOS.** Install Xcode Command Line Tools and the Homebrew packages `cmake`,
  `ninja`, `pkg-config`, `autoconf`, `automake`, `libtool` and `fftw`. Install the
  Qt 6.12.1 macOS kit (`clang_64`) with `qtmultimedia`, `qtserialport` and
  `qtimageformats` as shown in the installer workflow. Set `QT_PREFIX` to the
  kit directory, for example `$HOME/Qt/6.12.1/macos`, and run
  `MACOSX_DEPLOYMENT_TARGET=15.0 bash scripts/build_macos.sh`. Release packages
  target macOS 15 or later and build separately for Intel and Apple Silicon.

## Tests and build numbers

Enable tests at configure time with `-DBUILD_TESTING=ON`. On Linux, run CTest
from an isolated test environment with no access to the live station or network.
Run the settings UI regression separately with a test display.

```bash
env -u DISPLAY -u WAYLAND_DISPLAY ctest --test-dir build-qt6 --output-on-failure \
  -E '^m3_settings_ui_regression$'
ctest --test-dir build-qt6 --output-on-failure -R '^m3_settings_ui_regression$'
```

The manual
[GitHub regression workflow](../.github/workflows/source-regression.yml) also
runs the FT probes and sanitizer checks. Those scripts use the Unix Makefiles
generator and need `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`.

Leave `M3_BUILD_NUMBER` and `M3_BUILD_COMMIT` unset for ordinary local builds.
m³ assigns a local `dev` number per build directory and records the short Git
commit when available. Official builds get their release identity from CI.
See [distribution](DISTRIBUTION.md) for packaging and deployment checks.
