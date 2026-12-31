# A Piece of the Pi

L.M. Minier · Anharmonic Labs · Independent Researcher  
31 December 2026 · Preprint

Read [A-Piece-of-the-Pi.pdf](A-Piece-of-the-Pi.pdf) first. This folder is a validation package for the five-page paper. The original investigation was exploratory. No new device measurement or external replication is claimed for this edition.

A-Piece-of-the-Pi-Sources.pdf gives full references, links, and checks for each page. The 26 entries trace to a 64-entry prior-work review and six additional records. See citation-map.csv for the origin of each entry and references.bib for reuse. The paper typesets short references from references.tex. Run "make sources" to compile the separate guide. The standalone LaTeX archive needs two pdfLaTeX passes each on main.tex and sources.tex.

This directory is the GitHub extraction. Only this README and its digest differ from the published ZIP. See the [change log](../CHANGELOG.md).

## Verify the archive before building anything

Extract into an empty directory. From its root, on Linux with Python 3.10 or later and NumPy installed, run

    sha256sum --check SHA256SUMS
    python3 -B validate.py

The second command runs locally and requires neither a GPU nor a network. Use ordinary Python with assertions enabled. An error or a nonzero exit status means verification did not complete. Compare the output to Checks.txt. The editorial replay used Python 3.14.10 and NumPy 2.5.5. The manifest detects file changes within this copy. It cannot authenticate a measurement or establish where it ran.

For typesetting, run "make paper" in a separate working copy. This uses pdfLaTeX twice with shell execution disabled. Install TeX Live with newtx, Latin Modern, TeX Gyre, microtype, amsmath, amsthm, graphicx, xcolor, geometry, booktabs, multicol, fancyhdr and hyperref. The paper includes prebuilt vector artwork. The numerical checks run separately from typesetting. PDF metadata may differ between builds.

## What to check, in order

| Paper | Evidence available | Independent check | Open question |
|---|---|---|---|
| §2 Fig. 2 | Pi-report.json, split.json, steps.csv, pi sources | Recalculate losses and accuracy contrasts from summaries, match timing pairs and compare disjoint article identifiers | New training requires a matching Wikipedia dump and Pi. The report contains aggregate losses. |
| §3 Fig. 3 | hardware.bin, table.bin and validate.py | Enumerate 512 sign matrices × 8 binary inputs, verify 192 inverse maps and factorization, count all local score tables | Offline equality cannot prove device use. The Pi sweep below checks the signed routing. |
| §3 Fig. 4 | intel inputs, starts, reference, captured arrays and logs | Regenerate every trajectory and ternary sweep from the inputs with an independent NumPy implementation | The original rule is a surrogate. These grids do not establish whole-model learning quality. |
| §4 Fig. 5 | by-seed.csv | Pair A, F and E by seed and recompute means, paired ranges and coordinate counts | No raw perf time series or full graph trainer here. A fresh measurement would need both. |
| §4 Compact comparison | compact.csv and weights.csv | Compare the 24 run summaries and seven saved weight comparisons per seed per build | These are comparison counts and deltas. Original tensors are held separately. |\n| §4 Fig. 6 | packing.json, pi-timing.csv, pi/words.cpp | Enumerate the nine-sign products and recompute ratios and comparison sizes | Equality of the historical tensor arrays is reported from the run. The arrays are omitted. |
| §5 CPU timing | cpu-vote.csv | Check activity flags and compare modes 0 and 3 on 95 warm pairs | Other implementation changes contribute to the time difference. |
| §5 Pi language control | ports.csv | Compare joint, fixed and uniform average losses over 4,148 targets | Response-level data for the historical bootstrap are outside this package. |
| §5 Fig. 7 | swaps.csv and swap-receipts.csv | Count paired grades, text-change flags and gains and losses | No regeneration of private prompts or grade verification from source text. |
| §5 Human decisions | service.csv and service-scores.csv | Pair 8 ms and 2 ms pacing within each of six starts and compare full-run scores and package energy | This was a separate selective trainer. A change in pacing alone cannot establish a physical energy limit. |

Data files in the table are under data/ unless otherwise specified. Fig. 1 is a schematic. No performance figures from the two machines are pooled.

## How the investigator directed the experiments

The personal introduction and the ingenuity equation come from L.M. Minier’s own account of [The Power of Broke](https://www.penguinrandomhouse.com/books/252205/the-power-of-broke-by-daymond-john-with-daniel-paisner/). The equation expresses a motivation. It is neither a quotation from the book nor a measured relationship. Minier identifies GPT Astra as the assistant used for board inspection. OpenAI Codex assisted with implementation, analysis and drafting. The following entries paraphrase the project decision log. The D and Q identifiers locate those entries in the investigator’s private record. They are not counts of independent trials.

| Investigator decision | Consequence for the experiment |
|---|---|
| Q02–Q05, 28 Dec. Ask whether the matrix was used and whether the model learned through it. | Check returned numbers on the physical Pi, then compare the trained, reset and refitted matrix under fixed evaluation conditions. |
| D048 and Q06–Q07, 28 Dec. Hold off on the transfer and inspect the laptop arithmetic first. | Specify distinct PiSP and Intel paths. Keep a separate integer check for the actual device outputs. |
| D069 and Q11, 29 Dec. Follow up the proposed backward-path test. | Preserve the local controls, the altered reverse rule and the restoration. |
| Q21–Q27, 30 Dec. Distinguish valid arithmetic from speed, and pursue a reversible comparison alongside the preserved model. | Test the finite maps, disclose prior work, and check state recovery separately from prediction agreement. |
| D105 and D108–D110, 30 Dec. Ask where the state resides, use saved logs first and start the local counters. | Distinguish required storage, measured controller traffic and package energy. |
| D114–D118, 30 Dec. Ask why trials paused and whether scheduling could explain the extra energy. | Keep the mathematical update fixed and run the proposed autonomous measurement with two pacing settings. |
| D123 and Q46, 30 Dec. Ask which results already appeared in the literature. | Trace the 192-gate count to Yang and colleagues and separate the known result from its physical implementation. |
| Later Pi work. Revisit the 32-bit representation and the role of learned choices. | Verify packed arithmetic separately from the fixed-checkpoint comparison of generated answers. |

## Repeat the Intel intervention

Target hardware was an Intel Core i3-1115G4 with Tiger Lake UHD GT2 on Linux, iHD 26.3.5 and Mesa 26.3.3. The trial needs compatible VA-API 17-cube support, Y410 surface sharing, GPU synchronization and accessible per-engine counters. Build requirements include g++, glslangValidator, libva, libva-drm, GBM, EGL, libepoxy and Linux graphics headers.

Use a fresh working copy. Confirm that renderD128 is the intended GPU and that thermal_zone4/temp and BAT0/capacity are the correct sensors for this machine. The original guards depend on those paths. Do not bypass them. A machine without a matching configuration requires an explicit port and separate reporting. The GPU trial does not run when verifying the archive.

    cd intel
    bash build
    bash trial

The trial prints a new session directory. Pass its actual name as the argument in place of SESSION below.

    python3 -B audit.py SESSION

Keep the new logs and outputs. A valid repetition needs positive enhancement and GPU deltas and 1,057 submissions per mode. Baseline and restore must agree with the reference, the full altered rule must match its separate computation and no local history may change. Capture all failures and device versions. The earlier run used a fixed order. A future order-controlled replication should add sham writes and randomize order.

Each little-endian signed int32 input block has 16 groups × 96 steps × 513 signs. Each row holds 27 input signs followed by three sets of six 27-coordinate targets. Each group has nine lanes. Lanes 0–5 propagate errors and 6–8 receive local targets. The first eight groups use the task targets and the remaining eight use control targets. Initial values have shape 16 × 9 × 6 × 3 × 3. The reference has shape 96 × 16 × 9 × 111. Entries are 54 updated states, 54 gradients and three error sums. Each device capture appends 512 × 27 × 3 sweep entries. The signed update subtracts eight times the gradient sign and clips to the interval from −60 to 60. The cut zeros the negative mask bank. See audit.py for the exact rule and train.glsl for routing. The archived logs identify engine activity, without certifying individual operations independently.

The binary history contains signed grid coefficients from this small experiment. The package does not include a complete trained language model. The full-model checkpoint comparison is outside this replay. The binary truth table in data/ uses a different experiment with two-valued inputs, one byte per output word, row-major bit weights and the first coordinate in the low bit. The data/reverse.csv counts are derived from the supplied three-valued experiment.

## Repeat the Pi tests

Use the released source in a fresh directory on a Raspberry Pi 5 with aarch64 Linux, a PiSP back-end driver, matching V4L2 PiSP headers, g++, flock, NumPy and Python. The character experiment used PyTorch 2.7.1+cpu on ARM. ARM manages training and invokes PiSP through the compiled adapter. The adapter requires the pispbe input, output0 and config nodes numbered 28, 31 and 35. Ensure the camera pipeline is free. The runner checks node identities, takes a lock and has no CPU fallback for the device commands.

For only the signed qualification, run from the package root

    bash pi/repeat.sh

Expect two frames, 192 matrices, 3,072 checked triples and 4,608 recovered coordinates. Every magnitude and sign must match. This sweep uses the same fixed matrix as the later Pi map route. It is separate from the learned numerical matrix in the character test.

For the full character experiment, place the original source file named simplewiki-latest-pages-articles-multistream.xml.bz2 in pi/ and run

    bash pi/repeat.sh --train

The raw source was a Simple English Wikipedia XML dump from Wikimedia. The filename is mutable. Match its SHA-256 digest abed6bd476f01290d8d9a85f3baaeac0d3db46aa51f2c6dba7c30bae07a03cbb. A different dump supports a new study with a different split. Do not label that an identical rerun. The source text is excluded. The script checks the exact article list and compressed file hash. Compression version differences can change a file digest. Investigate discrepancies before claiming an identical input. The author-side reconstruction matched both the manifest and the original data.npz digest in Pi-report.json.

The model seed was 20261228. Batch seeds were 241 for training, 43 for development, 1986 for test and 445 for refitting. Each sampled sequence stays in a single article. The model used a straight-through gradient estimate for quantization.

The preparation script cleans and caps articles at 10,000 ASCII characters and takes the first 2,600 distinct eligible articles of length at least 512. The first eight hexadecimal digits of each normalized digest modulo 10 assign 0 to development, 1 to test and the rest to training. Training uses a single sequence of batches with fixed seeds. Preserve the produced report, all metrics including failures and the source digests. A hardware exception or wrong channel invalidates physical qualification. Numerical divergence in training should be reported separately. The archived validation gates are in train.py. A matching arithmetic sweep alone does not imply a successful training intervention.

## Measuring scope and uncertainty

For by-seed.csv use tape in bytes, MiB for read plus write traffic, pkg_J for package energy, compute_ms for dispatch to synchronization, wall_ms for elapsed time and correct out of 192 for scores. The seed is the pairing unit. Report 100 times the ratio of condition means minus 100. Paired ranges use the individual ratios. Counter values include other machine activity. Do not interpret the tape as peak memory or the counter deltas as engine-only energy. A stronger repeat would balance all three run positions, record temperatures and competing work, and retain both raw controller series and synchronized update timestamps. For packing, the signed field, saved nonparameter tensors and runtime have three different denominators. Neither a one-batch timing nor the outcome counts measure population uncertainty.

In the separate pacing experiment, service.csv rows ending at step 200 already cover the whole measured window from step 9 through 200. The step-100 entries are overlapping summaries. Do not average them with step 200. R means 8 ms pacing and P means 2 ms. Both conditions used the same selective reconstruction shader. Starts alternated the order. The analysis weighted the 100 ms energy samples by their fractional overlap with each training window. The package energy counter includes other system activity. This comparison changes pacing within the selective trainer. It does not cancel the separately measured reconstruction cost in Fig. 5.

In Fig. 6, the dot product of two nine-sign heads is 9 minus twice the number of differing bits. Mask to nine bits before counting their XOR. Divide the product by 3 for the scaled score. Six windows tested 994,304 log probabilities and 4,559,052 gradient scalars. The longer 192-update replay initially stopped when the learning-rate calculation used a different evaluation order. After restoring that order the run matched the final model, discrete choices and optimizer state. These are archived comparisons. The public checker enumerates the head products and checks reported counts and size reductions. The 12 timing pairs exclude clipping, optimizer steps and validation.

## What fit into 32 bits

The Intel CPU comparison held 27 signs per word. The warm benchmark covered 96 dependent updates of nine small sign networks. Each round timed eight modes. Following the original eligibility rule, exclude a whole round if the nonzero render and enhancement counter increments disagree with the paths specified in validate.py. Only block b, pair 28 fails. The reported times are the medians across the remaining 95 rounds for the baseline CPU mode 0 and the packed CPU mode 3. This is a whole implementation comparison.

For the separate Intel GPU history, one word held the 27 query signs and a second held the 27 key signs. Multiply the field widths by 12 rounds and 768 nodes. This is layout arithmetic. The saved traffic and package counters in by-seed.csv cover entire runs. In the follow-up compact.csv experiment, S saved operands at reachable sites. I used selective inversion. Compare each with the F history at steps 1, 8, 25, 50, 100, 150 and 200. Zero change in evaluated answers can coincide with changes to learned weights. The two E and F datasets come from separate comparisons.

For the Pi word layout, run "make check-words" with a C++17 compiler. It tests the bundled packing code on the host, including the padding bit and exhaustive masked dot products. It does not call PiSP. See the source guide for the mapping to physical jobs.

## The earlier language control

On a Pi 5, two runs used the same data order (seed 8117) for 300 batches of six. Both fitted four dense matrices. The joint run also adapted the signed choices. Evaluation used 24 responses each from OpenAssistant, EmpatheticDialogues and GSM8K, with correct prefixes and end tokens. The archived paired 95% interval for joint minus fixed loss was [-0.00907, 0.00437] nats per token, using 10,000 response resamples within source, weighted by token counts. Replacing the joint scores with equal attention at evaluation gave a joint minus uniform interval of [0.00331, 0.02002]. The checker verifies the reported mean differences from rounded aggregates. These observations are separate from the later generated-answer comparisons.

## Provenance and stewardship

The published source is [Zenodo version 1.0](https://doi.org/10.5281/zenodo.25840255). Relevant identifiers include Study 07, the Intel reverse-path check, Study 58 follow-up and the Pi signed qualification. The map swaps and packed replay are subsequent local records. The scripts in this distribution use local paths. The Pi signed wrapper loads the locally compiled adapter and records its hash. The Intel audit accepts the bundled capture without duplicating the common inputs and omits a private checkpoint check. The full language model, raw conversations, prompts, login details and text corpora are excluded.

The study has not undergone independent replication or peer review. This paper makes no priority claim for the majority count or reversible networks. The sole named investigator and release steward is L.M. Minier. OpenAI Codex provided technical implementation, suggestions, analysis and drafting under the investigator’s direction. Keep corrections in a new version with a changed manifest and a note identifying affected claims. See the [repository notice](../NOTICE) for licensing and attribution.
