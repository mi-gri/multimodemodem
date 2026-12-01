# Architecture — MultiModeModem 0.26.12

MultiModeModem is a C++17 Qt Widgets application. Audio capture and bounded decoder
queues run independently of GUI rendering. CAT/PTT, waveform preparation and
logbook persistence use workers; the GUI owns FT session decisions and UI state.

FT8/FT4 decoders live in `modems/ft8/`, with shared protocol helpers and the adapted
FT reference sources under `third_party/`. RX publishes early results and boundary
recovery results. Doppler/drift support remains in the FT RX/TX paths. FFTW planner
access is synchronized. `FtQsoSequencer` is the deterministic decision core;
`FtSlotScheduler` and the audio worker handle UTC TX execution.

`FtAutomationLog.cpp` observes existing GUI automation decisions. It writes the
same context to Runtime log and optional structured session diagnostics. Its
bounded suppression state never gates candidates, sequencing, TX or retries.

`runtime/SessionDiagnostics` writes bounded-queue compressed JSONL on its own
thread, with redaction, periodic flushes, loss markers and shutdown drain.
`utils/InstallationPaths.h` separates managed per-user data from portable data.
`updates/UpdateController` checks published versions/builds and verifies downloads.

CW native/neural receivers, CW/RTTY skimmers, Q65 and MSK144 are independent modem
subsystems. Other audio/text/image modes retain their own workers and state.
See [MSK144](msk144/README.md), [Q65](q65/README.md), [JS8](js8/README.md) and [skimmers](skimmers/README.md).
Legal attribution and pinned source inventories are linked from
[third-party notices](../THIRD_PARTY_NOTICES.md).

## MainWindow source files

`MainWindow` (`mainwindow.h`) is implemented in topic files; `mainwindow.cpp` keeps the
constructor and destructor. Each file implements `MainWindow` members of one area:

| File | Area |
| --- | --- |
| `SetupUi.cpp` | building the window: side panel, widgets, connections, help, mode menu |
| `RuntimeSettings.cpp`, `SettingsUi.cpp` | settings applied and saved; Settings dialog (also deferred during TX) |
| `RxControl.cpp`, `AudioWaterfallUi.cpp` | receiving, mode change; audio devices, DSP, waterfall |
| `TxSession.cpp`, `WindowShutdown.cpp` | keying and releasing PTT, TX start/stop, Tune; program end |
| `RigUi.cpp`, `BandSchedulerUi.cpp`, `BandTxUi.cpp`, `ModeFrequencyUi.cpp` | CAT, bands, QSY plan, TX band permission |
| `FtPageUi.cpp`, `FtDecodeTableUi.cpp`, `FtSession.cpp`, `FtAutomation.cpp`, `FtTransmit.cpp`, `FtCqWorkListUi.cpp`, `FtAutomationLog.cpp` | FT8/FT4: page, decode table, QSO session, Auto mode and queue, FT TX |
| `TextModesUi.cpp`, `ContestUi.cpp`, `RttyBrowserUi.cpp` | RTTY, PSK, MFSK, CW, Hell; contests |
| `WeakSignalUi.cpp`, `Js8Ui.cpp`, `WsprUi.cpp`, `ImageModesUi.cpp`, `RadioTelescopeUi.cpp` | MSK144/Q65, JS8, WSPR, WEFAX/SSTV, radio telescope |
| `LogbookUi.cpp`, `CatRotatorUi.cpp`, `LocalizationUi.cpp`, `AppMenus.cpp`, `AutomodesUi.cpp` | logbook and uploads, rotator, language, menus |

Helpers shared by these files are in `MainWindowDetail.h` (namespace `m3mw`), the FT
logbook state of the decode table in `logbook/FtLogbookLookup`. Source checks in
`scripts/` read all MainWindow files through `scripts/m3_sources.py`.
`tools/mainwindow_split.py verify <revision>` checks that every `MainWindow` function
exists exactly once and unchanged.
