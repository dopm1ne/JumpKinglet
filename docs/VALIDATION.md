# Hardware validation

These results were measured on separately identified local builds during 1.0 development. The final production EBOOT and native source are preserved; final gallery captures were made in PPSSPP. Earlier instrumented measurements are not certification of the exact final binary on physical hardware.

## Physical PSP-2000

The maintainer reports successful gameplay on a physical PSP-2000, comparable to the PSP-3000 experience. No instrumented frame-time or clock report for PSP-2000 was supplied.

## Physical PSP-3000

| Metric | Result |
| --- | ---: |
| CPU / bus | 222 / 111 MHz |
| Diagnostic room visits | 43 / 43 |
| Frames | 2,580 |
| Average FPS | 59.251 |
| Missed VBlanks | 30 |
| DMA transfers / fallbacks | 166 / 0 |
| Audio blocks / reported errors | 937 / 0 |
| Minimum reported free RAM | 5,000 KiB |

Manual testing of the local build verified suspend/resume and Continue following HOME exit.

## Extended physical diagnostic

4 h 26 min 2 s; battery 100% to 15%, battery sensor 27–30 °C, no external power. Testing stopped at the battery safety threshold before all suites completed. This was a diagnostic workload, not typical gameplay battery life or CPU temperature.

## PPSSPP

43,320 frames; 256 room visits; 59.940 FPS average; zero missed VBlanks. Emulator results do not establish physical performance.

## Limitations

The release package and production captures are linked by their SHA-256 provenance. Natural campaign completion, exact PC parity, instrumented PSP-2000 measurements, PSP-1000 and 111 MHz remain uncertified. Private evidence retains exact source and binary identities.
