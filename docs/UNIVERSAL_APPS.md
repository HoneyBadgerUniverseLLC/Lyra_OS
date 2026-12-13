# HB PILOT and TesseraGrid

HB PILOT is the native bounded programming environment (GPLv3).
Type PILOT at the console, enter source lines, and use /RUN, /LIST,
/NEW, /DROP, /ABORT or /QUIT. Source is RAM-only. A statements wait
for the next input line without blocking the console event loop.
Programs have 24 lines, 63 characters per line, two-digit arithmetic,
strings of 14 characters, and a 4096-instruction limit across waits.

The canonical shared engine is HB_PILOT b5ef0f7, ports/session.
The 17 portable conformance cases and session lifecycle tests run
with make test. TesseraGrid retains its independent MIT license.

On Lyra, PILOT runs in the serial console and Burrows Touch Console.
Use the SYM/ABC toggle for PILOT punctuation. Back returns home and
discards that touch session. TesseraGrid has a touch desktop tile:
tap cells to toggle, STEP advances, RAND seeds, LIFE/HIGH/SEED
cycles rules, VIEW selects a quadrant of the 64x64 grid, RESET seeds
a glider, and EDGE/WRAP changes boundary behavior.
Serial and touch PILOT sessions are independent.

Host tests pass; firmware CI and exact-artifact physical qualification
are separate gates. No firmware has been flashed as part of this work.
