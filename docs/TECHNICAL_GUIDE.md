# Lyra/OS Technical Guide

The [user guide](USER_GUIDE.md) is the entry point for the host
experiment. This is a development baseline for a CYD-specific ESP32
environment, not a qualified LCD/touch firmware. The Vega relationship
is portable models and protocol fixtures, not shared hardware drivers.

## Build and source structure

`make host` compiles src/shell.cpp, src/app_core.cpp and tools/host.cpp
as C++17 with bounded, testable inputs and no board SDK. `make test`
also exercises the calculator, Reversi, protocol, Life stripe and
Tessera engine models. Host fixture success does not imply that any
graphical app is connected to the shell or physical touchscreen.

The ESP-IDF 6.1 target uses main/main.cpp and main/CMakeLists.txt.
It installs UART0 with a 512-byte receive queue, then feeds available
bytes to Console via a 100 ms wait. It deliberately does not drive
unverified LCD, touch or expansion pins. Build from the root with
idf.py set-target esp32 and idf.py build. See the actual board
[hardware notes](hardware.md) before any authorized deployment.

## Shell and computation contracts

The shell uppercases commands in a bounded 192-byte buffer; overlong
lines are rejected, CR/LF submits, backspace/DEL erases. No REBOOT
or remote control command is exposed. HELP, VER, SYS, APPS, PING,
CALC and HBLIFE are implemented. PING is a local fixture reply.
CALC returns a checked signed integer expression result or error.

The stripe worker in include/life_stripe.hpp accepts 3–10 packed
hexadecimal rows, eight bits per row (least significant bit first).
It applies Conway B3/S23 with fixed dead lateral boundaries and
halo rows, yielding 1–8 interior rows. Output fits 17 bytes including
NUL; no allocation, network operation, storage or persistent state.
The fixture 001c0000 -> 0808 provides a concrete boundary-aware
regression. The tessera engine and Reversi are portable host-tested
models, not implemented user-facing touch apps in this baseline.

## Hardware integration design

Candidate ESP32-2432S028R must be checked for actual LCD controller
and revision before enabling any driver. TFT and touch/SD buses
have different candidates; possible conflicts require controller and
pin verification, not assumptions based on Vega. See [hardware](hardware.md)
for candidate mappings. Do not assume PSRAM; use bounded strip buffers
and calibrated touch hit testing. Validate LCD orientation and touch
alignment separately, then input, SD and network. Measure internal
heap and display timing; build/test evidence is not a physical result.

## Peer interoperability and safety

[Peer platform](peer-platform.md) documents source provenance (portable
Vega commit 6f2ef19) and fixture sharing. Keep CYD hardware issues
separate, maintain independent operation on link loss and require
explicit authenticated enable for peer control. The portable protocol
fixtures are not an operational remote service. Wi-Fi, TLS, HB Link,
Bluetooth and storage require their own implementation and test gates.

Preserve original flash and independent recovery before hardware work,
verify exact device identity and obtain approval; do not rely on an
assumed local path. Keep device credentials and backups out of Git.
Record build revision, tests, board/controller evidence and which
features were actually exercised. For now, reproducible host behavior
is the useful public interface.
