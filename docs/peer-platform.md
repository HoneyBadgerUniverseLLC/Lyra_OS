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

## Outbound authenticated peer qualification

The separate `peer` firmware profile keeps the existing Wi-Fi profile
available. From the local USB console, connect Wi-Fi, then run
`PEER TEST <Vega IPv4>` and enter the existing Vega TLS PSK at the
separate masked prompt. `PEER STATUS` reports progress and result.
The address must be an on-link unicast host other than Lyra or its gateway.
No incoming listener or arbitrary remote command is added to Lyra.

The test negotiates only TLS 1.2 PSK-AES128-GCM-SHA256 (identity `vega`),
validates VEGA1 framing, sends sequence-authenticated PING and a bounded
HBLIFE request, and compares the returned stripe with Lyra's local result.
The task has a finite deadline and wipes the one-shot credential from its
input and staging buffers. TLS and PSA key handles are freed on exit.
Do not put the key on the shell command line, in source, or in a log.

The existing Vega PSK grants access to Vega's wider remote allowlist;
this is a trusted bench-only interoperability test, not scoped peer
pairing. A dedicated per-peer credential and bidirectional authenticated
transport are still required for deployment. No plaintext fallback.
TLS 1.2 PSK does not provide forward secrecy. Internal RAM availability,
negative authentication, interruption recovery, and physical HBLIFE
round-trip must be qualified before promotion. No Vega firmware change
is needed for the initial outbound test.
