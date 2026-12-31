# Reproducibility report

[A Piece of the Pi, version 1.0](https://doi.org/10.5281/zenodo.25840255) · 31 December 2026

**Offline replay passed.** The supplied numerical output was reproduced from a fresh extraction of the published ZIP. These checks use recorded measurements. No new physical training, PiSP execution, VEBox execution or energy measurement was performed.

## Published files

The three [Zenodo downloads](https://zenodo.org/records/25840255) matched the record’s byte counts and MD5 values. SHA-256 digests also matched the original local files. The ZIP digest below applies to the original download, not a GitHub-generated source archive.

| File | Bytes | SHA-256 |
|---|---:|---|
| [A-Piece-of-the-Pi.pdf](paper/A-Piece-of-the-Pi.pdf) | 458,652 | `caf4604f31b7a4b70d9e7de8399e502e200e7cef6d4961033538312752db8b00` |
| [A-Piece-of-the-Pi-Sources.pdf](references/A-Piece-of-the-Pi-Sources.pdf) | 224,202 | `21f008e48a9c1214ad6594a46d0af18cbf3ceeb1712cff8267fc14d757ba538a` |
| [A-Piece-of-the-Pi-Validation.zip](https://zenodo.org/records/25840255/files/A-Piece-of-the-Pi-Validation.zip?download=1) | 2,191,471 | `5ed8b42a98563135c6044a7bc291469f7569b615f6a5e8a64bca4bd3323f8820` |

## Repeating the checks

Use Linux, Python 3.10 or newer with NumPy, Make and a C++17 compiler. Leave Python assertions enabled. The replay used Linux x86-64, Python 3.14.10, NumPy 2.5.5, GCC 16.2.1 and TeX Live 2026.

From a fresh repository checkout, run the following first.

```sh
sha256sum --check SHA256SUMS
cd validation
```

Alternatively, verify the original ZIP against the table, unpack it into an empty directory and enter the folder containing `validate.py`. Both routes then use the same commands.

```sh
set -eu
sha256sum --check SHA256SUMS
result=$(mktemp)
python3 -B validate.py > "$result"
cmp Checks.txt "$result"
rm "$result"
python3 -B intel/audit.py capture
make check-words
```

The Python checker also invokes the Intel replay. Running it separately exposes the per-condition diagnostics. The repository copy has a documented [README and manifest adjustment](CHANGELOG.md). Use the checksum list supplied with each copy.

## Results from the clean extraction

| Check | Result | Scope |
|---|---|---|
| ZIP and file integrity | Passed for 66 entries and 65 file digests | The manifest excludes itself. |
| Python replay | Output identical to [Checks.txt](validation/Checks.txt) | Checks recorded counts, contrasts, paired summaries and reported totals. |
| Pi character study | 4,991 recorded calls and 245,317,632 checked channels. Trained, reset and refitted accuracy was 50.69%, 22.03% and 50.39%. | Derived from the saved run report. No retraining. |
| Signed maps | 192 reversible maps from 512 candidates and 768 distinct local score tables. All 4,096 Intel bytes matched. | Exhaustive finite comparisons for the supplied domains. |
| Intel capture | The altered rule changed 82/96 propagated and 0/48 local histories. Baseline and restored states, gradients and errors matched the reference. | Fresh integer calculations used the saved inputs and arrays. |
| Training history | 91.71% smaller tape, 19.39% less system traffic and 12.10% more package energy for reconstruction relative to original history. | Six paired starts. System counters include concurrent activity. Raw time series are outside the archive. |
| Compact control | 42/42 identical weight checkpoints for compact storage and 0/42 for selective inversion. | The checker reads comparison counts and deltas. Full weights are outside the archive. |
| Packing | 262,144 nine-bit products and 4,737,042 C++ score entries passed, including padding and round-trip checks. | Host arithmetic only. The 96.30% saving applies to the signed field. Saved tensor storage fell 1.74%. |
| Map swaps and earlier control | Composition 22/77 versus 20/77. The earlier uniform control beat learned attention by 0.01134 nats per token. | The tests use different outcomes. The checker uses saved grades and aggregate losses. |
| Builds | Manuscript and guide reproduced the PDF text and link destinations. The Intel shader and host program compiled. | Compilation and PDF text comparison do not establish device use or byte-identical PDF builds. |

## Rebuilds and physical repetition

Work in a disposable copy. The typesetting targets overwrite the two PDFs there. The [validation guide](validation/README.md) lists dependencies.

```sh
make paper sources
(cd intel && bash build)
```

The [Pi instructions](validation/README.md#repeat-the-pi-tests) identify the required PiSP nodes, software, archived corpus digest, seeds and numerical checks. The [Intel instructions](validation/README.md#repeat-the-intel-intervention) identify the graphics stack, thermal and battery guards, engine counters, capture format and restoration check. Follow those procedures only on matching hardware.

The material supports independent arithmetic checks and partial replay. It does not contain the later language checkpoints, all prompts, the full graph trainer, source corpora or raw counter time series. Accuracy on the supplied questions does not establish generalization. The preprint has not undergone independent physical replication or peer review.
