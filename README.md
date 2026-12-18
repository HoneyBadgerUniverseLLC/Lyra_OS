# Lyra/OS

[Start here: User guide](docs/USER_GUIDE.md) | [Technical guide](docs/TECHNICAL_GUIDE.md)

A small operating environment for the ESP32 Cheap Yellow Display (CYD).
Lyra and Vega are peer computers in the Honey Badger Universe. Either should
be usable alone, or alongside the other through HB Link.

This first development baseline provides a bounded serial shell, portable
calculator and Life stripe worker, and shared regression fixtures. LCD,
touch, SD, Wi-Fi and Bluetooth drivers are separate bring-up milestones,
not working features yet.

Run `make test` for host tests, `make host` for the console prototype,
or build for ESP32 with ESP-IDF 6.1:

    idf.py set-target esp32
    idf.py build

No flash until board revision, recovery backup and firmware are verified.
See docs/peer-platform.md and docs/hardware.md.

[GPL-3.0-only](LICENSE). Honey Badger Universe LLC.
