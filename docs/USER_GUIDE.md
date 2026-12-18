# Lyra/OS User Guide

Lyra/OS is an experimental small computing environment for the ESP32
Cheap Yellow Display (CYD), meant for local touchscreen use alongside
or independently of Vega/OS. The published repository currently
contains the serial console development baseline. The graphical
touchscreen, storage, wireless and Bluetooth are bring-up milestones,
not available features in this baseline. Do not replace your CYD
firmware just to try the shell.

## Try it on your computer first

Install a C++17 compiler and Make, get the source, and from the
repository root run:

    make host
    .host-build/lyra

The host console displays `lyra$`. Type commands and press Enter.
This runs portable shell logic without a CYD or ESP-IDF installation.

    HELP
    VER
    SYS
    APPS
    PING
    CALC 2+12

PING replies PONG locally, not a network ping. The calculation returns
14. Try different small integer expressions; an invalid expression
reports an error rather than saving data. Commands are case-insensitive.
Ctrl+D (end of input) closes the host program.

## Explore a small cellular automata worker

Lyra shares a portable Conway Life stripe calculation with Vega.
Try:

    HBLIFE 001c0000

The host-tested result is HBLIFE 0808. The input is packed hexadecimal,
one byte per row, eight cells per row, with the first and last rows
supplying neighbors for the interior rows. In this example a three-cell
horizontal line evolves into the interior rows of a vertical line.
It is a numeric experiment, not a touchscreen game yet. Only 3–10
packed rows are accepted; invalid hex returns usage. There is no saved
state or network operation.

## Hardware status

The firmware build targets an ESP32 CYD serial console; actual 2.8-inch
board revision, LCD controller and pins need verification. If you
already own a CYD, preserve its factory software and data. Read the
[hardware notes](hardware.md) and [technical guide](TECHNICAL_GUIDE.md).
A firmware build alone is not permission to flash; no public
touch-ready installer is supplied. UART-only behavior is deliberately
separate from the prospective touchscreen app UI.

## What to do next

Use make test to exercise the host models, discover the [Vega/Lyra peer
platform](peer-platform.md), and follow the documented milestones:
LCD, touch, SD, independent networking and then optional authenticated
peer control. The practical aim is a small independent touchscreen
appliance with calculator, games and simulation, not a requirement
to own a Vega. If something fails on the host, record the compiler,
command and full error; do not change pins or connect another board
to compensate. Report the detected board model separately from
claims about the running source.
