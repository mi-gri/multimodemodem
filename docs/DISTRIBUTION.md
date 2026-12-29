# GitHub distribution — MultiModeModem 0.27.1

Copy the complete source directory contents into the repository root, including
`.github`. To clean up documents left after overlaying an older source tree,
optionally run `python3 scripts/clean_legacy_docs.py --apply` before committing.
The script removes only explicitly listed retired documents and preserves current
manuals, source code, upstream notices and unrelated files. Replacing files alone
does not remove old tracked documents from GitHub. Documentation cleanup is a
repository maintenance operation and does not block compilation or packaging.

**Build installers** runs on main/master pushes, version tags and manual dispatch.
It builds Windows UCRT64, Ubuntu 24.04, Fedora 43 and both macOS architectures.
After all jobs succeed, it publishes portable archives, EXE/RUN/DEB/RPM/PKG
installers and SHA256SUMS. Native Linux packages are the same payloads wrapped by RUN.

Branches: `release/<version>` carries the release candidate (only bug fixes, builds `build-<version>-N`
pre-releases); `main` carries the beta of the next version. The tag `v<version>` on the release branch
publishes the real release. Installations offer only real releases unless "Include beta versions" is on.

A branch build creates a numbered prerelease (`build-0.27.1-N`). Tag `v0.27.1` creates
a version release. The tag must match all source metadata; the source-check job
rejects mixed versions. Run the workflow on the new commit, not an older run.
Only the publish job requests `contents: write`; the normal GitHub token is used.
Repository policy must allow release writes. Immutable releases require a new version.

`github.run_number` becomes the compiled build number on every platform; the source
commit is embedded too. Updating a release preserves operator notes and refreshes
its machine-readable build/commit identity. Build numbers are not reset per version.

The separate **Full regression suite (manual)** runs the extended checks with the installers' Qt 6.12.1.
Native installer/runtime checks belong to the distribution jobs. Signing with
Windows/Apple publisher credentials is not configured.

## Build tools

- **Fixed:** GitHub Actions by commit, container images by digest, aqtinstall with all its
  dependencies by version and hash (`.github/aqt-requirements.txt`), the Qt version, and Inno
  Setup where the runner image has none. aqtinstall checks the Qt archives against the
  checksums Qt publishes.
- **Not fixed:** packages of Ubuntu, Fedora, Homebrew and MSYS2, and tools that are part of
  the runner images. These repositories serve only current packages; a fixed list would break
  the build within weeks. Every build writes the versions it used into its log.
- **Renew:** the image digests and the requirements file by hand, together with a manual run
  of both workflows on a test branch.

## Hardening

`M3_HARDENING` (on) builds the program, its libraries and the bundled Hamlib with a stack
protector; on Linux also with checked libc functions, stack clash protection, as a position
independent program with read-only relocations; on Windows with address randomisation and
non-executable data. A switch the compiler does not support is left out.
`scripts/check_hardening.py <program>` looks at a finished program; the Linux jobs fail if
something is missing, the Windows job prints a warning.

## Update signing

The publish job signs `SHA256SUMS.txt` with an Ed25519 key and uploads the raw
64-byte signature as `SHA256SUMS.txt.sig`. m3 installs an update only when that
signature verifies against a public key compiled into the program
(`updates/UpdateSigningKeys.h`); otherwise it only opens the release page. A
release copied or altered without the private key therefore cannot be installed
through the updater.

The first line of the signed list names the release identity,
`# MultiModeModem release <version> build <run number>`. Package names carry no
build number, so m3 also requires that this signed line matches exactly the
version and build it offers; an older signed package of the same version cannot
be presented as a newer build. `sha256sum -c` skips the line.

- **Secret:** `M3_UPDATE_SIGNING_KEY` holds the private key in PEM form, as a secret of
  the environment `release-signing` (or, not protected, of the repository). Without it, or with a key whose public half is not listed in
  `UpdateSigningKeys.h`, the publish job stops before anything is uploaded.
- **Protect the key:** a repository secret can be read by any workflow of anyone with
  write access, and a push to `main` is signed without a question. In the repository
  settings, Environments > `release-signing`: required reviewer (the maintainer, self-review
  allowed), deployment branches and tags limited to `main`, `release/**` and tags `v*`,
  administrators may not bypass. Add `M3_UPDATE_SIGNING_KEY` there from the offline backup,
  let one release run through, then delete the repository secret. From then on every
  publish job waits for the approval; builds and tests run without it. Branches whose
  workflow does not name the environment (`release/0.26.12`) can no longer publish then.
- **Create a key:** `openssl genpkey -algorithm ed25519 -out key.pem`; the public
  key in hex is `openssl pkey -in key.pem -pubout -outform DER | tail -c 32 | od -An -tx1 | tr -d ' \n'`.
  Keep an offline backup of the private key: losing it means clients only accept
  releases after a manual installation of a build with a new key.
- **Rotate:** add the new public key, publish one release signed with the old
  key, then switch the secret to the new key and remove the old public key.
- **Check by hand:** `openssl pkeyutl -verify -pubin -inkey pub.pem -rawin -in SHA256SUMS.txt -sigfile SHA256SUMS.txt.sig`.

Versions built before this check do not verify the signature; the protection
applies once a signing-aware m3 is installed.

## Licenses of bundled libraries

MultiModeModem is GPL-3.0-or-later (`LICENSE.md`). Every published package must
let users obtain the corresponding source (GPLv3 section 6). The m³ source is
the Git tag or commit embedded in the build (`--build-info`); the GitHub
release links it. The packages also bundle libraries built by others:

| Package | Bundled libraries | Source of the exact versions |
|---|---|---|
| Windows (MSYS2 UCRT64) | Qt 6 (LGPL-3.0), FFTW3 (GPL-2.0+), OpenSSL 3 (Apache-2.0), libusb (LGPL-2.1+), zlib, GCC runtime (GPL-3.0 with runtime exception), winpthreads (MIT) | MSYS2 package sources: https://github.com/msys2/MINGW-packages and the source tarballs at https://repo.msys2.org/mingw/sources/ |
| Windows, Linux, macOS | Hamlib (LGPL-2.1+), linked statically | built from `third_party/hamlib_lgpl/source` in this repository |
| macOS | Qt 6.12.1 (LGPL-3.0) from the official Qt archives | https://download.qt.io/official_releases/qt/6.12/6.12.1/src/ |
| macOS (Homebrew) | FFTW3 (GPL-2.0+) | Homebrew formulae name the upstream source URL and checksum: https://github.com/Homebrew/homebrew-core |
| Linux portable / RUN | Qt 6.12.1 (LGPL-3.0) from the official Qt archives | https://download.qt.io/official_releases/qt/6.12/6.12.1/src/ |
| Linux portable / RUN | FFTW3 and the other dependencies from Ubuntu 24.04 or Fedora 43 | `apt-get source` / `dnf download --source` for the versions of that distribution |

Qt is linked dynamically, so users can replace it (LGPL). Hamlib is linked
statically on every platform, so all packages carry the same, current rig
support (the distributions' Hamlib can be too old, e.g. for the FTX-1); its
complete source and build script are in this repository, so the program can be
rebuilt against a changed Hamlib. The
libraries' license files stay next to them where the deployment tools copy
them; keep them when repackaging. When publishing a release, note the MSYS2,
Homebrew and distribution snapshot (date) in the release text, so the exact
versions can be found later. This section is a summary, not legal advice.

## Distribution repositories

GitHub DEB/RPM downloads support direct installation. PPA Launchpad and Fedora Copr
are options for additional update repositories. Official Debian/Fedora inclusion
requires rebuildable source packages, packaging review and ongoing maintenance;
a binary DEB or RPM alone is not a submission. Source packaging for those repositories
is separate work. No external repository is configured by these sources.
