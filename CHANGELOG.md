# MultiModeModem (m³) changelog

MultiModeModem (m³) is based on MadModem by IZ6NNH; the MadModem entries follow below.

## m³ 0.27.1 (beta, branch main)

- New features go here; the release candidate 0.26.12 lives on branch release/0.26.12 (bug fixes only).
- New mode JTTY (compatible with WSJT-X 3.3.0-beta14, whose format may still change): free text without time slots. All
  signals in the passband are decoded, one line per station. ➤ goes on air and sends what you type, word by word; RX
  sends the rest and receives again, Stop ends at once; without text the transmission ends after a minute. Uses the six
  text macros of the other text modes. Separate RX and TX frequency: left click in the waterfall sets RX (green), right
  click TX (red). Reports are SNR values in dB. The CQ macro goes out in the short form "CQ <call> CQ" of WSJT-X (1.9 s).
  No contest functions yet.
- MSK144 and Q65 can transmit again from the window: a double-click on a standard message sends it in the next slot, as in
  FT8; the TX button sends the selected one. Texts you type stay until the station or report changes. An empty row sends
  nothing (it would have sent a CQ).
- MSK144: your own signal is shown in the waterfall while you transmit, like in the other modes.
- MSK144 reception: the decoder looked for the centre frequency in the wrong place and missed most messages, also strong ones.
  It now searches the way WSJT-X does, over the whole tolerance range, in about a twentieth of the computing time.
- Translations: logbook, Cabrillo assistant, settings (sound card calibration, CAT hints, rotator), presets and status texts were
  partly or completely English; they are now in all six languages, also the colour, file and print dialogs and the standard
  buttons. Half-translated texts are corrected. The program log stays English.
- Keyboard modes (JTTY, RTTY, PSK, MFSK, CW, Feld Hell): the waterfall keeps its history over TX and the return to RX.
- JS8, JTTY, MSK144 and Q65: the QSO form shows SNR sent and SNR received instead of RST and is filled in from the received signal and
  from the report the other station sends; an unknown SNR stays empty in the log instead of 599. The MSK144 and Q65
  standard messages send the measured SNR instead of a fixed report.
- Portable update: the update to this version no longer rolls itself back (the program reported its build in a form the
  updater did not accept). The update to 0.26.12 has this fault: portable copies of older versions get 0.26.12 by hand only.
- CAT PTT: if m³ crashes while transmitting or ends without a confirmed PTT OFF, the next start sends PTT OFF first and
  blocks TX until the radio confirms it. If the file that remembers this cannot be written, PTT ON is refused.
- Ham Radio Deluxe: a late or stray reply never confirms PTT OFF; after a timeout the connection is dropped and PTT OFF is
  sent again on a new one. PTT OFF counts only when the TX button in HRD also reads back as released.
- Received JS8 text is never shown as HTML.
- Logbook: names and comments written in Latin-1 by other programs survive delete and import; a comment such as "tnx <3" no
  longer blocks the logbook; before the file is rewritten a backup is kept in "m3-logbook-backup" next to it (the newest ten).
- FT8/FT4 Auto: an R-report of a station without a running QSO is answered with a report; a QSO without anything to send no
  longer blocks the queue.
- Minor points of an external audit: CSV export writes values such as "=..." as text and replaces an older export only when
  complete; PSK Reporter never sends spots of an old callsign under a new one; NTP answers must belong to the query; a login in
  an address does not reach the session log; Windows loads OpenCL and w32tm only from the system folder, and the installer
  removes libraries of the previous version; the QSO sent by UDP carries the right program name length.
- JS8: AGN? repeats a message only to its addressee; the block list also counts for stations behind a relay; an unread or stored
  message is never dropped for a new one (at most 100 open ones per sender); without callsign or locator the automation stops
  without a warning window every second; line breaks in received text no longer look like lines of their own.
- The program and Hamlib are built with stack protector and further hardening on every platform that supports it.
- FT8/FT4: the CQ destination can be typed (CQ DL, CQ PA ...); own ones stay in the list. Country prefixes are looked up in the
  country file for "Work only stations in my CQ destination" and for skipping directed CQs of others. A prefix with a digit
  (CQ 9A, CQ 4X) goes out as free text without locator if it fits into 13 characters.
- Logbook: a QSO that cannot be saved is copied to a file in the data folder at once and saved at the next start; before, it
  was lost when the desktop session ended or the program crashed.
- Wavelog/Cloudlog: the file with QSOs not yet uploaded is never replaced when it cannot be read or another m³ is using it;
  QSOs with umlauts in several fields are read back completely.
- JS8: a stored message (MSG TO:) counts as delivered only after its transmission ended normally; a refused, stopped or
  failed one stays stored.
- JS8 Auto: all automatic transmissions together (answers, heartbeats, CQ) are limited to 3 minutes within 10 minutes; after
  every own transmission one period is for listening. A single automatic transmission longer than 3 minutes is dropped.
- Ctrl+F1 to Ctrl+F6 send the six text macros in every text mode.
- `--cb`: m³ for CB radio. CB callsigns are accepted; transmits only on 26.330-27.410 and 27.595-27.997 MHz, by hand and
  automatically; own configurations (listed and opened only with `--cb`) and own logbook; a notice at every start.
- `--emcomm`: emergency communications. Transmits by hand on every frequency, never automatically (no Automodes, no QSY plan); any
  callsign is accepted; an orange warning at every start; the configuration is used but not changed; own logbook.
- F3 opens and closes the FT queue window.
- New row below the menu bar: buttons for preferred modes (left) and preferred bands (right, moved there from the
  frequency area). Chosen in Settings > Bands; what does not fit is in the "»" menu; hidden without a choice. The modes
  are ordered FT8, FT4, JS8, the other modes, SSTV and WEFAX last in every list.
- JS8 on 11 m shows CB callsigns; PSK Reporter has a switch "Amateur radio only" (on by default).
- FT queue: "Keep" for any number of stations (they do not expire and stay after an attempt without reply; a worked kept
  station stays visible until removed); kept stations survive a restart on the same band. Valuable CQs (new DXCC, new
  DXCC on this band) stay 60 minutes (Auto dialog). Two automatic attempts without reply per station, then manual only.
- FT queue window: "Wanted" marks stations to wait for (also ones not heard yet) and "Stage 1: answer only wanted
  stations" is set there; with that rule and no wanted station Auto stage 1 pauses. A band change clears them.
- FT: when the station I called after its CQ starts a QSO with somebody else, my call ends and the station goes back to
  the queue (no attempt counted) until it calls CQ again; a reply to me in the same slot wins.

## m³ 0.26.12 (release candidate, branch release/0.26.12)

- Logbook: the ADIF file may be used alternately with another program (WSJT-X): finish its QSOs and close it before
  deleting or importing, which rewrite the whole file. The delete and import dialogs and the help say so; a program that
  has the file open right now is named. A change m³ notices right before replacing the file stops without a change.
- ADIF import checks the whole file first: a read error, a damaged field or a record cut off at the end imports nothing
  and leaves the logbook unchanged (before, the readable part of a cut record was imported and reported as success).
- Start menu: shown at every normal start with the m³ logo, version and build; Settings > Display / FT colours >
  Program start switches it off for the installation. `--config NAME` starts directly, `--startupmenu` always asks;
  calls with other arguments (version, help, tests) or without a screen never ask.
- FT decode colours: a colour you chose is shown exactly as chosen, also in a dark theme (only the built-in light
  defaults are darkened there); a chosen text colour is only replaced when it would be practically invisible.
- FT queue: the Auto idle pause keeps the queue (entries still expire); "Next" during the pause only marks the station.
- Auto dialog: "Wanted stations" instead of "Waiting for".
- Logbook statistics: country and DXCC of QSOs without COUNTRY/DXCC fields (WSJT-X writes none) come from the
  callsign (cty.csv); before, such QSOs counted as "Unknown" (here 13 507 of 13 756). Unique DXCC counts each entity once.
- Auto mode is no longer switched off when settings confirmed with OK during a transmission are applied after it.
- JS8: a transmission that ended normally is shown as done (before: "stopped", because a frame ends before its slot);
  a stopped or failed one shows only the frames that went out whole.
- Source: `mainwindow.cpp` (30 700 lines) is split into topic files (see docs/ARCHITECTURE.md); the program behaves as
  before. A change in one area now rebuilds one small file (decode table: 16 s instead of 126 s, 0.5 GB instead of
  1.9 GB of memory). A logbook answer recolours only the rows of the stations answered (600 rows: 0.8 ms instead
  of 49 ms).
- Logbook window: sorted by UTC with the newest QSO on top by default (clicking a column header sorts as before).
- Double message in the other direction: while my QSO with B is at the report, a station A whose QSO I had left with my report (paused,
  e.g. after a double-click to B) and who now sends his R-report gets RR73 in the next report to B: "A RR73; B <MYCALL> -nn". A is
  complete and logged, B goes on. Same conditions as the double message (switch on, FT8, standard calls) and those of a resumed QSO;
  before, A waited in the caller queue until B was done and was usually gone by then.
- A band change clears the FT DX call and grid and resets Tx1-Tx6, as "Clear DX" does, but without blocking that station for 15 minutes
  and without serving the next caller (the Auto stage is paused by the band change anyway).
- FT: a message with the placeholder DXCALL (empty DX field) is never transmitted; after Clear DX or a band change the CQ (Tx6) is the
  selected message. Before, a TX press after a given-up QSO and a band change sent the old report to the station of the old band.
- Auto stages 3/4: changing from answering to CQ no longer empties the queue; the CQs heard stay (refreshed when the station calls again,
  gone after 5 minutes). STOP, a pause or Auto off still clear them. A station you queued or marked "Next" in the last two minutes keeps
  the stage answering instead of starting a CQ series.
- Tx1-Tx6 table fits again without scrolling (its height followed the header's size hint, not the header as laid out).
- RX focus: the QSO activity table on the right now also shows every decode within 10 Hz of the RX marker, as the Rx Frequency window of
  WSJT-X (before, only lines to me and my own transmissions). The view filters of the decode table apply there too. Automatic answers keep
  their checks.
- FT queue: "Add selected CQs" is now "Add call" and adds the sending station of any selected line, whatever it sent; the station is
  called as soon as it calls CQ or ends a QSO (RR73/73). Ctrl + right click on a decode line adds its station without opening the queue.
- FT8/FT4 Tx1-Tx6 numbered and ordered as in WSJT-X and JTDX: Tx1 locator, Tx2 report, Tx3 R-report, Tx4 RR73, Tx5 73, Tx6 CQ at the
  bottom (was CQ as Tx1 at the top). Only the view changed; the sequencer is the same.
- Tx1 can be skipped (as "Skip Tx1" in JTDX): Ctrl + left click on the Tx1 row switches it off (row greyed) and on again; answers then
  start with the report (Tx2) instead of the locator, for a double-click and in Auto mode. The setting is kept.
- Auto stage 4 keeps listening while it calls CQ: a station to answer (CQ or end of a QSO with RR73/73) ends the CQ series; a CQ that is
  only armed is withdrawn, one on air is finished first. In stages 3 and 4 a station you add to the queue or mark "Next" also ends a CQ
  series. Before, the stage answered nobody until its CQ series was over.
- Auto mode answers stations that end a QSO with RR73 or 73 ("X Y RR73": Y is called in the next slot), in every stage that answers (1, 3,
  4), as the stage names always said. Same checks and the same rank as a CQ (CQ target of my CQ, worked, blocked, Clear DX, pause after no
  reply, plausible call, no AP decode); a station that goes on working somebody else is not called. Before, only CQs were answered, so a
  station working a pile-up without calling CQ was never called.
- Settings can be opened during a transmission (in Auto mode m³ transmits almost every other slot). OK during a transmission applies the
  settings when it has ended (CAT/PTT, audio devices and TX level are never reconfigured under a keyed transmitter); CAT and PTT test buttons are
  refused while transmitting. Closing m³ before that keeps the values for the next start (a new logbook file only after it loaded).
  Only the values changed in the dialog are applied; values changed meanwhile (QSY plan, rotor calibration) stay. While a CAT/PTT test
  configuration from Settings or the sound card TX tone is active, nothing keys; the TX calibration is refused during a transmission.
- Auto mode stages (one control instead of the "Auto QSO" button and the "CQ retry" box): 0 no automatic answers and no automatic CQ (manual QSOs only), 1 respond to CQ/RR73/73 only, 2 call CQ only,
  3 alternate (after N QSOs), 4 CQ only when no target was there for M slots. Auto mode is never restored after a start (it is off
  every time; switching it on shows the notice). STOP, a mode change and a band change pause the stage until it is selected again.
  The stage planner is a small tested class (FtAutoPlanner); all transmit gates are unchanged.
- Double message (FT8, setting \"Allow double messages\" in Automodes -> FT8/FT4, off by default, independent of Auto mode): when RR73 goes to a station and a
  regular caller who called with his locator in the same kind of slot is waiting in the queue, ONE transmission \"A RR73; B <my call> -nn\" finishes the first
  QSO and gives the second station his report; his QSO continues like after a plain report (the plain report is repeated if he does not answer). The caller
  passes the same checks as any queued caller; both calls must be standard callsigns; an aborted transmission puts him back in the queue.
- Idle pause: Auto mode pauses the stage after N minutes without a completed QSO (Automodes -> FT8/FT4, default 30, 0 = never; a running QSO or an operator
  transmission counts as activity), so a quiet band can no longer keep the transmitter calling CQ for hours (seen: ~395 CQs in six hours). Stage 1 has a list
  \"Waiting for\" (callsigns): while a listed station is not worked, the pause is suspended and his CQs and calls come first in the queue; optionally only
  these stations are answered; a station leaves the list when the QSO with him is complete.
- Audit follow-up: the waiting list suspends the idle pause only with "Answer only these stations" (otherwise Auto answers everybody and the pause stays in
  force); "only these" also applies to the second call of a double message and to resuming a paused Auto QSO. The idle clock is monotonic (a wall-clock
  step no longer delays or advances the pause); the idle minutes are saved once the value rests instead of on every spin step.
- Fixed: a station that did not answer and then called me stayed in its 15 min no-reply pause and, as a waiting caller, also blocked the next CQ series
  (Auto stood still until the idle pause). A call to me now ends the pause, and only callers that may be served now hold back a CQ.
- Audit fixes: a call ends the no-reply pause at most twice per station within 15 minutes; a station you ended with Clear DX is not worked automatically
  for 15 minutes whatever it sends (a double-click or adding it to the queue lifts this). The idle pause now counts completed QSOs only (attempts no longer
  restart it; a running QSO is finished first), and while Auto is paused no caller is answered automatically. The waiting list accepts callsigns only.
- A-priori (AP) decodes (the decoder assumes my call or CQ and can produce phantom stations such as "DO3BOX G63OPA/R R RQ40"): they are marked with "?" in
  the decode table, are never reported to PSK Reporter, never put a caller or an Auto CQ target into the queue, never resume a QSO, and (Decode menu, on by
  default) AP decodes with an implausible callsign or a rover/portable call with a contest exchange are not shown at all.
- Fix macOS build: no iterator arithmetic on QHash (the portability check now catches it).
- Safety fixes from the pre-build audit: a band change in the FT panel now pauses the Auto stage and drops the waiting callers of the old band; the queue and
  the resume of paused QSOs serve nobody while the stage is paused; an orphaned double message can no longer start a QSO later (it must belong to the QSO that
  just completed, be recent and match mode and band; otherwise the second station goes back to the queue); portable calls get no double message; operator
  picks in the queue keep the block and CQ-target checks.
- One FT queue (button "Queue (n)", menu Automodes -> FT queue) replaces the separate "Callers" and "CQ list" lists: stations that called me, CQs of Auto
  mode and CQs you add are entries of one list (at most 50). The automation takes the next one by policy: your "Next" mark, then callers (first come
  first served), then the most valuable CQ; stations that gave no reply stay in the list, grey, at the end for 15 minutes. The table can be sorted by any
  column (view only), double-click switches to a station at once, "Add selected CQs" adds from the decode table. Manual entries are worked like all other
  entries (no separate Start). All transmit gates are unchanged; queue data class `FtWorkQueue` with unit test.
- New menu "Automodes" and dialog with tabs Overview, FT8/FT4, Targets, JS8 and WSPR/Safety: Auto mode and stage choice, the CQ series length, wait slots,
  no-response limit, caller queue, unsolicited callers and auto log (moved from the FT panel and the Filter menu), the blacklist and the target rules
  (directed CQs, CQ DX, CQ destination; moved from Settings -> Display) and the JS8 automatic group (moved from the JS8 page). The Overview lists the last
  transmissions with the reason; the FT panel keeps only Auto stage and status.
- A QSO that was given up without a reply (no-response limit) is kept for 15 minutes; a late message of that station (report, R-report, RR73/73)
  resumes it. A QSO started under Auto mode resumes only while Auto mode may transmit (not in stage 0); a manually started one may also resume with Auto
  off. STOP, blocked stations and bands without TX permission never resume.
- Pressed buttons give visible feedback: every push/tool button flashes briefly (theme highlight colour), STOP buttons flash red. The FT STOP button stays
  red while STOP is active and Auto mode runs a stage; a second click (after 0.8 s) lifts the STOP lock without sending anything (with Auto mode on the
  paused stage still has to be selected again), as do TX, a double-click on a line, selecting the stage again and switching Auto mode on.
- Every FT transmission now logs why it happens ("TX reason: ...": Auto stage and answered CQ, caller queue, CQ series, repeat, QSO sequence, manual) in the
  runtime log and as `tx.origin` in the session diagnostics.
- RX noise blanker (Decode → Noise Blanker: Off / NB2 Auto / NB2, three thresholds) and MSK144 carrier notch (ZAP), ported from
  the MadModem upstream (IC8TEM). Applied before the FT8/FT4, Q65 and text-mode decoders; off by default, no delay when off;
  the 48 ms delay is subtracted from the decode times.
- FT8/FT4 decoder (port from the MadModem upstream): weak CQs are recovered from the soft decisions of earlier slots of the
  same parity (slot memory, repeated CQs), and the Costasarray search uses reusable real-FFT plans (about 12-17 % faster on
  the simulated band recordings, identical decodes there).
- MSK144 decode list: new "ms" column with the ping duration in 20 ms steps.
- MSK144 and Q65 use the Split Operation (Rig / Fake It) of FT4/FT8 too: TX audio kept at 1500-2000 Hz, dial moved by CAT
  in 500 Hz steps and restored after TX; with Split Operation None nothing changes.

## m³ 0.26.11

- Safety (CAT): TX is refused when CAT no longer reports a current dial frequency (failed readback, lost connection, a frequency
  change not read back yet); the frequency checked before keying stays valid while PTT or the FT split is active and is read back
  right after PTT off. Serial RTS/DTR PTT: a failed release blocks TX until it succeeds (Stop retries); the end of the desktop
  session logs whether the release was confirmed. The ADIF logbook is checked in one streaming pass when a QSO is appended, and
  the FT decode table compares the slot first when merging decodes.
- Logbook: free disk space is checked (and reserved on Linux) before a QSO is appended. If a write still ends short, m³ cuts nothing
  (WSJT-X may append to the same file meanwhile), stops writing to that logbook and keeps the QSO; a file that ends with an incomplete
  record is not written to either. After the repair, Refresh in the logbook window reloads the file and saves the kept QSOs, unless they
  are already in it.
- Logbook: the block after a failed write stays while the incomplete record is in the file, also when another program
  appended a complete record after it (which made the end of the file look complete); the position is kept beside the
  logbook (<logbook>.m3-incomplete) for a restart. A logbook with two records grown together (a field such as CALL
  twice in one record, or a tag or value cut off by the next record) is not written to either; the message names the
  position. The file is read by its field lengths, so a comment that contains a tag as text does not block, and the end
  counts as complete only after a real <EOR> (not one inside a value) with no value running past the end of the file;
  a lone "<" at the end, a field length no file can hold and a logbook without header (an <EOH> inside a value does not
  start the records) are handled too. Import and delete report the block in the UI language.
  The repair messages are translated.
- Serial PTT: while an unconfirmed release blocks TX, the log says so once; moving PTT to another port or method (and Stop) ends the
  block with a warning. A QSO is not appended behind a record another program has not finished. After Refresh a kept QSO also
  counts as saved when a record without m³ id (completed by hand) has the same call, band and mode within 2 min. The PTT test in
  Settings checks the dial of the new configuration before keying and is refused during TX or while a PTT release is unconfirmed.
- Safety: switching Auto mode off ends at once what the automation started (QSO, restarted CQ series, armed or running transmission);
  a QSO or CQ started by hand (TX button, double-click, CQ retry box) goes on. Before, the running automatic QSO kept transmitting
  until it ended or got no reply.
- FT: a band change clears the DX call and grid and resets Tx1-Tx6 (as Clear DX, without blocking the station); a message with the
  placeholder DXCALL is never transmitted; after Clear DX or a band change the CQ is the selected message. Before, a TX press after a
  given-up QSO and a band change sent the old report to the station of the old band.
- FT decode table: after a logged QSO with "Hide worked stations" on, all rows vanished for a moment while the logbook was asked again,
  so the table jumped to the top and back. A row now keeps its last logbook answer until the new one is there.
- Logging: automatic FT8/FT4 log entries carry the frequency (ADIF FREQ: dial plus TX audio frequency, as in WSJT-X). It was missing in the
  logbook, the UDP message to logging programs (e.g. UcxLog) and Wavelog; the "FT auto-log saved" line shows it.
  A late final (up to 15 min after the QSO was given up) is logged with the frequency and band of the QSO's own transmission, not the
  current ones after a QSY.
- Safety: ending the program blocks keying from the first step on (also while the last logbook entry is being
  written), and a CW KEY serial port that hangs no longer delays the PTT release for more than a second.
- The logbook status cache of the FT decode list is limited (5000 entries); it grew for days during reception
  without a logged QSO.
- Safety: closing the program releases PTT first (serial lines, then CAT with a bounded wait for the confirmation). Before, an audio buffer could be freed
  while the closing window still used it (possible crash before PTT was off); the audio and CAT objects are now detached before their threads stop.
- Safety: the TX band permission checks the signal, not only the dial: dial plus the audio range of the mode (sideband from CAT) must stay inside the
  band, otherwise PTT is refused with a message.
- Auto mode caller queue: a station that calls while a QSO or CQ of mine runs is answered from the queue although "Answer calls without own CQ" is off
  (the switch concerns calls out of the blue). A caller leaves the queue only when an answer goes out; before, a refused caller was dropped silently.
- Safety: PTT is released also when the system ends the program (termination signal at shutdown, log-off or UPS shutdown; end of the desktop session;
  exit without a close). Before, only closing the window ran the shutdown, so a running transmission could stay keyed.
- Safety: after the program was told to end, nothing keys the transmitter again; when the desktop session ends, Auto mode is switched off (no further
  WSPR beacon or JS8 automatic transmission) and the transmit state is stopped cleanly (as after STOP). After a cancelled log-off switch Auto on again.
- Safety: closing stops the TX audio before PTT is released; the band edge check also covers serial CW keying.
- SSTV editor: images in a project file are limited before they are decoded (8192 pixels per side, 80 million pixels in total).
- Runtime log: when a newer transmission plan replaces the one being prepared, the cancelled CAT split preparation is no longer reported as "FT TX
  aborted: CAT split preparation failed"; the log says it was replaced (no error).
- QSO activity table: a double-click on a received line that is addressed to my call now answers that station at once (and switches away from the
  station being called), like a double-click in the decode table. Before, only the station was selected ("press TX") and the running QSO went on.
- Runtime log: when a newer transmission plan replaces the one being prepared (e.g. the partner's reply arrives just before the slot), the cancelled
  PTT request is no longer reported as "CAT PTT ON failed"; the log says it was replaced (no PTT error).
- Auto mode: after a QSO the caller queue could activate a station whose last message gave the sequencer nothing to send (e.g. a late
  R-report). That empty QSO stayed active and blocked the CQ series and Auto mode until restart; it is now dropped and the CQ series resumes.
- Fake It: the temporary TX frequency and the RX frequency after TX are set again (up to 3 attempts, 200 ms apart) when the radio
  answers "Command rejected by the rig" (seen on IC-7300/IC-7610); no more CAT ERROR in the runtime log for that case.
- The Tune carrier length setting moved to Settings → Audio / PTT / CAT (own group "Tune"); `--startupmenu` writes the chosen
  configuration into the runtime log.
- New start parameter `--startupmenu`: a dialog lists the existing configurations (default + configs/*.m3cfg, running ones marked)
  and the chosen one is used; the last choice is preselected; `--config` takes precedence.
- Without CAT a mode change (e.g. FT4 -> FT8 on 40 m) and an FT/JS8 band change now set the displayed dial frequency to the
  default frequency of the new mode, as WSJT-X does (only when a dial frequency was entered before).
- Tune carrier length is a setting (Settings -> Bands, 5-120 s, default 60 s); FT8/FT4 Tune rounds up to whole slots.
- The technical text in the comment field of automatic FT log entries (RX/TX audio frequency, last message) is now off
  by default and switchable in the logbook settings (some logging programs, e.g. UCX-Log, choke on it).
- Update channel: Help → "Include beta versions in update checks". Default stable (real releases only); beta also offers
  the numbered pre-releases. Release candidates of 0.26.11 and betas of 0.26.12 are built from separate branches.
- Auto mode notice lists everything Auto mode does (FT8/FT4, JS8, WSPR beacon) and the locks that always apply.
- Default theme is now Classic Dark (new installations and the "Defaults" button); an existing theme choice stays.
- macOS/Windows: crash at start fixed ("Thread stack size exceeded" in the WSPR decoder thread). Decoder threads
  (WSPR, FT worker pool, FT coordinator, late decode pool) now get a 16 MB stack; std::thread only had 512 KB (macOS)
  or 1 MB (Windows), while the WSPR engine and the reference FT decoders use frames of up to 1.4 MB.
- Version scheme: 0.YY.MM (year, month); builds within a month are told apart by the build number
  (GitHub) or the dev number (local). 0.26.11 follows 0.6.7.
- Menu Tools now holds Runtime log and Update country file (moved from Help); About lists both source repositories
  (GitHub and git.darc.de) as links.
- TX protection (Settings → Bands, on by default): a transmission (not Tune) is stopped when the rig reports an SWR above
  the limit (default 2.5) twice in a row; automatic operation stays stopped and a warning appears.
- Ctrl + mouse wheel over the frequency display or the band buttons steps through the preferred bands (QSY 400 ms
  after the last notch, so a fast spin sends one command).
- Frequency display: no more mouse-wheel tuning (accidental QSY while scrolling). Click a digit (orange frame), then
  change it with Up/Down or the small arrows; Left/Right selects the next digit, Esc ends. Selection fields in the main
  window (band, mode ...) ignore the mouse wheel; the wheel scrolls the page instead.
- FT Auto mode: new setting "CQ again after no reply, wait slots" (0-10, default 1) on the FT page: the CQ series
  continues only after that many slots following an unanswered QSO; all conditions are checked again then.
- FT: a new QSO is never started automatically from an a-priori (AP) decode or a caller with an implausible callsign
  (no callsign structure or no DXCC entity); such phantom callers (e.g. "<DL75WAU> W59IZF R GN30") are only shown.
- FT Auto mode: after an unanswered QSO attempt (no reply after the set number of transmissions) a CQ series that was
  running before continues, as after a completed QSO (before, m³ stayed silent).
- Menu bar restructured: File | Mode | Station | Operation | Filter | Decode | View | Tools | Help. The pages of the
  Settings window are menu items (F2 still opens the whole window). New always visible "Auto" switch in the
  menu bar corner (confirmation notice as before), also as menu item "Auto mode". "Block" renamed "Exclude"
  (countries/continents).
- New menu bar item "Filter": one block list (countries, continents) for all automatic modes (FT8/FT4 Auto QSO and
  callers, JS8 auto reply), switch "Hide blocked countries and continents in the views" (FT list, RTTY skimmer),
  "Always show messages to me" (exception for all view filters), "Answer calls without own CQ" (default off).
- FT: a partner who repeats his R report because he missed your RR73 gets RR73 again (twice at most, automatic TX
  permitted); before, these repeats were ignored.
- Decode filter: messages to a special/nonstandard own call (shown as "<DL75WAU> ...") were hidden by the
  "CQ/73 only" filter and not coloured as "to me"; they now always stay.
- Start in a mode with a band selector (MFSK, PSK, Q65, MSK144 ...) no longer QSYs to its first band (160m) while the rig
  frequency is still unknown; the rig stays where it is.
- RTTY skimmer: a signal appears in the list only after it has decoded 4 characters; steady carriers and noise peaks
  170 Hz apart no longer fill the list with rows that have a frequency but no text.
- Safety (second audit): after a single manual CQ the sequencer no longer counts as "engaged" for hours; an unsolicited
  call is only answered within three slots after your own transmission (or with a CQ series/QSO), else it needs Auto mode.
- PSK Reporter: after a QSY of 1 kHz or more no spots are reported for one mode period + 3 s (FT8 18 s,
  FT4 10.5 s, text modes 5 s): the decodes of the last old-band slot arrived with the new band's frequency.
  A band change sends the queued spots at once.
- FT CQ retry in Auto mode: when a reply to a running CQ series becomes a QSO, the series restarts with a fresh
  count after the QSO (not after STOP, not without Auto mode). The decode table scrolls once per pass instead of
  once per late row (it seemed to jump up and down), and the own TX line follows the Auto-scroll setting.
- A stale instance lock of the old config name (NAME.mad.instance) is removed at start.
- Safety (audit of the TX gates): FT no longer answers an unsolicited call (no CQ or QSO of yours) unless
  automatic TX is allowed (Auto mode, no running QSY plan, TX band); the caller queue starts a QSO only
  under the same condition. A changed QSY plan revokes the WSPR-beacon permission of the old one. One
  confirmation for TX outside the amateur bands covers only its 100 kHz area; a QSY there stops TX.
  The plan-import dialog shows file text as plain text.
- MadModem's settings are no longer imported at the first start (only its ADIF logbook still is), so format
  changes of MadModem never reach m³.
- Configuration files are now `settings.m3cfg` and `configs/NAME.m3cfg` (was `.mad`, MadModem's name). Old files
  are converted at start by renaming; an existing `.m3cfg` is never replaced. `--config` also takes an old
  `.mad` path (continues as `.m3cfg`). Older program versions do not find the renamed file.
- WSPR: a callsign WSPR cannot send (special-event/club calls such as DL75WAU) is reported on the WSPR page
  and in the log with the reason - before and independent of the Auto-mode hint.
- JS8 relay/reply parsing accepts special-event calls with two digits (DL75WAU).
- Settings → User/QTH: optional Operator callsign for club and special-event stations; logged as
  OPERATOR (ADIF) with the station call as STATION_CALLSIGN; empty = the station call as before.
  Macro variable {OPCALL}.
- Settings → Frequencies: a note shows that changes only take effect with OK, and cancelling asks
  before dropping a changed list.
- Settings → Frequencies: a row whose frequency you change moves to its place; the list stays sorted by frequency.
- JS8: directed queries that JS8 answers automatically (SNR? GRID? INFO? STATUS? HEARING? QUERY ...
  AGN? MSG) are refused when the target is an @group or @ALLCALL ("select a station first"); a new
  CMD menu next to SNR? sends the common queries to the station in To.
- JS8: text never goes out without a target. "To" defaults to @ALLCALL (x resets to it, an empty
  field means it); any callsign or @group (e.g. @EMCOMM) can be typed, anything else is refused with a
  message. @groups you use are remembered (menu next to To; "Forget group" removes one). Only a
  station in To - not @ALLCALL or another group - counts as a QSO that pauses heartbeat/CQ repeats.
- JS8 TX progress: the status line shows "slot 2 of 3 · 0:22 / 0:45" and the message with the part
  already sent (green, struck through), the frame on air (highlighted) and the rest; at the end it
  says whether the message went out completely or was stopped in which slot.
- JS8: {RST} in macros is the SNR report of the station in To ("SNR +05"; from the RST-sent field
  of the QSO form when it holds one) - "SNR 599" went out as "SNR +05" plus a stray "99". Without a
  known report the macro sends nothing and says why. Any station set in To (heard list, inbox
  reply, typed) now fills the QSO form, so the QRZ tab follows.
- JS8: frames naming a station that cannot be an amateur callsign are dropped (and logged) -
  false decodes from noise such as "7ZWEZV/2RH: @HB HEARTBEAT QF89" at -28 dB.
  Lone text frames with no message start on their offset are dropped when they lie far out of time
  (|DT| >= 1.8 s) or at the passband edge (< 400 or > 2900 Hz), e.g. "A76EYEZ S IS I" at DT 2.1 s,
  270 Hz; continuations of a heard message are kept.
- JS8: heartbeat and CQ repeat intervals 5–60 min in 5-min steps; labels "Heartbeat interval" / "CQ interval" in all languages (de: Heartbeat-Takt, CQ-Takt).
- Runtime log: a line whose number happened to be "1" could pick up its own translation template
  and show "%1" ("CQ-Retry gestartet: %1"); the CQ retry line names FT4/FT8 correctly. Switching on
  Auto QSO while the QSY plan runs (or on a receive-only band) says that it stays paused.
- The Rotator tab on the right is shown only with rotator control on (Settings → Rotator).
- QSY plan: after a restart inside a WSPR entry marked "Send WSPR beacon", the beacon may run
  again (the permission was only set when the plan switched into the entry). A refused beacon
  switch now says why (plan entry not marked, rig on another band, band receive only, no frequency).
- Audio timeline after lost capture samples: a short audio stall (seen when Settings opened)
  shifted all FT8 timing by ~1.7 s and the clock servo needed ~15 minutes to catch up (no FT8
  decodes meanwhile). Lost frames are now detected within a few seconds and the timeline starts a
  new epoch; ordinary GUI stalls without loss do not trigger it.
- FT4/FT8 receive follows mode changes with RX running (QSY plan, operator), like JS8/Q65/WSPR:
  after the WSPR beacon had restarted RX, later plan switches to FT8/FT4 left the FT decoder deaf
  (no FT decodes on 10m/2m/70cm in the 2026-11-16 plan run); before that, FT kept decoding in the
  background in every other mode.
- Tune only beside the frequency display (all modes); the extra Tune button in the FT controls
  and the hidden one of MSK144 are gone.
- Bands (Settings → Bands): per band "TX allowed" or receive only, and preferred bands.
  - Receive-only band: a manual transmission asks first (the answer holds until the band
    changes); automatic transmissions (JS8 heartbeat/CQ/replies, FT Auto QSO, WSPR beacon)
    never start there. Until the page is saved once, every amateur band counts as TX allowed.
  - No TX without a known frequency: with CAT the rig must report its dial frequency; without
    CAT the dial frequency is entered above the tabs (Enter confirms; not kept across a restart).
    Bands, QSO form and log follow it.
  - A band change during a transmission or a running sequence (FT CQ/QSO, JS8 queue, WSPR,
    MSK144/Q65 periods, Tune) stops it; nothing continues on the new band, allowed or not.
  - Quick band buttons for the preferred bands below the frequency display: QSY to the current
    mode's frequency; receive-only bands in italics with "RX", bands without a frequency for the
    mode struck through and disabled, the current band framed. Band lists show preferred bands first.
- QSY plan: a WSPR entry can be marked "Send WSPR beacon" - the only automatic TX a running plan
  starts, on that entry's band once CAT confirms it, with Auto mode and TX allowed on the band.
  Imported plans with such entries ask before keeping them.
- Safety: while the QSY plan is on, no automatic transmission starts (JS8 heartbeat, CQ and
  replies, FT Auto QSO, WSPR beacon); manual TX stays possible. A plan switch to JS8 had sent an
  overdue heartbeat at once (test run 2026-11-16 08:40 UTC). Entering JS8 now restarts the
  heartbeat/CQ intervals instead of catching up.
- Own TX signal in the waterfall, clean and per mode (checkbox "TX" next to the waterfall speed;
  on by default, off in FT8/FT4). Shown like a strong received signal: only the top 18 dB, peak
  at ~70 % of the scale, referenced to the held peak of the transmission so keying pauses stay
  black (the wide orange stripes in Feld Hell/CW were whole key-up rows lit by residue). TX rows
  no longer touch the RX leveler, so RX continues without relearning after TX. Measured: Hell
  ~30 Hz, carrier ~26 Hz, RTTY ~73 Hz lit width, peak 180/254, RX level before/after equal.
- QSO forms of the text modes: the band field follows the rig's band (CAT) instead of showing a
  fixed "20m" hint; a band typed by the operator is kept, and a QSO logged with an empty field
  takes the CAT band (it was logged without band before).
- Tune button in every mode, between the rig frequency and PWR/SWR/ALC: FT8/FT4 use their
  tune; the other modes send a steady carrier on their TX audio frequency (RTTY between mark
  and space, CW TX tone, PSK/MFSK/Hell tone, MSK144/Q65/JS8/WSPR TX frequency, 1500 Hz for
  WEFAX/SSTV) through the normal TX path at the Tune level. Click again to stop; 60 s limit.
- CW: text plausibility gate for RX A/B. Decoded noise, fading carriers and birdies come out as
  runs of E/T/I/A/N/M; real traffic has far fewer (15-37 % against 60-89 %). Text is held back
  until the last 16 letters read like traffic, then released; it closes again on noise.
  Measured: a recorded 80 m band with two carriers 198 -> 11 false characters, synthetic
  -10/-13 dB from 150-330 % to 80-100 % character error (no invented text), clean signals
  unchanged, real recorded QSOs keep calls and exchange. Regression test m3_cw_text_gate_regression.
  Switch "Suppress noise text" in the CW settings (on by default) shows the raw output when off;
  a single short first word on a new tone appears once more text follows.
- QSY plan: a plan switch no longer clears the setting "Tune the rig to the mode's frequency
  when the mode changes": it was switched off for the moment of the switch and the mode change
  saved it so (RTTY -> FT8 then kept the frequency). A runtime flag is used instead.
- JS8 and Q65 decoded nothing after a mode switch with RX running (QSY plan or operator): their
  audio input was only switched on at RX start. It now follows every mode change (also WSPR).
- JS8 in the runtime log: one line per decoded slot ("JS8 Normal 17:36:00 UTC: 2 frame(s)")
  and one per decode, as for FT8.
- TX audio: a short sink underrun (all cores busy with a decode, 85 ms buffer) no longer aborts
  the transmission; it is logged and playback continues. Only a sink or source that stops
  advancing (watchdog, 1.5 s) or a real backend error ends it. In the test run this had cut a
  final 73 after 1.1 s at 97 % CPU.
- SSTV on the lower sideband: below 10 MHz (or where the frequency list marks the entry "LSB",
  e.g. 3.735 and 7.165 MHz) m³ switches an SSB/DATA rig mode to PKTLSB and back to PKTUSB
  elsewhere and in the other modes; the Data/USB TX route then keys PKTLSB. CW, FM and AM
  rig modes are left alone. The test run had received 80 m SSTV in USB. Rig independent: the
  mode is chosen from what the rig's Hamlib backend declares (PKTLSB, LSB-D1..D3, else plain
  LSB); a rig without any LSB mode is reported once and left as it is.
- WEFAX crash fixed (bad_alloc after 3000 free-running lines): completing an image inside the
  line loop (line limit, APT stop, end of signal) cleared the sample buffers, then one sample
  was removed from the empty buffer, corrupting the heap. Regression test
  m3_wefax_completion_regression (with Qt container asserts).
- WEFAX: the receive snapshot is copied once per new line instead of on every audio block
  (up to ~450 MB/s of copying near the end of a 3000-line image).
- RTTY signal browser (like fldigi's) under the RTTY receive text, in a resizable split:
  one row per signal the skimmer decodes in parallel (Hz, CQ call, country, text with the
  newest characters visible), sorted by frequency; CQ calls marked new DXCC / new on band /
  worked from the logbook; the country filter applies; vanished signals grey out and go after
  60 s. Double-click tunes the main decoder to that signal. Skimmer range up to 4900 Hz.
- CW: Ctrl+click on the waterfall sets the TX tone (as left+right together did; the help
  texts name both).
- WSPR beacon: unticking "Transmit as beacon" works like WSJT-X "Enable Tx": a transmission
  already on air ends normally and nothing new starts; the TX button still stops at once.
- Waterfall click and tone settings: RTTY, CW (RX A/B, skimmer) and Feld Hell reach up to 4900 Hz (the waterfall
  goes up to 5000 Hz); clicks above 3500 Hz were ignored. PSK31 stays below 3500 Hz (8 kHz
  internal rate); the CW TX tone stays below 3000 Hz. Selecting RTTY tones above 3000 Hz logs that
  the rig's TX filter would cut them.
- Country data: operating suffixes (/R rover, /P, /M, /QRP, /digit) are never taken as a
  prefix. "/R" was read as Russia: a US rover (W1ABC/R) counted as Russia and the AP noise
  decode "DO3BOX 0W2QAL/R FC14" passed the call check; such decodes are now dropped.
- FT country filter: entries may be any prefix of a DXCC entity (R9, U9, RA9 -> UA9), not
  only the primary one; the filter menu shows what each entry hides and marks entries that
  match no entity, and the runtime log reports them at start.
- FT slot separator spans the whole row; the slot clock in JS8/WSPR no longer flickers
  between RX and TX (the FT scheduler drew the same clock).
- Slot clock (side panel, "<Mode>-Slots") now in every slot mode: JS8 (6/10/15/30 s by submode), Q65
  (selected period, TX first/second), MSK144 (15/30 s, TX first/second) and WSPR (120 s), with
  the UTC clock. JS8 and WSPR have no first/second choice: one bar, red while transmitting.
- MSK144: the waterfall no longer shows the local TX monitor (as already for FT and CW).
  The noise-free local signal lit up even its -40 dB sidelobes, so the MSK looked far wider
  than on air; the generated signal itself is unchanged and measures as MSK (99 % bandwidth
  293-2754 Hz at 1500 Hz centre, as in WSJT-X).
- FT decode list: the separator before an own TX row shows the current band (CAT, else
  the selected FT band) instead of repeating the time that every row already has.
- WEFAX: new "Line start" (Operating tab) for a missed phasing. It rotates every row
  horizontally, also of a completed image, without copying it for display; PNG save and
  auto-save store the corrected image. Shift+click in the image makes that column the left
  edge (e.g. the edge of the phasing bar); 0 restores the received phase.
- WEFAX/SSTV image: the zoom hint no longer claims dragging in "fit" mode; the hand cursor
  appears exactly when the zoomed image can be dragged.
- Feld Hell: the paper wraps at the window width (columns = visible width / zoom) instead
  of 1120 columns, so no horizontal scrolling; on a resize the tape is re-wrapped without
  losing pixels. TX text is printed column by column as the audio is actually played
  (not all at once at TX start); after an abort only what was sent stays on the paper.
- Side tabs: hiding a mode-specific tab (Parameter, Contest) no longer leaves a gap, e.g.
  between "Betrieb" and "QRZ" after switching from FT8 to SSTV.
- QSY plan (band scheduler): works in every mode (WSPR added) and switches between
  modes: each entry sets mode, band and rig frequency at its UTC time, without the extra
  QSY of the mode change. One switch "Run QSY plan" replaces the per-mode switch (an
  enabled mode migrates to on). Entries can run daily or only on one UTC date (one-time
  plans such as a test run); import/export of plans as JSON and "Remove all". The plan
  never starts TX and still waits for TX (also its preparation) and an FT QSO to end.
  The mode tab shows the next entry.
- Wavelog/Cloudlog: a QSO whose upload fails is kept in a second ADIF file
  (~/.local/share/MultiModeModem/wavelog_pending.adi, owner-only) from its first failed
  attempt on, also when Settings lack URL/API key. It is sent again 1 min after start and
  every 30 min, and removed as soon as an upload succeeds or Wavelog reports it as a
  duplicate (already online). The file can be imported by hand at any time.
- Country file: Help -> "Update country file (cty.csv)" downloads the current big CTY
  from country-files.com over verified HTTPS; it replaces the data in use only when it
  parses completely (at least 300 entities, a VER date) and is not older. The copy is
  kept in the user data folder; at start the newer of it and the bundled file is used.
  Settings -> Logbook shows the version in use and offers a weekly check (off by
  default). Bundled cty.csv updated to VER20261114.
- WSPR-2: new mode. Receiver is a C++ port of the WSJT-X wsprd decoder
  (third_party/wsjtx_gpl/wspr, GPL-3.0), measured against wsprd on the same recordings;
  spot table, PSK Reporter upload of received spots, WSPR frequency list including
  2200 m and 630 m, waterfall 1200-1800 Hz at 0.73 Hz resolution.
- WSPR beacon: transmits in even minutes with an adjustable TX share; gated by the Auto
  mode switch; tones start at :01 after the even minute; every period decision
  (receive/transmit and why) is in the runtime log. The TX button stops the beacon.
- Waterfall: FFT with FFTW (CPU for FT8 124 -> 19 ms per second); upper edge as a setting
  (3000-5000 Hz); zoom with real resolution; time per row per mode, speed control at the
  bottom of the side panel; during TX the top 22 dB of the TX signal is shown.
- CAT: the receive passband follows the waterfall's upper edge for USB/LSB/PKTUSB/PKTLSB
  (on connect, on a width change and when the rig enters such a mode).
- Yaesu FTX-1: receive width set and read directly with the SH command (CAT Table 5),
  because Hamlib 4.7 releases send a malformed command; DATA SHIFT is set to half the
  width so the DATA passband runs from 0 Hz to the waterfall edge (4000 Hz: shift
  2000 Hz).
- CAT: with TX audio route Data/Pkt the mode is written before PTT only when it differs;
  this saves about 0.2 s before and after every transmission (the first answer to a CQ
  started ~0.85 s into the slot) and keeps the receive filter unchanged.
- CAT: the frequency readback always comes from the radio (Hamlib frequency cache off),
  so a lost CAT link no longer looks like a successful QSY.
- Settings: the mouse wheel changes combo boxes and number fields only when they have
  focus; otherwise it scrolls the page (a wheel turn had changed the CAT port).
- Auto QSO honours the decode filter's hidden countries and continents (watched stations
  exempt); before, the filter only hid rows and Auto QSO still answered a hidden country.
- FT: a double-click on an own TX line ("DX MYCALL ...") selects the addressee; a
  selection that would make the own call the correspondent is ignored (one
  "DO3BOX DO3BOX JO30" had been transmitted).
- FT controls: the band selector is released when an armed TX is stopped.
- WEFAX is a service mode: its frequencies are not sorted into amateur bands.
- Radio Telescope mode needs a rotator; a notice offers a bench test without rotator.
- RTTY: soft-integrated bit decisions and fade-tolerant slicer gates.
- Runtime log moved to the Help menu.
- Bundled Hamlib updated to upstream master 1b3fb4a6 (FTX-1 fixes); built without
  libsamplerate. CMake finds fftw3.h next to the FFTW library (Homebrew on Apple
  Silicon); RIG_MODEL_FTX1 is defined for older distribution Hamlib headers.

- QSO map: every repaint and every mouse move (tooltip) searched the whole logbook once
  per marker for the best known locator; with 13,500 QSOs and 1,000 markers the GUI froze
  for about 30 s per map setting change, and clicks made meanwhile toggled options back
  ("Current mode only" seemed impossible to switch off). A callsign->locator index and
  caches for the filtered markers make a filter change take about 0.6 s, a repaint 0.2 s
  and a hover lookup 0.3 ms.
- JS8: the RX button in "JS8 RX/TX settings" is gone (the RX button in the fixed header
  does the same); STOP spans the row and explains that it also cancels queued and
  automatic JS8 transmissions.
- WEFAX zoom buttons show "-" and "+" again: captions made only of symbols are never
  translated (their key was "empty", shown as "..."). German "WEFAX-RX jetzt erzwingen".
- Right-hand panel reorganised for a 1000 px window without scrolling (all 13 modes,
  measured): fixed header with the Frequency area and RX · TX · TX level; tabs
  Operating (controls used during a QSO) and Parameters (mode settings set once), QRZ,
  Rotor; fixed footer with the FT slot clock, band scheduler and runtime log. Operating
  and parameter controls were split for FT8/FT4, JS8, Q65, MSK144, RTTY, CW, WEFAX and
  the radio telescope; PSK, MFSK, Hell and SSTV fit on one tab. Q65/MSK144 message
  tables are as high as their rows; the sequencer line moved into the mode group.
- Translations: old word-by-word artefacts such as "+ Add bis log" or "wartet for CQ"
  are recognised in all languages (English function words in a translated text) and
  replaced by reviewed text or the English source. German keeps amateur-radio terms:
  "Slot" instead of "Periode/Zeitschlitz", "Tune" instead of "Abst."; French and
  Norwegian use "Tune" as WSJT-X and JTDX do.
- FT TX slot button names the slot and its start: "TX slot 1 · :00/:30" / "TX slot 2 ·
  :15/:45" (FT8), "even"/"odd" (FT4); the tooltip explains the switch. German "Tune"
  instead of "Abst." on the Tune button and the TX level prefix.
- Hidden side tabs (Status, Contest) could be reached with Ctrl+Tab and then showed
  their page without a tab; keyboard navigation now skips them.
- One Frequency area above the side tabs for every mode: CAT readout (frequency, PWR,
  SWR, ALC), band, stored frequencies, free entry and the band status. The separate
  Frequency tab and the frequency/band rows in the FT and JS8 Mode tabs are gone.
- Fix: since the live-language fix, captions set from translation keys (JS8 group,
  frequency fields and others) appeared in English on a non-English start. An English
  source now finds its translation through its key; a fresh German start shows 10
  English-looking texts instead of 102 (mostly user macro text and status values).
- FT8/FT4 "Clear DX" button between TX and STOP: ends the current QSO (a running
  transmission for it stops), clears DX call and grid, resets Tx1-Tx6 and answers the
  next station in the caller queue. Auto QSO and CQ repeat stay on; the cleared station
  is not answered automatically for 15 minutes. STOP is unchanged.
- FT8/FT4: the two radio buttons TX I / TX II are one toggle button "TX I" / "TX II" as
  wide as RX and TX; a click switches the period. It follows automatic period changes when answering a
  station and is disabled while transmitting, as the radio buttons were.
- Auto mode (FT8/FT4 Auto QSO and JS8 automatic operation: AUTO replies, relays,
  heartbeat/CQ timers) is a setting again (Settings -> FT8 / FT4, off by default). Switching it on shows a notice: automatic operation may not be permitted in
  every country, can disqualify a contest entry, the station must not run unattended for
  long, and the operator is responsible for any damage. It is enabled only after "I have
  read and understood your notice and want to continue" is ticked and confirmed.
  Switching it off ends a running Auto QSO.
- Live language change: captions set from translation keys (for example the Decode menu)
  stayed in the old language until a restart. The generic translator now leads a shown
  text back to its English source; help tooltips, tooltips of fixed protocol buttons
  (SNR?, HB ...), the frequency-list status, JS8 macro tooltips, CW status, FT sequencer
  hints and the continent filter are updated too. --i18n-report with M3_I18N_SWITCH=en
  lists texts that are still German after a live change.
- FT deep decodes (OSD repair and the R30 reference recovery) are shown only as standard
  messages whose callsigns belong to a known DXCC entity; plain decodes are not filtered.
  Overnight 40 m log: 24 of 25 noise decodes and two false calls to the own station
  removed, no real decode lost on 23 recorded 20 m periods.
- FT messages with an unresolved hash as sender ("RA6ABC <...> -08") and DXpedition double
  messages ("<...> RR73; KN5XZO <NA2J> -02") are read as directed messages.
- The "FT live decode exceeded 1 second" log line appeared every period; the log now warns
  only when a live decode takes a fifth of the period (FT8 3 s, FT4 1.5 s), at most every
  10 minutes.
- FT callsign recognition accepts special event calls with several digits (DL75WAU, SX602N,
  TM100A), with or without hash brackets; "<SX602N> IW9HPG JM78" now fills the locator column.
  The pattern came from MadModem. Decodes with an unresolved hash such as
  "<...> DL7UKT JO62" fill the callsign and locator columns too and are never treated as
  addressed to the own station.
- FT8/FT4 late decodes: after the reply deadline the deep reference recovery (R30) goes
  on for up to 9 s (FT4 4.5 s) and shows what it finds as display-only rows; they never
  answer, call or arm TX. On 23 recorded 20 m periods: 348 instead of 317 decodes under
  live deadlines (WSJT-X 351, JTDX 344). Settings → FT8 / FT4, on by default.
- Faster start (Qt 5): the audio device probe (about 1.5 s with ALSA and PulseAudio)
  and the JS8 word tables load on background threads while the window is built; the
  window appears after about 1.8 s instead of 3.5 s (same machine and load). The
  compatibility device lists fill in a moment later.
- M3_STARTUP_TRACE=1 prints the startup stages with their times to stderr.
- tools/ft8_sim_band.py builds a busy simulated FT8 band from WSJT-X ft8sim signals for
  decoder speed and sensitivity measurements with the FT replay probe.
- Security: JS8 text decompression read past a table for crafted data frames (a run of
  eight or more 4-bit groups); such frames are now refused. Found with UBSan.
- Security: received JS8 text in the band-activity and inbox tooltips is shown as plain
  text; a station could insert HTML (formatting, local images) before.
- MSK40 short messages: the last tone read one byte past its bit array (Fortran wrap
  ported off by one); it now wraps to the first bit as in WSJT-X.
- New test m3_unpack_fuzz_regression: random payloads through the FT/MSK/Q65 and JS8
  unpackers and the JS8 reply rules.
- SSTV archive: the file name is reserved atomically, so two images saved in the same
  second can no longer replace each other.

## m³ 0.6.6

- JS8 (JS8Call 2.2 protocol) in all four speeds Normal, Fast, Turbo and Slow: native C++
  port of the JS8Call receiver, LDPC decoder and modulator; band activity, heard stations,
  messages, macro bar, decoding of all speeds at once, directed commands with automatic
  replies (AUTO), relay, inbox, heartbeat/CQ timers and idle watchdog.
- Frequency list for all modes (Settings → Frequencies, as in WSJT-X/JTDX) with defaults
  from WSJT-X 3.0, JS8Call 2.2.0 and the IARU band plans; QSY on mode change; the band
  scheduler uses the list.
- New side tab Frequency for every mode: band, the stored frequencies of the band and a
  free frequency entry (FT and JS8 keep their band selector in the Mode tab). The QRZ tab
  is hidden for weather fax and the radio telescope. Frequencies outside the amateur bands (weather RTTY and fax) form
  their own group; a mode change leaves the rig on such a station. DWD weather RTTY
  stations and a matching RTTY preset (50 Bd, 450 Hz) are included.
- Frequency list: "Add missing defaults" adds the default entries the list lacks and keeps
  own entries. Saved lists get the defaults of modes they did not know yet, and an
  unchanged list is recognised in any order (it was stored as a fixed list before).
- Waterfall marker labels (RTTY Mark/Space, RX/TX) readable: text in black or white on a
  tag in the marker colour.
- PSK Reporter spots also for JS8, MSK144, Q65, RTTY, PSK, MFSK and CW.
- Wavelog/Cloudlog: logged QSOs and optionally the radio status are uploaded directly.
- Transceiver readout: CAT frequency (mouse wheel and double-click tune), TX power, SWR
  and ALC during transmission.
- Auto QSO keeps the TX marker with Hold TX, skips directed CQs the own station does not
  fit and answers only callers from the area of an own directed CQ.
- Settings are stored centrally; `--config NAME` selects separate configurations.
- One instance per configuration: a second start on the same settings file shows a message
  and exits; other configurations (`--config NAME`) run side by side.
- QRZ.com moved into the Logbook settings; new tab Display / FT colours; F2 opens Settings.
- Faster logbook (QSOs appended instead of rewriting the file), cty lookup and parsing;
  session diagnostics limited to 2 GB.
- Security: signed updates (Ed25519 signature on SHA256SUMS.txt, checked before an update
  is installed); settings file owner-only (0600); Wavelog refuses plain http to internet
  hosts including IPv6 addresses; ADIF field names are checked; JS8 relay off by default
  and automatic directed answers rate-limited.
- New m³ logo and program icon.
- German: tooltips and help of the text and image modes, the CAT and sound-card
  calibration pages of Settings, the logbook contest export and the About dialog are
  translated (they were English); About lists JS8 and the GPL-3.0-or-later licence.
  `--i18n-report` lists texts that are still English in the configured language.
- Help viewer uses the dark colours of the help pages in every theme; links were blue on
  grey before. About keeps the MadModem credits (the product renaming had replaced them).
- Source identifiers, files and build targets renamed from MadModem to M3/MultiModeModem;
  builds with Qt 5 and Qt 6 (macOS) again.
- License stated as GPL-3.0-or-later with the m³ copyright; notices for JTDX and the
  libraries bundled in the binary packages.

## m³ 0.6.5

- Rename to MultiModeModem (m³): program file, application name, data folders (settings
  and default logbook copied once from MadModem), proposed file names, ADIF PROGRAMID,
  desktop entry, title, About and help; README and AUTHORS state origin and credits.
- FT8/FT4 waterfall as in JTDX: fine FFT resolution, adjustable row time, UTC line per
  T/R period, CQ calls on the waterfall, RX/TX markers as signal-width bands.
- JTDX decode colours with "Default colours" reset; clearer line between periods.
- Decode filters: CQ/RR73/73 only, worked stations (last QSO within N days), countries,
  continents; rows stay hidden while the logbook answer is pending.
- Auto QSO always available (password-gated mode removed).
- Late RR73/RRR/73 after a given-up QSO is logged and answered with 73.
- PSK Reporter client for received FT8/FT4 stations (from JTDX, with the 1200-byte and
  5-byte frequency fixes of jtdx_contest); antenna per band.
- TX level in dB per band and mode, separate Tune level.
- Mode, RX state and window geometry remembered across restarts.
- Audio device list cached (fast Settings dialog, FT TX audio on time); waterfall
  history kept across TX cycles; local build number counts up automatically.

## MadModem 0.6.5

- Add correlated operational traces for Evil Auto QSO in Runtime log and compressed session logs.
- Show the distribution build number beside the version in the window title.
- Consolidate current documentation and remove obsolete development reports.

Earlier release information is available in [GitHub Releases](https://github.com/l-papadopol/MM/releases).
