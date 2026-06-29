# FLAME 2.3 Modified (unofficial)

**Русский:** [README.ru.md](README.ru.md)

**This is not an official release.** This repository contains a lightly patched build of [FLAME 2.3](https://flame.ee.ethz.ch/) (Flow-Level Anomaly Modeling Engine) from **ETH Zurich / CSG–TIK**, so it compiles and runs on **Ubuntu 18.04** with GCC 7 and embedded **Python 2.7**.

Original upstream archive: [flame-2.3.tar.gz](https://flame.ee.ethz.ch/flame-2.3.tar.gz)

## Original authors (ETH)

FLAME was developed by Dominik Uebersax, Evelyn Leuenberger, Arno Wagner, and Daniela Brauckhoff. See [CREDITS.txt](CREDITS.txt).

Paper: [Brauckhoff et al., USENIX CSET 2008](https://www.usenix.org/legacy/event/cset08/tech/full_papers/brauckhoff/brauckhoff_html/)

## What this fork changes

Functional behaviour of FLAME is **unchanged** (same 9 programs, same pipelines). Only compatibility fixes and example/test script corrections:

| Area | Change |
|------|--------|
| `src/HashedTable.h` | `static constexpr` for GCC 7+ |
| `src/FlowGenerator.cpp`, `src/FlowModifier.cpp` | Embedded Python 2.7 init (`Py_SetPythonHome`, `PyRun_String`, `__builtins__`) |
| `test/generate.py`, `test/modify.py` | Python 2 indentation; `self.MAX_FLOWS`; preserve flows in `modify.py` |
| `test/inject.sh` | Correct `FlowMerger` argument order; Writer output prefix |
| `test/run_tests.sh`, `test/test2_modify.sh` | Optional offline test suite (new) |

Full list: [PATCHES.txt](PATCHES.txt)

## License

This project remains under the **same licenses as upstream FLAME**: GNU GPL v2 and Modified BSD. See [GPL.txt](GPL.txt), [COPYING.txt](COPYING.txt), [MBSD.txt](MBSD.txt).

You must comply with those licenses when redistributing or modifying this code. This repository does not replace or revoke ETH’s copyright on the original FLAME sources.

## Disclaimer

- **No affiliation** with ETH Zurich, CSG, or the original FLAME maintainers.
- Upstream FLAME is **unmaintained since ~2010**; use at your own risk.
- Patches and documentation in this repo are provided **as-is**, without warranty.
- Maintainer of this fork is an independent contributor; all trademarks belong to their owners.

## Quick start (Ubuntu 18.04)

```bash
sudo apt install build-essential g++ make python2.7 python2.7-dev \
  libboost-all-dev libbz2-dev bzip2

cd FLAME-2.3modified
./configure PYTHON=python2.7 --with-boost-python=boost_python-py27
make -j$(nproc)
sudo make install

export PYTHONHOME=/usr
cd test
bash run_tests.sh   # expect PASS=9 FAIL=0 SKIP=1
```

Detailed guide: [installationFlameMod.adoc](installationFlameMod.adoc)  
Command reference: [manual.adoc](manual.adoc)

## Repository layout

| Path | Purpose |
|------|---------|
| `src/` | C++ sources (9 FLAME binaries) |
| `test/` | Python examples (`generate.py`, `modify.py`) and shell scripts |
| `PATCHES.txt` | Changelog vs upstream ETH 2.3 |
| `INSTALL.txt` | Original ETH install notes |
