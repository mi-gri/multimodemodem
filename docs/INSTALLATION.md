# Installation — MultiModeModem 0.27.1

Download the installer or portable package matching your system from
[GitHub Releases](https://github.com/mi-gri/MultiModeModem/releases). Close MM before installation.

| System | Installer | Portable |
| --- | --- | --- |
| Windows x64 | AutoCPU EXE selects Compatible/AVX2 automatically | Compatible or AVX2/FMA ZIP |
| Ubuntu 24.04 / Mint 22.x x64 | RUN or DEB | TAR.GZ or ZIP |
| Fedora 43 x64 | RUN or RPM | TAR.GZ or ZIP |
| macOS 15+ Intel / Apple Silicon | PKG | app ZIP or DMG |

Linux: run `bash <installer>.run`, `sudo apt install ./<package>.deb` or
`sudo dnf install ./<package>.rpm` as appropriate. RUN wraps the matching native
package. Native packages use system dependencies; portable packages include their
Qt/Hamlib runtime. Mint 21.x, LMDE and other Linux bases require a compatible build.
Extract Linux portable archives into a writable folder and launch `AppRun`.
Windows packages are unsigned; macOS packages are ad-hoc signed.

## Settings, logbook and updates

Managed installations use per-user directories:

| System | Settings | Default logbook |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%/MultiModeModem/settings.m3cfg` | `%LOCALAPPDATA%/MultiModeModem/logbook.adi` |
| Linux | `~/.config/MultiModeModem/settings.m3cfg` | `~/.local/share/MultiModeModem/logbook.adi` |
| macOS | `~/Library/Preferences/MultiModeModem/settings.m3cfg` | `~/Library/Application Support/MultiModeModem/logbook.adi` |

Linux XDG overrides and explicitly chosen logbook paths are respected. Portable
copies retain executable-adjacent data. Back up settings, ADIF files and recordings
before replacing a portable folder; do not delete the old copy until checked.
Uninstalling MM must not be used to delete personal data.

Several configurations: `MultiModeModem --config NAME` uses `configs/NAME.m3cfg` in
the settings folder (created as a copy of the default settings), `--config FILE.m3cfg`
a file of its own. Only one instance runs per configuration: a second start on the
same settings file shows a message and exits, because both would overwrite each
other's settings and logbook. Instances with different configurations run side by
side. A lock left by a crashed instance (`settings.m3cfg.instance`) is taken over.

Start menu: a plain start without arguments shows a menu with version, build and the
configurations to choose from (Settings → Display / FT colours → Program start switches it off for
the whole installation; stored as `.startup-menu` in the settings folder). `--config NAME`
starts that configuration directly, `--startupmenu` always shows the menu; help, version
and test or analysis calls never show it. Cancel ends the program.

Operating profiles: `--cb` starts m³ for CB radio (configurations in the subfolder `cb`, logbook `logbook-cb.adi`,
transmits only within the CB range); a CB configuration opens only with `--cb`, also together with `--config`.
`--emcomm` is for emergency communications: it works on a temporary copy of the chosen configuration that is deleted
at the end (logbook `logbook-emcomm.adi`) and never transmits automatically. Both show a notice at every start.

Help provides update checking and its startup setting. Published prereleases are
included; versions and build numbers determine ordering, independently of Latest.
Downloads require a matching asset and SHA256SUMS. Managed installations use the
installer; portable updates keep a backup and verify the new executable before restart.
Stop transmission and automation before updating. An old updater may need one manual install.

If APT reports an unfinished operation, complete `sudo dpkg --configure -a` before
retrying. The installer does not repair unrelated packages automatically.

Configuration files end in `.m3cfg` (MadModem used `.mad`). Old `settings.mad`
and `configs/NAME.mad` files are converted at start: the file is renamed to
`.m3cfg`; an existing `.m3cfg` is never replaced. Older program versions do not
find the renamed file.
