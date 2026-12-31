# A Piece of the Pi

**Repurposing imaging circuitry for neural computation on Raspberry Pi 5 and Intel Tiger Lake**

[![Zenodo DOI 10.5281/zenodo.25840255](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25840255-164B88)](https://doi.org/10.5281/zenodo.25840255)
[![Preprint version 1.0](https://img.shields.io/badge/Preprint-v1.0-305D72)](https://zenodo.org/records/25840255)
[![Code under Apache 2.0](https://img.shields.io/badge/Code-Apache_2.0-384E58)](LICENSE)
[![Paper and eligible data under CC BY 4.0](https://img.shields.io/badge/Paper_%26_data-CC_BY_4.0-75542D)](LICENSE-DATA.md)

**[Luis M. Minier](https://orcid.org/0009-0006-7321-4167)** · Anharmonic Labs / Independent Researcher

Independent preprint · 31 December 2026 · Version 1.0 · No peer review

[Read the paper](paper/A-Piece-of-the-Pi.pdf) · [Annotated references](references/A-Piece-of-the-Pi-Sources.pdf) · [Reproducibility report](REPRODUCIBILITY.md) · [Experiment files](validation/) · [BibTeX](references/zenodo.bib)

## Abstract

I wanted to know whether a circuit built to correct color could carry part of what a neural network learned. On a Raspberry Pi 5, resetting nine learned coefficients dropped next-character accuracy from 50.69% to 22.03%. Refitting those nine alone brought it back to 50.39%. On Intel, changing a video lookup altered 82 of 96 training histories that relied on propagated errors. All 48 local controls stayed the same. On that laptop, a trainer that reconstructed states reduced system memory traffic per update by 19.39% while increasing package energy by 12.10% relative to the original build.

## Experiments and controls

| Experiment | Intervention | Observed result |
|---|---|---|
| Raspberry Pi 5, Figure 2 | Reset the nine PiSP coefficients, then refit only those coefficients. | Next-character accuracy went from 50.69% to 22.03% and back to 50.39%. The PiSP layer took longer than ARM in all 200 paired steps. |
| Signed maps, Figure 3 | Enumerate 512 signed matrices on eight inputs and check the Pi route. | 192 maps were reversible. The recorded Pi sweep recovered all 4,608 coordinates. The count has precedent in Yang et al., reference 13. |
| Intel Tiger Lake, Figure 4 | Alter the reverse lookup and then restore it. | 82 of 96 propagated histories changed. All 48 local controls held. Restoration reproduced the original bytes. |
| Intel training history, Figure 5 | Compare reconstruction with the original stored history across six starts. | Required history storage fell 91.71% and system DRAM traffic per update fell 19.39%. Package energy rose 12.10%. All 49,766,400 checked integer coordinates matched, while eight answers changed on one seed. |
| Raspberry Pi 5, Figure 6 | Pack query and key signs into six 32-bit words per position. | The field fell from 648 to 24 bytes. Saved nonparameter tensors decreased by 1.74%. The timing comparison used one batch. |
| Raspberry Pi 5, Figure 7 | Restore parent map choices at fixed surrounding weights. | Composition passed 22/77 with the selected maps and 20/77 with the parent maps. Python passed 21/59 in both conditions. In a separate earlier test, uniform attention had lower loss than learned scores. |

The [source guide](references/A-Piece-of-the-Pi-Sources.pdf) connects each page to its references. The [citation map](references/citation-map.csv) records what each source supports.

## Reproduce the offline checks

On Linux with Python 3.10 or newer, NumPy, Make and a C++17 compiler, run from the repository root.

```sh
sha256sum --check SHA256SUMS
cd validation
sha256sum --check SHA256SUMS
python3 -B validate.py
make check-words
```

Compare the Python output with [Checks.txt](validation/Checks.txt). The [report](REPRODUCIBILITY.md) records the clean replay, the original ZIP checksums and how to repeat the tests. Use a fresh copy for builds.

## Hardware and limits

- **Raspberry Pi 5, 8 GB** — ARM packed the inputs and handled training. The PiSP back end applied the configured color matrix. Device runs require aarch64 Linux, compatible V4L2 PiSP nodes and headers, and the software in the [Pi procedure](validation/README.md#repeat-the-pi-tests).
- **Intel Core i3-1115G4, Tiger Lake UHD and VEBox** — the GPU shared Y410 surfaces with VEBox. The [Intel procedure](validation/README.md#repeat-the-intel-intervention) requires a compatible VA-API lookup, GPU synchronization and engine counters.

Offline comparisons use saved arrays and summaries. They cannot establish device execution independently. System counters include other activity. Integer state recovery does not guarantee identical floating-point weights. Some prompts were familiar, and later model checkpoints and prompts are outside the release. Generalization and independent physical replication remain open.

## Authorship and AI assistance

GPT Astra assisted with the board inspection. OpenAI Codex assisted with code, tests, analysis and writing under my direction. Section 5 describes my role and responsibility.

I directed the probes, chose the tests and hardware and asked that we keep the failures and original models. Codex wrote and ran code under my direction, suggested controls and reconstruction, analyzed logs and helped draft the paper and figures. As sole author and steward, I take responsibility for interpretation, corrections and release.

## Citation

Minier, L. (2026). *A Piece of the Pi* (1.0) [Preprint]. Zenodo. [https://doi.org/10.5281/zenodo.25840255](https://doi.org/10.5281/zenodo.25840255)

The [Zenodo citation export](references/zenodo.bib) lists Luis Minier. The paper is signed L.M. Minier. Cite the version DOI above for these results. [All versions](https://doi.org/10.5281/zenodo.25840254) · [Citation metadata](CITATION.cff) · [Change log](CHANGELOG.md)

## Rights

Original software is covered by [Apache 2.0](LICENSE). The manuscript, original figures, documentation and eligible original data are covered by [CC BY 4.0](LICENSE-DATA.md). Third-party terms remain in effect. See [NOTICE](NOTICE).
