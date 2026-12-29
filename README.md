# switch-sim

[![CI](https://github.com/Shalev-Avraham/switch-sim/actions/workflows/ci.yml/badge.svg)](https://github.com/Shalev-Avraham/switch-sim/actions/workflows/ci.yml)

A miniature of how network switch software is verified: a **reference model** of a Layer-2 Ethernet switch in Python, a **firmware-style Ethernet header parser** in C, and **test suites gated by CI** on every pull request.

> **Status:** the C parser, the Python switch model and their test suites are done. ideas for later: scoreboard and a backend abstraction.

## Why this project

Switch SDKs and firmware are verified long before silicon exists, against a simulation and a golden reference model, with large regression suites that run automatically. This repository rebuilds that loop at a small scale:

| Real-world practice              | Here                                                                                 |
| -------------------------------- | ------------------------------------------------------------------------------------ |
| Networking feature in simulation | L2 switching: MAC learning, flooding, filtering, aging, VLANs                        |
| Reference (golden) model         | [`sim/l2switch.py`](sim/l2switch.py): simple, readable, obviously correct            |
| Firmware-level code              | [`c/eth_parse.c`](c/eth_parse.c): byte-level parsing, big-endian fields, 802.1Q tags |
| Robust test suites               | Deterministic tests: time is injected, never read from the clock                     |
| CI and regression                | GitHub Actions runs every suite on each PR; `main` only accepts green changes        |
| Portability                      | Python 3.10 and 3.13, and the C code built with both gcc and clang                   |

## Layout

```
switch-sim/
├── sim/l2switch.py          L2 switch reference model (the spec is in the module docstring)
├── tests/test_l2switch.py   pytest suite for the model
├── c/
│   ├── eth_parse.h          the contract: types, error codes, functions
│   ├── eth_parse.c          the implementation
│   ├── test_eth_parse.c     assert-based test suite
│   └── Makefile             -Werror, AddressSanitizer + UBSan
└── .github/workflows/ci.yml
```

## Run locally

```bash
pip install pytest
pytest -v                    # Python suite

make -C c test               # C suite with gcc
make -C c test CC=clang      # C suite with clang
```

## Design decisions

- **Contracts first.** `eth_parse.h` defines the types, error codes and functions of the parser, and the docstring in `sim/l2switch.py` defines the behaviour of the switch, including its edge cases. Tests are written against these contracts, not the implementation, so the implementation can change without rewriting tests.
- **Injected time.** `receive(..., now)` takes the time as an argument. An aging test passes `now=300` instead of sleeping for 300 seconds, so the suite is fast and never flaky.
- **The FDB key is `(vlan, mac)`.** The same MAC address in two VLANs belongs to two separate broadcast domains, so it gets two entries.
- **Warnings are errors.** `-Werror -Wconversion` together with ASan and UBSan turn silent bugs (out-of-bounds reads, signed overflow, implicit narrowing) into red builds.
- **Byte-wise big-endian reads.** `(buf[12] << 8) | buf[13]` is correct on any host and never makes an unaligned load.
- **The CI gate is tested too.** One pull request removes the VLAN ID mask on purpose, to confirm that the suite fails in CI before the fix goes in.

## Roadmap

- [x] Step 1: Ethernet parser and its test suite (C)
- [x] Step 2: L2 switch reference model and its test suite (Python)
- [x] Step 3: branch protection, plus a deliberately broken PR that shows CI catching the bug
- [ ] A scoreboard: feed the same frames to the model and to a second implementation (a DUT) and compare the outputs
- [ ] A backend abstraction, so the same suite can run against another implementation unchanged
