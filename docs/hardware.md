# CYD hardware qualification

Target candidate: ESP32-2432S028R, 2.8-inch resistive touchscreen.
Confirm actual revision and LCD controller (ILI9341 versus ST7789) before
enabling the driver. Published original-board pin candidates:
TFT SPI2 SCK14 MOSI13 MISO12 CS15 DC2 backlight21; touch SCK25 MOSI32
MISO39 CS33 IRQ36; SD SPI3 SCK18 MOSI23 MISO19 CS5. Touch and SD require
separate bus ownership or software touch SPI. These are not verified on
the physical board. Do not drive unused pins or assume PSRAM.

An original CYD flash backup is present in VegaOS/backups/cyd-v1.3-20261210.
Verify the attached serial identity and independently verify recovery
backup before flash. No proprietary firmware or credentials in Git.

Reference: https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display

## LCD candidate qualification

Serial-only remains the default. Build a specific candidate with
`idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ili9341.defaults" build`
(or substitute st7789). Use a clean build directory and fresh sdkconfig
when changing profiles. CI builds all three separately.

The candidates use the shared CYD pin map with a conservative 10 MHz SPI
clock, 240x320 portrait, a single 480-byte RGB565 row buffer, and no PSRAM.
ST7789 starts with SPI mode 3 and inversion enabled, ILI9341 with mode 0
and inversion off. These are test assumptions, not verified board facts.
No MISO, touch, SD, or expansion pins are driven. Backlight enables only
after the complete test image transmits. Check border, text, six color
bars and checkerboard; serial output confirms transfer, not visibility.
If the screen is wrong, return to the serial profile or factory backup
before adjusting controller, rotation, inversion or byte ordering.
Reference: https://www.displayengineer.com/compatible/esp32-2432s028r-cyd

## First light: 2026-12-10

Guition ESP32-2432S028 PCB V1.3, dual USB, ST7789 candidate faee2e5.
User confirmed visible text, but reported that it is backwards. Adjust
MADCTL from 0x00 to 0x40 (MX only); keep color order, inversion and SPI
settings unchanged. Corrected orientation requires a new physical test.
Serial VER, PING, SYS and HBLIFE 001c0000 returned expected responses.

Orientation correction 936585d flashed on 2026-12-10; user confirmed readable
text. Serial PING returned PONG. No claim of color accuracy or touch yet.

## Touch qualification candidate

The separate touch profile uses software SPI mode 0 on GPIO25/32/39/33
and active-low IRQ GPIO36, per published CYD wiring. It preserves SPI3
for SD. GPIO36/39 input only; no internal pull-up assumed. See
https://www.displayengineer.com/compatible/esp32-2432s028r-cyd .

Tap each yellow corner square in sequence and release. The accepted square
turns green; the next turns yellow. Four raw samples determine axis swap,
direction and scale. Rejected calibration restarts. Subsequent taps draw
magenta squares and emit POINT coordinates on UART. Calibration is RAM-only
and repeats on reboot. Median sampling and two stable polls reject noise;
no writes to SD or NVS. This is a driver qualification candidate, not a
touch desktop. The default and existing ST7789 profiles leave touch disabled.

## Burrows Touch experimental profile

Operator confirmed four-point calibration on firmware 1bd3a3d.
The separate burrows profile starts with the same calibration then opens
a four-tile launcher: Paint (20x20 tap sketchpad, eight inks and clear),
two-player Reversi, Info and Calibrate. BACK returns home. Paint and
Reversi state survive app switching in RAM. No persistent calibration,
drag drawing, networking, file storage or multitasking yet. The original
touch profile remains available for diagnostic marker testing. Serial
shell remains available throughout. New desktop needs physical testing.

## Saved calibration and touch console

Operator confirmed Burrows Touch working on 56e570b. New Burrows profile
stores a versioned, checksummed calibration record in the dedicated
lyra_touch NVS namespace. Missing or invalid records fall back to four
targets; NVS errors never trigger a partition erase. CALIBRATE via UART
or the launcher repeats the procedure, saving only a valid result.
Diagnostic touch profile remains RAM-only.

CONSOLE opens a bounded QWERTY-style uppercase touch keyboard with
digits, arithmetic operators, SPACE, DEL and ENTER. It runs the same
native commands as the independent serial shell. Try PING, HELP or
CALC 2+3. This is a command console, not yet a general text editor.
Physical reboot and key-input qualification are required.

## Experimental Wi-Fi profile

Operator confirmed saved-calibration/console firmware b4f13da working.
Separate wifi profile enables station-only WPA2 connectivity. Radio is
off at boot. Use local USB UART at 115200, WIFI CONNECT, then supply the
case-sensitive SSID and key in the separate masked-entry prompt. Do not
put a password on the command line or in logs. ESC cancels. Credentials
are session-only (driver RAM); no password is stored in NVS. Durable
credential storage is deferred until an encrypted storage design is
qualified. WIFI OFF deinitializes the station. WIFI STATUS reports DHCP,
gateway, DNS and signal. DNS hostname starts an asynchronous lookup;
DNS displays its result. No listeners, AP mode, or remote control.
Touch console supports status/diagnostics; credential entry currently
requires UART. Firmware and actual WPA2/DHCP/DNS must be qualified.
