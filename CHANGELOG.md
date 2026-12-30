# Changelog

All notable changes to this board-support package. A capability is only listed
as hardware-verified once it has been run on a real board; dates are observation
dates. See [docs/HARDWARE-FINDINGS.md](docs/HARDWARE-FINDINGS.md) for the full
evidence and claim tags.

## [Unreleased]

### Fixed
- **A touch bus left stuck by a reset is freed at start-up.** A reset that cuts an
  I2C read short can leave a chip holding SDA low; then nothing on the bus
  answers and the screen stays dark. The first `I2cBus::begin()`, which both
  boards' `begin()` calls, now clocks it free. A healthy bus is not driven. On one
  3.5-inch board with touch read almost constantly, 34 of 120 resets failed to
  start the board before the fix; with it, none of 220 did, 9 of which began
  with the bus stuck. Not tried on the 2.8-inch board.
  [Details](docs/HARDWARE-FINDINGS.md#shared-ic-bus-discipline).
- **2.8-inch touch no longer stays dead when the chip misses the start-up check.**
  The CST3530 can be asleep on an untouched screen; `Touch::begin()` asked once
  and touch then did nothing until a reset. Each read now asks again until the
  chip answers, and that read also returns the touch. Host-tested and built; not
  yet run on a board.

### Changed
- **The card examples and the board check try the microSD card three times**,
  300 ms apart, before reporting it missing (`sd_35`, `sd_28`, `board_check_35`,
  `board_check_28`). Separate firmware on a 3.5-inch board saw a good card fail
  to start once in 185 resets. Built only; not yet run on a board.
- **Flash size stated for both boards.** The 3.5 and 2.8 have 32 MB. The
  partition table's comments called it a 16 MB part; the table itself is
  unchanged and uses the first 16 MB by choice.
- **The Apache-2.0 licence text is included.** Five files (the audio drivers for
  both boards and the camera settings table) were marked Apache-2.0, but the
  licence was not in the repository or the package. The README lists them, and
  the package's licence field names it too. No code changed.
- **TFT_eSPI's licence text is included** for the ESP32-C5 display files in eight
  examples' `tft_c5/` folders, and the link to RockBase's repository, which has
  moved, is corrected. No code changed.
- **New letters in `touch_audio` and `touch_redraw`**, drawn for this project. The
  earlier ones came from Em3ritus's umbravox, which is GPL-3.0, and were
  included here without credit by mistake. Built only; not yet seen on a board.

### Verified
- **The quiet GPS driver on a 2.8-inch board** (2026-11-27): with no receiver,
  no I2C error lines in 66 s and one probe every 10 s; a receiver connected
  while running was picked up with no reset; after a power-on from cold with a
  receiver attached it was found on the first probe. No failed read cycles or
  touch reads. [Details](docs/GPS.md#with-no-receiver-attached).
- **The 3.5-inch board's microSD card above 4 MHz** (2026-12-16): a bench build
  wrote and read back 40 MB at 4, 9.6, 16 and 24 MHz, with the display idle and
  redrawing, without an error; about 2 MB/s at 24 MHz against 0.45 MB/s at
  4 MHz. One board, one card.
  [Speeds and limits](docs/BOARD-WS-C5-35.md#microsd).
- **A true 20 MHz card clock with Wi-Fi running, 3.5-inch board** (2026-12-16):
  48 MB without an error, in separate ESP-IDF firmware with its own card driver,
  not this BSP's Arduino examples. One board, one card.

### Repository
- **The content scan runs on every push and pull request.** The scan the
  release check runs on a package (home-folder paths, email addresses, whole
  device addresses, GPS positions, attribution lines) is now its own script,
  `tools/release/scan_content.sh`, and a workflow runs it over a clean export
  of each push and pull request, so a problem is caught when it is written and
  not at release time. It refuses any whole device address, made-up ones
  included, so the doctor's tests now join theirs from pieces.

## [0.7.0] — 2026-11-27

The camera on the 3.5-inch board, the board doctor as a web page, a GPS driver
that stays quiet with no receiver, and fixes for boards that restart over and
over or drop off USB. Existing code builds unchanged. Windows is not yet
tested for any of the doctor fixes.

### Added
- **Camera on camera-fitted 3.5-inch boards**: `WsC5_35::Camera` identifies
  the BF3901, loads its settings and receives 240x320 RGB565 pictures through
  the chip's parallel-input peripheral, with a host test and the `camera_35`
  example. On one board on 2026-11-15 pictures arrived about seven a second
  with valid headers and the owner saw a live picture, upright and not
  mirrored. Colours looked right to the owner once the white balance was
  started from lower gains; the owner judged the picture quality poor. The
  settings table file is Apache-2.0.
- **The board doctor as a web page**, <https://slickrick773.github.io/ESP32-C5-BSP/>:
  check and cure from desktop Chrome or Edge with nothing to install. Source in
  `web/doctor`. On a 2.8-inch board in Chrome on a Mac it agreed with the
  command-line doctor on a healthy board and cured a board broken on purpose
  (bootloader at `0x0`), 2026-11-15; a 3.5-inch board was checked and cured
  from the live and local page the same day. Not tried: Edge, Windows, Linux.
  11 host tests.

### Fixed
- **A board with no GPS receiver filled the console with I2C errors.** The
  LC76G driver ran its full read cycle twice a second whether or not a
  receiver was plugged in, and the Arduino core logs each unanswered one-byte
  write: three error lines every 500 ms. The driver now checks for a receiver
  with an address-only probe, which the core does not log, on its first step
  after boot and then every 10 s, and runs read cycles only once one has
  answered. `Gps::presence()` reports Unknown, Absent or Present, and
  `Gps::probes()` counts the checks; `cycles()` and `fails()` stay 0 while
  absent. A receiver that has answered is polled exactly as before, including
  when it later stops answering. No logging is turned down. The decision is in
  `src/part/lc76g_presence.h` with a host test (`test_gps_presence`).
  Measured on one 3.5-inch board on 2026-11-26 with a bench sketch: with no
  receiver, 62 s from reset printed 360 I2C error lines before and none after,
  and the GPS step fell from about 31 ms twice a second to under 0.5 ms every
  10 s. A receiver plugged in after 31 minutes of running was picked up by the
  next probe with no reset. With a receiver attached, three resets each gave
  NMEA on the first read cycle, 110 ms after the driver started, with no
  failed cycle. Touch reads with no finger down did not fail or slow either
  way. The owner reported a quick fix after power-on from cold with a
  receiver, and touch working with a finger down (not timed or logged). Not
  tested: the 2.8-inch board.
- **The web page's cure could stop with "the first 64 KB could not be read"**
  on a board caught while its bootloader ran: a watchdog left armed there
  moved the chip out of its loader about 8 s later. The page now turns the
  chip's low-power watchdogs off once connected, as Python esptool does. On
  a 2.8-inch board in Chrome on a Mac, 2026-11-25: cured after a 15 s wait,
  every piece read back correctly.
- **A board that keeps dropping off USB was called `healthy`.** Both doctors
  now say `off usb`: the command-line doctor from how much of the time the
  port was there while it listened (14% on a board broken on purpose, steady
  on a good one), the page from how often the board slipped away before it
  was caught.
- **The command-line doctor and c5flash now find the board on Windows.** They
  looked only for macOS and Linux port names, so on Windows they found no
  port. With pyserial (which `pip install esptool` brings) they now find the
  board's port by its USB maker, a COM port included. Host-tested; not yet
  tried on a Windows machine.
- **A board on USB for under a second at a time can now be cured from the
  command line.** Each try started a new esptool, which took longer to start
  than the port was there. The doctor now waits for the port and sends the
  reset into the chip's loader the moment it appears, which keeps USB steady.
  On a 2.8-inch board given a program that turns USB off as it starts and
  restarts every 1 to 4 s (port present about 0.85 s at a time), on a Mac,
  2026-11-25: three rounds of breaking and curing, all cured with nothing
  pressed. A user's board in this state showed for about 0.3 s on Windows;
  that has not been tried.
- **A board that restarts over and over could not be reached.** Its USB port
  comes and goes, so the web page's port list showed it for a moment at a time
  and the command-line doctor could answer "no answer". Both now wait for the
  port and try several times and several ways. On a 2.8-inch board broken on
  purpose, 2026-11-15: the web page caught and cured it, and the command-line
  `check` reached it five times out of five (before the fix it missed on the
  first try that day). Reported by a user on Windows; not yet confirmed there.
- **The web doctor could not save a board's first 64 KB when one block stalled
  the chip**, so it refused to cure (it wrote nothing). Seen on a 3.5-inch board
  with saved settings: the reply to the block at `0x9580` stalls. The page now
  reads such a block another way. On that board the cure then completed and the
  backup matched an independent read, 2026-11-15.

## [0.6.1] — 2026-11-15

A tool for a board that looks dead, and a board check you can read on the
screen. The library itself is unchanged from 0.6.0.

### Added
- **`tools/c5doctor`** — for a board that looks dead. `check` asks the chip's ROM,
  reads back the bootloader, partition table and program, watches the start-up,
  and names what is wrong (for example a bootloader written at `0x0` instead of
  `0x2000`). `cure` saves the board's first 64 KB, writes a known-good test image
  from a checked pack, verifies it and checks again. `pack` makes such a pack
  from a PlatformIO build. Tried on a 3.5-inch and a 2.8-inch board, each broken on purpose two ways and
  cured each time. 14 host tests.
- **Cure packs on the release page**, one per board, each holding that board's
  whole-board check. Each was written to its board with the doctor and started,
  2026-11-15.

### Changed
- **The whole-board check draws its table on the screen** when the checks are
  done and turns the backlight on, so a board with no computer watching shows
  that it runs. It used to leave the screen dark. The owner read the table on
  both boards, 2026-11-15. The ten serial lines are unchanged.

## [0.6.0] — 2026-11-10

New controls for the 3.5-inch board, and a correction to what one expander line
does. Existing code builds unchanged.

### Added

- **3.5-inch speaker switch, PWR button, header lines and charge current.**
  `Expander::setSpeakerAmp`, `Expander::powerButton`,
  `Expander::headerMode` / `headerWrite` / `headerRead` (E8 to E15) and
  `Battery::setChargeCurrentMa` / `chargeCurrentMa`, with host tests and a
  self-checking example, [extras_35](examples/extras_35/README.md). Checked
  on hardware, including charging on a board with a LiPo; see the example
  for the limits.
- Pin-map constants `EXIO_AMP_EN`, `EXIO_IN_REG` and `EXIO_PWR_KEY`.

### Fixed

- **EXIO5 on the 3.5-inch board is the speaker amplifier enable, not panel
  power.** Bench-tested: with it low the speaker is silent and the display
  keeps running. Comments and documents are corrected. `EXIO_POWER` remains
  as an alias for `EXIO_AMP_EN`. Start-up behaviour is unchanged.

### Documentation

- **Porting checklist.** [docs/PORTING-CHECKLIST.md](docs/PORTING-CHECKLIST.md)
  gathers what every firmware port to the 3.5-inch board has had to get right
  (build flags, start-up order, shared buses, touch, GPS, radio, how to verify),
  each item linked to the finding behind it, with the 2.8-inch differences.
- **Sixteen expander lines.** E8 to E15 on the pin header are expander lines
  reached with two-byte writes. E8 and E9 were tested as outputs and inputs
  with a jumper wire.
- **Battery charge settings at power-up** on the 3.5-inch board: 200 mA,
  4.2 V on the board tested.

### Repository

- **Registry publishing from a clean checkout.** A workflow publishes each
  GitHub release to the PlatformIO registry. It packs a clean export of the
  release tag, checks the package file-for-file against the tag, scans it, and
  only then uploads, behind an approval step.
  `tools/release/check_package.sh` runs the same checks locally.

## [0.5.1] — 2026-11-10

Documentation and repository housekeeping. No code changes.

### Documentation

- **Clean startup: wait before lighting.** The 3.5-inch recipe now waits 150 ms
  between the last draw of the first frame and turning the backlight on. One
  firmware port to this board still showed static or the old picture for a few
  frames without it; with it, slow-motion video of a reset and a cold boot was
  clean there and in five further ports. See
  [Clean startup](docs/BOARD-WS-C5-35.md#clean-startup). No code changes.
- **USB-reset start-up crash documented.** On some firmware images a reset
  sent over USB crashes PSRAM start-up once and the board then boots normally;
  the RST button and power-on were not affected in testing. Position-dependent,
  mechanism unknown. See
  [HARDWARE-FINDINGS](docs/HARDWARE-FINDINGS.md#a-reset-sent-over-usb-can-crash-psram-start-up-on-some-images).

### Repository

- **Contributing guide and issue forms.** [CONTRIBUTING](CONTRIBUTING.md) sets
  out the evidence rule for hardware claims; issue forms for bug reports and
  hardware results ask for the board, the reset type and a boot log.
- **PlatformIO package manifest** now lists exactly what ships (`export` in
  `library.json`), so the library can be published to the PlatformIO registry.

## [0.5.0] — 2026-11-10

The 2.8-inch board reaches parity with the 3.5-inch, both boards gain audio in
both directions, a clock, an IMU, a temperature/humidity sensor and a
whole-board check, and every earlier hardware result was re-run before release.

### Added
- 3.5-inch ES8311 speaker playback: `Audio::begin()` / `setVolume()` / `end()`
  and the `audio_35` three-tone example. Clean playback confirmed by the owner
  on 2026-11-10. Pitch accuracy is unverified.
- 3.5-inch microphone capture: `Audio::beginRecording()` / `endRecording()` and
  the `mic_35` level-test example. Hardware-tested on 2026-11-10: the level is low
  when silent, rises with sound and clips on loud nearby sound, and the owner
  judged one 3-second speech capture clear. Playback configuration is
  unchanged; playback and capture are one at a time.
- Microphone preamp gain: `Audio::setMicGain()` and a gain argument to
  `beginRecording()`. A hardware sweep on 2026-11-10 rose at every step.
- 3.5-inch real-time clock driver (`WsC5_35::Rtc`) and IMU driver
  (`WsC5_35::Imu`), with host tests and the `onboard_35` readout example.
  Hardware-tested on 2026-11-10 for the clock counting and the IMU at rest
  and turned over. `BOOT_BUTTON` pin constant added; presses confirmed.
- `sd_35` microSD example: mount, write, read back, delete. Passed on
  2026-11-10 with one card at 4 MHz while the display was idle.
- `touch_audio` combined display, touch, speaker and microphone sample. The
  tone plays from a background task. On 2026-11-10 the owner heard it clean
  while scrolling the list. It is rendered at startup: generating it while
  playing was slower than real time on this chip and made it pulse.
- `audio_selftest_35`: the board plays a tone and checks it on its own
  microphone using I2S in both directions, then prints PASS or FAIL. On
  2026-11-10 it passed three of three hardware runs and reported FAIL with the
  speaker silenced.
- 3.5-inch temperature/humidity driver (`WsC5_35::Env`, SHTC3 at `0x70`) with
  host tests, read out by `onboard_35`. Hardware readings on 2026-11-10 were
  plausible with valid checksums; accuracy is untested.
- `Battery::setBackupCharge()` / `backupCharge()` for the PMU's backup-pin
  charger, for boards modified with a rechargeable clock cell.
- `audio_35`, `mic_35`, `audio_selftest_35`, `sd_35`, `onboard_35` and
  `touch_audio` added to the CI example build matrix.
- Optional dark startup via `Board::begin(0)` / `Expander::begin(0)`, preserving
  the full-brightness default and existing reset timing.
- Reusable ESP32-C5 SPI2 reset plus one-time per-board `prepareSharedSpi()`,
  with display and SD deselected before either device uses the shared bus.
  Repeated board initialization does not reset an already prepared SPI bus.
- Additive classified touch sampling (`Contact`, `Released`, `Unavailable`,
  `Error`) while preserving `read()` and `poll()`.
- CI coverage for both 2.8-inch examples, native driver tests, flasher tests,
  and isolated consumer builds.

### Added (2.8-inch, 2026-11-10)
- Microphone capture for the 2.8-inch board (`Audio::beginRecording()` and
  friends) with host tests, and the `mic_28` and `audio_selftest_28` examples.
- GPS on the 2.8-inch board: `gps_28`, using the shared LC76G driver with its
  new option to never address `0x58`, which the touch controller owns there.
  Hardware-verified with a fix and with touch working alongside.
- Clock, IMU and temperature/humidity sensor on the 2.8-inch board through the
  shared drivers, with the `onboard_28` example.
- `sd_28` and `touch_audio_28` examples.
- `board_check_35` and `board_check_28`: every onboard device in one run,
  printed as a PASS/FAIL table.
- `tools/bench/serial_log.py`: reset a board and print its serial output with
  timestamps.
- All new examples added to the CI build matrix.

### Changed
- The PCF85063, QMI8658, SHTC3 and LC76G drivers moved to `src/part/` and are
  shared by both boards. The `WsC5_35::Rtc`, `Imu`, `Env` and `Gps` names are
  unchanged; `WsC5_28::` equivalents are new. `Gps::begin()` gained an optional
  argument and keeps its previous behaviour by default.
- The 3.5-inch speaker test and touch demo now play 1 kHz at PCM peak 4500
  instead of 440 Hz at peak 12000. The old level was clipped; the new one is
  undistorted and at a pitch the small speaker reproduces well.
- README status table: audio, onboard devices and microSD are now phases 7, 8
  and 9; "Sample" is kept for the two demonstrations that add no driver.
- README status: the 2.8-inch board now has its own table.

### Validation (2026-11-10)
- Earlier results were re-run rather than carried forward: battery readout,
  the single-core helper, interrupt-gated touch, and Wi-Fi, GPS and touch
  running together all held on hardware.
- Startup behaviour was measured from video. Static on cold boot and the
  previous frame reappearing after RST are both the panel's memory showing
  before the first frame is written, and starting dark removes both. About one
  second of grey glow before any application code runs remains and cannot be
  removed in firmware. The board notes gain a "Clean startup" section.

- The PSRAM error line printed at every boot was traced to its source: a
  pre-v1.2 chip workaround in the pinned core that runs before PSRAM is set up.
  Expected to be harmless on the v1.2 boards tested; not something the BSP can
  change.
- The startup probes are now tracked as labelled diagnostics, with their host
  test in the suite and `exio_probe` in the CI build matrix.

### Findings (2026-11-10, 3.5-inch)
- The real-time clock has no backup cell. It lost its time with USB removed
  and no LiPo fitted, and kept it through a 10-second unplug on a second
  board with a LiPo.
- The original `audio_35` listening level (440 Hz, PCM peak 12000, codec
  volume `0xE0`) was clipped, and the small speaker barely reproduces 440 Hz.
  The default was changed to a clean 1 kHz tone; see Changed above.
- The microSD card worked while the display redrew on the shared SPI bus in a
  bench build.
- The devices at I²C `0x70` and `0x6E` are identified as the SHTC3 sensor and
  the BF3901 camera's control port.

### Fixed
- `c5flash write` now exits unsuccessfully whenever verification reports a
  textual mismatch, even if the transport subprocess itself returned zero.
- Overview documentation now matches the verified 2.8-inch battery evidence.

Release validation: the host driver suite (including the bootloader-I2C fault
tests), 13 flasher tests, CI builds of all 26 examples and the two clean
consumer builds. Hardware results are listed entry by entry above and in
[docs/HARDWARE-FINDINGS.md](docs/HARDWARE-FINDINGS.md); what was not exercised
is listed under Known limitations in the README.

Full dark-boot acceptance **FAILED**: cold boot still briefly shows uninitialized
panel memory, and reset still shows the retained previous frame. The behaviour was
characterised: the backlight is on at power-up and the expander's PWM output
controls it — a PWM=0 write to expander register `0x05` is observed to darken the
panel, a physical RST restores the glow and re-defaults the PWM response, and
esp_restart does not. The glow appears in ROM download mode with neither the
second-stage bootloader nor the application running, so it does not require any
user-flashed ESP firmware. The tested ESP-side suppressions (`begin(0)`, an
`initVariant()` hook, the after-init bootloader PWM=0 write) did not eliminate the
observed flash; whether an earlier ROM-level action could pre-empt it is unresolved,
as the first-illumination timing against ROM startup was not measured. Candidate
approaches to remove it entirely — a change to the CH32's power-up state (firmware
not published by the vendor) or a hardware gate — are plausible, not established
requirements. Not established: whether
the expander drives the line high at power-up or it defaults high undriven, and the
flash's optical duration (not instrumented). The retained frame is seen on reset and
did not persist to the final image on a true cold boot. An experimental IDF 5.5.2
after-init bootloader PWM=0 probe was built, host-tested, explicitly authorized,
flashed and verified (`[dark-start] result=0 attempts=1`, normal display and touch),
and eliminated **neither** symptom. See
[its limits and recovery plan](tools/startup_probe/README.md). Re-measured from
video on 2026-11-10: see Validation above and the board notes' Clean startup
section for what starting dark does remove.

## [0.4.0] — 2026-10-29

A reliability + tooling release. **No function-signature or pin changes**; there
is a **notable return-value compatibility change** — `recover()`'s semantics (see
below). The
changes make the package's packaged behaviour match its reliability promise.
Evidence levels are kept distinct: *host-tested* = logic proven by native mocked
tests, *compile-tested* = builds in a clean consumer, *hardware-verified* = run on
a real board (see [docs/HARDWARE-FINDINGS.md](docs/HARDWARE-FINDINGS.md)).

### Fixed (reliability — host-tested)
- **One shared-bus locking policy on every runtime client.** `Battery::refresh()`
  and `Expander::backlight()` now take the shared-bus `Guard` before any bus op and
  do nothing on a failed acquisition (no reopen, no read/write), matching
  `Gps::service()`. Previously both touched the bus with no lock, so a battery
  refresh could tear down the bus inside a GPS transaction in another task.
- **Touch rejects short reads.** `ftRead()` demands all requested bytes and fails
  on a partial packet instead of zero-filling it, so a truncated read can no longer
  surface as a phantom point near `(0,0)`.
- **`I2cBus::recover()` — return-value semantics changed.** It now returns exactly
  its observable postcondition: SDA sampled released (high) before the controller
  restart. Previously an already-released SDA returned `false`, and an unsuccessful
  recovery could return `true`; both are corrected. The header also now documents
  that the result is not a usability guarantee and that callers hold the lock. No
  in-tree caller depended on the old return value.

### Fixed (tooling — host-tested)
- **`c5flash`**: the read fallback clamps the final partial chunk (a non-`0x1000`
  read no longer over-reads), auto port-detection requires exactly one candidate
  (explicit `--port`, empty rejected), and the port path is resolved once per
  invocation and reused across chunks/retries.

### Added
- **`test/host/`** — native (no-hardware) mocked regression tests compiling the real
  drivers (20 assertions: locking, short-read, recovery, lock lifetime).
- **`tools/c5flash/test/`** — host-only mocked tests (10) for the read/port fixes.
- **`docs/CONSUMER-SETUP.md`** — the validated clean-consumer install (exact pin,
  delivered example scaffolding, resolved toolchain), separating the *compile-tested*
  non-display path from the still-*unvalidated* display path.

### Changed
- Version metadata aligned to `0.4.0` across `library.json`, `library.properties`,
  and `ESP32C5_BSP.h` (the header previously reported a stale `0.3.0`). Historical
  tags are retained.

## [0.3.2] — 2026-10-27

### Added
- **`examples/screen_flush`** — a standalone example that cycles the panel
  through full-screen white/black + R/G/B to clear **ST7796 image retention**
  (the faint ghost a long static, high-contrast screen can leave). Builds clean.

### Fixed
- **`tools/c5flash` now writes with explicit `--flash-mode dio --flash-freq 80m`.**
  Writing the bootloader segment with `--flash-mode keep` left a bad flash-mode
  byte in the image header; the ROM rejected it (`invalid header` →
  `ets_flash_boot` assert → watchdog reboot loop), so every build "booted" to a
  dark screen. Read the ROM/console log first when a flash won't boot.

### Changed (hardware findings)
- **Black panel after a USB reset — cause corrected.** It's the **NeoPixel on
  GPIO27** (the I²C SDA line) corrupting the shared bus on reset, cleared by
  disabling the NeoPixel (Marauder #1665) — *not* the power-rail dip the 0.3.1
  note guessed ("not a GPIO/signal conflict" was wrong for the reset case). The
  separate **USB→battery** panel-black stays its own symptom, still UNVERIFIED.
- README: the fleet-adoption list now includes **AWOKxDAG**, and the
  `screen_flush` example is listed.

## [0.3.1] — 2026-10-26

### Added (hardware findings)
- **NeoPixel is on GPIO27 — which is the I²C SDA line.** A Pancake-style LED on
  GPIO27 corrupts the shared bus (touch/expander/PMU/GPS); there is no usable
  NeoPixel on this board.
- **Backlight dimming runs off the CH32V006 expander PWM**, not a `TFT_BL` pin
  (`TFT_BL = -1`); a config that doesn't route through the expander gets no
  dimming.
- **AXP2101 fuel gauge readable over raw I²C** (chip ID `0x03`=`0x4A`, enable
  `0x18` bit 3, present `0x00` bit 3, percent `0xA4`) — no XPowersLib required,
  for toolchains that can't pull it in.
- **The USB link stalls on some data patterns during large transfers** — chunk
  the transfer (512 KB write segments; 64 KB → 4 KB reads with a shifted retry)
  to work around it. Now has a tool: **`tools/c5flash`**, an esptool-5.x wrapper
  that does the chunking + retry + verify on the ROM loader (`--no-stub`).
- **Panel can go black on a USB→battery switch or after a USB reset** (symptom
  verified; cause flagged UNVERIFIED — a power-rail dip is suspected). A `RST`
  clears it.
- **GPIO13/14 are the native USB D-/D+ lines** — never assign a UART there
  (documented in 0.3.x; a downstream port lost USB by inheriting a UART GPS on
  14/13).

### Changed
- README: corrected the Phase 6 status (published; fleet adoption underway), and
  the architecture listing now includes the `battery` board driver and the
  `battery` / `touch_int` / `reliability_reference` examples.

## [0.3.0]

- Published. GPS byte-sink / transport-only mode for the LC76G over I²C.
- Capstone (`reliability_reference`): Wi-Fi + GPS + touch + battery on the shared
  bus at once, hardware-verified.

## [0.1.0 – 0.2.0]

- Phases 0–5: scaffold + hardware-findings doc; board definition, pin map,
  ST7796 display, FT6336 touch; shared-I²C core (reopen / lock / timeout /
  recovery) + touch hardening; LC76G GPS over I²C (29 sats, HDOP ~0.6); AXP2101
  battery readout (89% / 4.15 V / charging); single-core task-pinning helper +
  chip utilities. All hardware-verified on the Waveshare ESP32-C5-Touch-LCD-3.5.
