# Vega and Lyra: peer systems

Vega is the VGA workstation; Lyra is the touchscreen workstation. Neither
requires the other. Share command semantics, protocol fixtures, computation
kernels and application models; keep display, input, storage and memory
policies specific to each board.

Initial shared source provenance: Vega/OS commit 6f2ef19, GPL-3.0-only.
The copied portable components keep their original namespace and license.
Until a common upstream library is extracted, compare these files and
fixtures at each paired release. Do not copy VGA drivers into Lyra.

| Capability | Vega | Lyra |
| --- | --- | --- |
| Console | VGA / PS/2 | UART baseline; touch keyboard planned |
| Desktop | Burrows VGA | Burrows Touch planned |
| Memory | mapped/banked PSRAM | internal RAM; detect actual hardware |
| Application models | calculator, Reversi, Life | shared host tests |
| Distributed compute | HBLIFE stripe | identical command and fixtures |
| HB Link | existing secure network transport | port after independent Wi-Fi qualification |
| Peer control | explicit local enable | explicit local enable; no unauthenticated commands |

Milestones: verify hardware and rollback; LCD and touch; bounded shared
application UI; SD; Wi-Fi with authenticated HB Link; bidirectional peer
control; Bluetooth as separate opt-in experiment. No assumption of PSRAM,
identical GPIO, or full framebuffer on Lyra. Use RGB565 strip buffers and
touch hit testing. Require physical tests on both boards before marking
common features qualified. Preserve independent operation on link loss.
