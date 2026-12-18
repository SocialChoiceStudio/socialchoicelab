# Owner questions

Design questions raised by review agents. The owner's answers define intended behaviour:
review agents treat an answered question as the contract and report code that disagrees
with it. "Don't know — flag both ways" is a valid answer; the reviewer then reports the
issue without deciding which side is wrong.

Write the answer under each question. Questions are grouped by the first stage that needs
the answer. Source: [stage_01_architecture_map.md](stage_01_architecture_map.md),
"Open questions".

---

## Cross-cutting principles

**Laver & Sergenti as reference, not target.** The project does not aim to replicate Laver
& Sergenti (2012). Where turning a theoretical model into code requires a choice the
theory leaves open, their solution (book and NetLogo code) is a useful reference but not
binding, especially where their code is inconsistent with itself or with the book. Where
our default differs from theirs, provide an opt-in L&S-compatible setting where feasible,
and document the difference. "Compatible" means the same rule, giving statistically
comparable results. It does not mean number-identical runs, because voter representation
and random-number generation differ. (Recorded during Q8.)

---

## Needed before Stage 2 (C++ core)

### Q1. Heart — which concept?
The code cites Laffond, Laslier & Le Breton (1993), which defines the *bipartisan set*. It
also describes the result as the "smallest" set, but it iterates downward from the
uncovered set, which yields the *largest* fixed point. Is Schofield's Heart intended, or a
refinement of the uncovered set? Which citation is correct?
Where: `include/socialchoicelab/geometry/heart.h`.

**Answer:**
**Decision: withdraw.** The current `heart()` / `heart_boundary_2d()` is not Schofield's
Heart. It cites the bipartisan-set paper, says "smallest" but computes the largest fixed
point inside the uncovered set, and for simple majority with an odd number of voters it
always returns the uncovered set unchanged. It should be removed from the C++ core, the
C API and the tests until a correct Schofield Heart is implemented as a separate task.
Reviewers should not review the current Heart code for correctness. Report any remaining
Heart code, C API entries, tests or doc claims as "to be removed." Any future Heart must
follow Schofield's definition, under which the uncovered set is a subset of the Heart
(Feld, Godfrey & Grofman 2014; Miller, "The Spatial Model"), not "Heart ⊆ Uncovered Set."
Note: double-check this against Schofield's own papers (1995, 1996, 1999; not yet in
`references/`) before implementing; the UC ⊆ Heart relation is taken from secondary
sources.

Implies:
- `include/socialchoicelab/geometry/heart.h` should be deleted, along with
  `tests/unit/test_heart.cpp` and the Heart tests at
  `tests/unit/test_geometry_integration.cpp:367–400`.
- `include/scs_api.h:1132–1180` and `src/c_api/scs_api.cpp:2435–2550` (`scs_heart_2d`,
  `scs_heart_boundary_size_2d`, `scs_heart_boundary_2d`) should be removed, along with
  their tests in `test_c_api.cpp`.
- The Heart sections of `geometry_design.md` §13, `c_api_design.md`,
  `Design_Document.md`, `canvas_overlay_schema.md`, the MVP and service-layer docs,
  `service.py:19` and the WHERE_WE_ARE.md Known Issues entry should be removed or marked
  "withdrawn."
- The website is not affected (it doesn't use the Heart).

### Q2. Minkowski at order p ≥ 100
For p ≥ 100, Minkowski distance is replaced by Chebyshev (L∞) to avoid overflow
(`distance_functions.h:28–31, 166–168`). The relative error can reach n^(1/p) − 1
(about 0.7% for n = 2 dimensions at p = 100). Is this an accepted contract? If so, what error
bound is acceptable, and should it be documented to users? (This decides whether failing
test S00-001 is a test bug or a library bug.)

**Answer:**
**Decision: exact Minkowski at every finite p ≥ 1; remove the Chebyshev substitution.**
The p ≥ 100 → Chebyshev cutoff was only ever an overflow guard (initial commit f9bb18c;
consensus plan 4 Item 6). Scaling by the largest weighted term,
d = m·(Σ(|wᵢΔᵢ|/m)^p)^(1/p), removes overflow and underflow at every p, so no cutoff is
needed. Users who want L∞ select `chebyshev`. Reviewers should treat any p-dependent
switch to Chebyshev, and any unscaled `pow(Σ…, 1/p)` that can overflow or underflow for
normal inputs, as a defect. Indifference curves, winsets and distances must use the same
metric at every p. S00-001 is a test bug: the test should compare against exact Minkowski
with a relative tolerance (about 1e-12).

Implies:
- `distance_functions.h:28–31, 165–168` should drop `k_minkowski_chebyshev_cutoff` and
  use scaled Minkowski.
- `winset.h:163–169` should drop the `p >= 100.0` square branch.
- `level_set.h:335–337` (superellipse sampling) should be checked for underflow at very
  large p.
- `test_distance_functions.cpp:275–300` and `test_distance_speed.cpp:47–80, 162–181`
  should be rewritten. Add tests at p = 50, 99, 100 and 1000 with large (about 1e4) and
  small (about 1e-4) coordinate differences.

### Q3. Default tie-break
The C++ default is `kRandom` with a null PRNG, which throws on any tie. Both the R and
Python bindings default to `"smallest_index"`. `aggregation_design.md` says random is the
user default. Which is intended for end users?

**Answer:**
**Decision: `smallest_index` is the default tie-break at every layer.** C++
`*_one_winner`, `borda_ranking`, `rank_by_scores` and `pairwise_ranking` default to
`TieBreak::kSmallestIndex`. The R and Python defaults stay `"smallest_index"`. The C API
keeps requiring an explicit value. Every user-facing docstring/Rd for a function with
`tie_break` must say that ties go to the lowest-index alternative by default, and that
simulations should use `"random"` with a `StreamManager` and stream name to avoid bias
towards earlier-listed alternatives. Reviewers should report any `kRandom` default, or any
doc that calls random the default, as a defect.

Implies:
- `plurality.h:70`, `borda.h:79, 97`, `antiplurality.h:80`, `scoring_rule.h:109` and
  `social_ranking.h:41, 92` should default to `TieBreak::kSmallestIndex`, with their
  `@param` comments updated.
- `aggregation_design.md` §3 (lines 84–87) should say the default is `kSmallestIndex` and
  explain when to use `kRandom`.
- The R (`voting_rules.R`, `social.R`) and Python (`_voting_rules.py`, `_social.py`) docs
  should add the bias warning.

### Q4. Reproducibility scope
Seeds are portable, but `std::*_distribution` and `std::shuffle` produce different
results on different standard libraries (libc++ on macOS vs. libstdc++ on Linux). Must the
same seed give identical results across platforms, or only on the same toolchain?

**Answer:**
**Decision: portable draws now, with a route to full bit-identity later (option 3).** Same
seed, configuration and RNG-algorithm version must give the same random draws on every
platform, as far as achievable without a bundled maths library.

- **What the project does:**
  - Replace `std::*_distribution` and `std::shuffle` (implementation-defined per C++
    [rand.dist.general] and [alg.random.shuffle]) with project-owned algorithms, each
    cited, on top of `mt19937_64`, whose output the standard fixes ([rand.predef]).
  - Route every `log`/`exp`/`cos` call in RNG code through one internal wrapper, so a
    correctly rounded or portable maths library (CORE-MATH or OpenLibm) can be swapped in
    later without changing callers.
  - Give the algorithm set a version constant, recorded with experiment outputs next to
    the seed and library version.
  - Build `libscs_api` with floating-point contraction disabled (see Implies).
- **Guarantee:**
  - Uniform integer, uniform real, bernoulli, discrete and shuffle draws are bit-identical
    across platforms.
  - Normal, gamma and beta draws use fixed algorithms but may differ in the last bit
    across platforms, because system `log`/`exp`/`cos` are not required to round
    correctly.
  - Downstream results (distances, majority comparisons, competition trajectories) are
    identical on the same platform and build. Across platforms they can differ in rare
    cases where a last-bit difference changes a discrete outcome.

**Documentation requirement:** a user-facing reproducibility page, linked from the
`StreamManager` docs in both R and Python, must state in plain language:
- (a) what is guaranteed and what isn't;
- (b) what the project did to make results portable (own algorithms, versioned algorithm
  set, contraction disabled, golden-value tests on macOS and Linux);
- (c) what can still cause differences (last-bit maths-library differences in continuous
  draws, Eigen's explicit FMA on ARM if not disabled, compiler floating-point settings,
  different library versions);
- (d) what users should record to replicate a study (seed, stream names, library version,
  RNG-algorithm version, platform).

Precedents: GROMACS (own normal distribution), Rust `rand_distr` (portability limits for
floating-point distributions), Randompack (Jónasson 2026, arXiv 2605.05099; OpenLibm and
`-ffp-contract=off` for bit-identity), NumPy NEP 19 (no cross-platform promise), WG21
D2059R0 (`std` distributions differ: 53 / 82 / 92 on MSVC / libstdc++ / libc++).

Reviewers should report any use of `std` distributions or `std::shuffle`, any direct
`engine()` use outside `PRNG`, any transcendental call in RNG code that bypasses the
wrapper, any build of `libscs_api` without contraction disabled, and any doc promising
more or less than this.

Implies:
- `include/socialchoicelab/core/rng/prng.h:68–259` should use project-owned, cited
  algorithms.
- `tie_break.h:66`, `borda.h:126`, `social_ranking.h:69`, `profile_generators.h:65–151`,
  `step_policy.h:44–59` and `initialization.h:55–67` should draw only through `PRNG`
  methods.
- Add an RNG algorithm-version constant, exposed through the C API and recorded in
  experiment results.
- Add a cross-platform golden-value test in CI (macOS + Ubuntu): exact match for uniform,
  integer, bernoulli, discrete and shuffle; last-bit tolerance for normal, gamma and beta.
- `docs/architecture/stream_manager_design.md:14` should replace "always" with this
  scoped promise.
- Add the user-facing reproducibility page (none exists today) and link it from the R and
  Python `StreamManager` docs.
- Seeded expected values in existing tests will need regenerating once.
- `CMakeLists.txt` should compile `libscs_api` with floating-point contraction disabled
  (`-ffp-contract=off`) on all platforms; R and Python use the CMake-built library.
  Reasons: identical basic arithmetic across platforms, and exact symmetric ties (review
  scratchpad test, Apple Silicon, clang -O3: with contraction on, a voter at the origin
  was not equidistant from (a, b) and (b, a) in 11% of 100,000 cases, and `x*y − x*y` was
  non-zero in 100%; with it off, 0% for both; no measurable speed cost). Eigen's explicit
  FMA instructions on ARM (`Eigen/src/Core/arch/NEON/PacketMath.h`, `vfmaq_f64` under
  `__ARM_FEATURE_FMA`) are not controlled by this flag. Either disable Eigen
  vectorisation, or list this as a remaining cross-platform difference on the
  reproducibility page. Add a regression test for the symmetric-tie case.

### Q5. Winset "empty"
The header says the winset is empty if and only if a Condorcet winner exists, but the
winset is built from sampled polygons (`num_samples`). Should "empty" mean exactly empty,
or empty at the sampling resolution? Are the sampled polygons meant to be inscribed or
circumscribed?

**Answer:**
**Decision: winset emptiness is decided exactly; polygons are for drawing and area only.**
`is_empty` on a winset returned by `winset_2d`, and `core_2d`, must use an exact test at
the status quo, not the emptiness of the sampled polygon set.

- **The test.** For Euclidean simple majority, use the median-line condition: a point is a
  majority winner iff every median line passes through it (Feld & Grofman 1987, AJPS
  31(4), Theorem 8, p. 720, citing Davis, DeGroot & Hinich 1972 and McKelvey & Wendell
  1976). Equivalently, no line through the status quo has ≥ k ideal points strictly on one
  side. Evaluate it with exact predicates.
- **Extensions.** k-majority, weighted Euclidean and Minkowski 1 < p < ∞ are the review
  agent's own derivation (preferred-to sets are strictly convex with the status quo on
  their boundary), not from a source. They must be proved or checked against a source
  before being relied on. Until then, those cases are labelled "approximate" in the API
  docs.
- **Manhattan and Chebyshev** keep the polygon test, which is already exact for them
  (4-vertex regions).
- **Background facts.** Sampled polygons are inscribed (vertices on the indifference
  curve), so the computed winset is a subset of the true one: "non-empty" from polygons
  is always reliable, while "empty" can be false. Measured with the Python binding: five
  Plott-symmetric voters with one voter rotated by δ (true winset non-empty) were reported
  empty at δ = 0.03 with 64 samples, at δ = 0.01 with 256, and at δ = 0.003 with 1,024.
  Emptiness after winset boolean operations stays polygon-level and must be documented as
  approximate.
- **For reviewers.** Report any "empty iff Condorcet winner" claim that rests on polygon
  emptiness, and any Condorcet/core decision made from `winset_is_empty` on sampled
  polygons.

Implies:
- Add an exact core function (for example `is_majority_winner_2d(sq, voters, cfg, k)`),
  plus a C API wrapper, R/Python bindings and tests. Tests must include the near-Plott
  δ cases (0.03, 0.01, 0.003 rad, which must be non-empty) and exact symmetry (empty).
- `include/socialchoicelab/geometry/winset.h:196–198` (`winset_is_empty`) and
  `winset.h:252–254` (the "Empty iff" doc) should use or point to the exact test.
- `src/c_api/scs_api.cpp:1491` (`scs_winset_is_empty`) should report the exact result for
  `winset_2d` handles and document the boolean-op case as approximate.
- `include/socialchoicelab/geometry/core.h:165` should use the exact test instead of
  `winset_is_empty(winset_2d(...))`.
- `docs/architecture/geometry_design.md` §7 and §11 and `c_api_design.md:271` should be
  updated to match.
- Possible follow-up: Theorem 8 says the majority winner, if one exists, is at a voter's
  ideal point. If the paper's assumptions (for example odd n) hold for our setting,
  `core_2d` could test every voter ideal and become exact instead of heuristic. Check the
  assumptions before relying on this.
- Website: not affected (it doesn't use winsets).

### Q6. Weighted winset approximation
Weighted winsets expand each voter into copies, rounding weights to multiples of
min_weight/100. The expansion grows with the weight ratio × `weight_scale`. Is this an
accepted approximation, and what expansion size is acceptable?

**Answer:**
**Decision: weighted winsets use the weights exactly; no rounding or voter copying. The
default quota is more than half the total weight.**

- **Rule.** A point is in the weighted winset iff the voters (parties) who strictly prefer
  it to the status quo hold:
  - more than half the total weight (default, matching `winset_2d`'s ⌊n/2⌋+1); or
  - at least threshold × total weight, when the caller passes an explicit threshold in
    (0, 1].
- **Exact sums.** Comparing weight sums with the quota must not depend on rounding or
  summation order; for example, use exact rational arithmetic.
- **Algorithm.** Compute the region from coalitions of the original voters, not copies.
  Either:
  - extend the petal method to minimal winning coalitions (cost grows as 2ⁿ; fine for
    the typical handful of parties), or
  - overlay all preferred-to regions and sum the weights on each face.

  Above a documented size limit, fail with a clear end-user error rather than run
  indefinitely.
- **Background.** The current copying approach (`winset.h:509–580`) is not exact and is
  not usable for real inputs (measured with the Python binding):
  - Weights 1 / 1.37 / 2.5 / 3.1 / 4.9 expand to 1,287 copies and did not finish in
    120 s (an earlier run went 35 minutes).
  - Weights 1 / 1 / 2.004 put a losing coalition (2.0 of 4.004) inside the winset.
  - With equal weights, exactly half the weight counts as winning, unlike `winset_2d`.
  - Real legislatures are affected too: seat counts 206 / 197 / 152 / 118 / 92 / 39 / 28
    would expand to 2,972 copies, while an exact method checks only 2⁷ = 128 coalitions.
- **For reviewers.** Report any rounding of weights, voter-copying, "exact proportional
  representation" claims, or a default that lets exactly half the weight win.

Implies:
- `include/socialchoicelab/geometry/winset.h:474–580` should be replaced with an exact
  coalition-based method, a size limit, and no `int` weight arithmetic (lines 550–554
  can overflow).
- The default threshold in C++ (`winset.h:512`), the C API (`scs_weighted_winset_2d`,
  `scs_api.h:711`), Python (`_winset.py:321`, `threshold=0.5`) and R (`winset.R`
  `weighted_winset_2d`) should mean "more than half." For example, use a sentinel such as
  −1 / `"simple"`, mirroring `k = -1`, and document explicit thresholds as "at least".
- Remove `weight_scale`.
- `docs/architecture/geometry_design.md:248–252` and `:500` should drop "exact
  proportional representation" and describe the new method.
- Tests: the 1 / 1 / 2.004 near-quota case (point preferred by the two weight-1 voters
  must be outside); equal-weight even split (must match `winset_2d`); decimal vote-share
  weights for 6–7 parties finishing in under 1 s; the size-limit error.
- Website: not affected.

### Q7. Voronoi with coincident candidates
When two candidates are at the same point (common when competitors converge), the
bisector is degenerate and their cells overlap instead of splitting. What output is
expected — shared cell, error, or something else?

**Answer:**
**Decision: ties between equally close competitors are broken at random, per voter, from
a named stream (option 3).** A voter equidistant from two or more competitors (in
practice, competitors at the same position) supports one of them chosen uniformly at
random. The Predator's choice among equally large targets is also uniform at random.
Draws happen only when a tie occurs, so tie-free runs are unchanged. Vote totals stay
whole numbers.

- **Basis:**
  - It is consistent with Laver & Sergenti (2012). In all six chapter models (Ch5–Ch10 NetLogo
    files, local copies in `references/social_choice/electoral_competition/LaverNetLogo/`),
    `update-support` assigns each voter cell via `min-one-of parties [distance myself]`
    (Ch5 l.151, Ch6 l.168, Ch7 l.278, Ch8 l.281, Ch10 l.198; Ch9 l.290–291 uses
    `max-one-of` on valence-weighted utility). Predators pick targets via `max-one-of` /
    `min-one-of` (Ch10 l.176; Ch7–9 l.225/228/235). The NetLogo 4.1 dictionary says these
    report "one random agent" on a tie.
  - It matches the analytical literature's canonical assumption: indifferent voters
    randomize with equal probability (Duggan 2005, "A Survey of Equilibrium Analysis in
    Spatial Models of Elections", pp. 6, 11; Patty, Snyder & Ting 2008, "Two's Company,
    Three's an Equilibrium", p. 14 and fn. 18). Duggan & Jackson (2005) also require
    indifferent voters to treat candidates symmetrically (Duggan survey p. 11, fn. 3),
    which the current lowest-index rule violates.
  - Fowler & Laver (2008, JCR, p. 76) describe co-located "parasite" parties as "on
    average splitting the host's support down the middle."
  - Option 1 (equal fractional split) is the expected value of this rule and may be added
    later as an optional mode.
- **Measured motivation** (review scratchpad, Python binding, 1,000 voters N(0,1) in 2D,
  200 rounds, 20 seeds). With random starts, exact coincidence never occurred. With two
  competitors started at the same point, the higher-index one got zero votes in every
  coincident round. Two predators stayed locked together for all 4,000 rounds, with one
  at zero votes throughout.
- **Documentation requirement:**
  - `competition_design.md` gets a section "Ties between equally close competitors"
    stating the rule, the Laver–Sergenti code citations (file, procedure, line), the
    NetLogo tie semantics, the analytical sources above, and the difference from Laver's
    implementation: per voter rather than per grid cell, and from our named streams rather
    than NetLogo's global generator, so it's the same rule but not number-identical runs.
  - The R and Python `competition_run` docs state that a `StreamManager` is required and
    name the tie streams.
  - The Voronoi docs describe the shared cell.
- **Out of scope:** the general aggregation profile builder (`build_spatial_profile`,
  ties by index) is unchanged.
- **For reviewers.** Report lowest-index tie-breaking anywhere in competition voter
  assignment or Predator targeting, overlapping duplicate Voronoi cells, or a competition
  run that can proceed without a `StreamManager`.

Implies:
- `include/socialchoicelab/competition/election_feedback.h:84–97` should break distance
  ties uniformly at random via a new named stream (e.g. `competition_voter_ties`), not by
  sorting on (distance, index).
- `include/socialchoicelab/competition/adaptation.h:87–105` (`leader_index`) should break
  ties for largest uniformly at random via a named stream (e.g.
  `competition_adaptation_predator`).
- `include/socialchoicelab/geometry/voronoi_2d.h:48–63` should detect co-located sites and
  return one shared cell, marked as shared in the C API output (`c_api_design.md` §C2.8).
  The R/Python overlays should draw it once, labelled shared.
- `scs_competition_run` and `competition_run` in R/Python should require a
  `StreamManager`, with a clear end-user error.
- `docs/architecture/competition_design.md:175–178` (tie rule) and its stream map, plus
  `include/socialchoicelab/competition/experiment_runner.h:85–91` (allowlist), should add
  the new streams.
- **Website:** `socialchoicestudiowebsite/backend/app/simulation.py:14–18` registers an
  explicit stream list and must add the new streams.
- Add `references/REFERENCE_INDEX.md` entries for the Laver–Sergenti NetLogo models,
  Duggan (2005 survey) and Duggan & Jackson (2005).
- Tests:
  - Two co-located stickers split support roughly equally across seeds, and identically
    for a fixed seed.
  - Predator tie for largest.
  - Voronoi shared cell.
  - A tie-free run is bit-identical before and after the change.
  - The missing-`StreamManager` error.

### Q8. `hunter_sticker` strategy
This competition strategy exists in code but not in the design docs. What is its published
source (if any)? Should it be added to `competition_design.md`?

**Answer:**
**Decision: replace `hunter_sticker` with a general satisficing setting; Predator target
becomes an option.** Designed from first principles under the cross-cutting principle;
Laver & Sergenti (2012) used as a reference. No published source for `hunter_sticker`
was found; in Laver (2005, pp. 16, 18) and Fowler & Laver (2008, p. 6) "Hunter-Sticker"
means competition between Hunters and Stickers, not a hybrid rule.

- **Satisficing is a per-competitor setting, not a strategy kind.** Each competitor has a
  comfort metric (`none` by default, `vote_share` or `seat_share`) and a threshold κ.
  When the metric is at or above κ, the competitor does nothing that round; otherwise it
  applies its strategy.
  - R/Python accept a single value (model-wide treatment) or a vector (per competitor).
  - L&S's satisficing rule ("κ-satisficing-R: If the value of the output metric K < κ, do
    R; else do nothing", ch. 7, p. 137) is `vote_share` with κ. Their Ch7 code mixes κ
    values across parties (per-party `comfort-kappa`, l.35, l.428).
  - The old `hunter_sticker` is `seat_share` with κ = 1/seat_count, since a competitor
    holds a seat iff its seat share ≥ 1/S.
- **Satisficing is allowed for every strategy.** L&S consider satisficing Sticker and
  Aggregator meaningless ("Aggregator is not designed to increase party vote share",
  p. 137). We allow it for flexibility and document their objection. For Sticker it has
  no effect.
- **A satisfied competitor keeps everything:** position, heading and strategy memory.
- **When a satisficing Hunter resumes,** it judges its last actual move by comparing
  current support with its support just before that move, not with last round's support.
  This follows from the definitions (Hunter: "if the last move increased support…",
  p. 138, plus "do nothing"), and it matches the L&S code (`sat-hunt` → `hunt`/`stick`;
  `old-size` set only inside `hunt`, Ch7 l.208–219). So no compatibility switch is
  needed.
- **Predator target is an option:** `largest` (Laver 2005; L&S ch. 3, p. 29; current
  behaviour) or `nearest_larger` ("the closest of the set of parties with more support
  than you", L&S ch. 7, p. 135). The default is **not decided: flag both ways**.
- **For reviewers.** Report any strategy kind that duplicates another with a stopping
  rule, any loss of heading or Hunter memory while a competitor stands still, and
  satisficing documented without the L&S citation and the Aggregator objection.

Implies:
- Remove `kHunterSticker` / `"hunter_sticker"`: `competition_types.h:20`,
  `scs_api.h:1234`, `strategy_registry.h:164–200`, `r/R/competition.R:278`,
  `python/src/socialchoicelab/_competition.py:30, 389`, and the tests at
  `r/tests/testthat/test_competition.R:115–170` and `python/tests/test_competition.py:115ff`
  (rewrite them as `seat_share` κ = 1/S tests).
- Add per-competitor comfort metric and κ to the C++ competitor config, the C API
  (per-competitor arrays, like `strategy_kinds`) and both bindings.
- `include/socialchoicelab/competition/motion.h` (`updated.heading =
  motion.applied_heading`) should not zero the stored heading when a competitor stands
  still.
- The Hunter (`strategy_registry.h:86–140`) should keep its own "support before my last
  move" instead of using `previous_round_metrics`.
- Add a Predator target option at `strategy_registry.h:157–162` / `adaptation.h:87–105`,
  with the default pending.
- `docs/architecture/competition_design.md` should document satisficing (L&S ch. 7
  definition, our generalisation, the Aggregator objection), the heading and memory rule,
  and the Predator variants with citations.
- Website: not affected (`socialchoicestudiowebsite/backend/app/models.py:10` allows only
  sticker, hunter, aggregator and predator). Exposing satisficing there later would be a
  website change.
- Tests:
  - A satisficing Hunter stands still while share ≥ κ.
  - `seat_share` with κ = 1/S reproduces the old `hunter_sticker` behaviour.
  - Heading is preserved across a pause.
  - The wake-up comparison uses support from before the last move.
  - Both Predator targets.

### Q9. Thread safety
Docs claim the geometry functions are thread-safe. Is thread safety a requirement (e.g.
for parallel experiment runs or the website), and has it been checked under CGAL EPEC?

**Answer:**
**Decision: thread safety is a requirement, scoped to separate objects (option 1).**
Library functions may be called concurrently from multiple threads as long as each thread
uses its own objects. No handle (`SCS_Winset`, `SCS_Profile`, `SCS_StreamManager`,
`SCS_CompetitionTrace`, `SCS_CompetitionExperiment`, and their R/Python wrappers) may be
used from two threads at the same time, **including read-only calls**. Error buffers are
per call and are never shared.

- **Why reads are included.** CGAL's rule is that different objects may be used in
  different threads, but "it is not safe to access the same object from different threads
  at the same time, unless otherwise specified" (CGAL 6.1 manual, Preliminaries).
  Measured: CGAL's read-only `polygons_with_holes()` writes "visited" flags on arrangement
  faces (`Gps_face_base::set_visited`, `Gps_default_dcel.h:101`, reached from
  `winset_contains`, `winset.h:209`).
- **Evidence** (review scratchpad, ThreadSanitizer build of `scs_api.cpp`, 8 threads,
  macOS arm64, clang, CGAL 6.1.1 with `CGAL_HAS_THREADS` defined):
  - Separate objects per thread (`winset_2d`, convex hull, Voronoi, Yolk, and a
    competition run with a per-thread `StreamManager`): **0 data races**.
  - Concurrent reads of one shared winset (`contains_point`, `bbox`): **46 data races**.
  - These results are evidence, not proof: one platform, small workloads, and GMP/MPFR
    not instrumented.
- **Why it matters.** Python calls run truly in parallel on threads: cffi releases the GIL
  (measured: two threads gave a 2.00× speed-up on `winset_2d`). Users may parallelise
  sweeps with thread pools, and a future parallel experiment runner would rely on this
  contract.
- **For reviewers.** Report any new global or static mutable state (function-local
  `static const` initialised once, such as `StrategyRegistry::built_in()`, is fine), any
  API that shares mutable state between handles, and any doc that calls handle reads
  thread-safe.

Implies:
- `docs/architecture/c_api_design.md:594–603` (§C0.5) should state the scoped rule above,
  including "no shared handles, even for reads." Lines 96–110 should be reconciled with
  it: the "lazy caches" caveat is now confirmed for winsets.
- The R and Python docs for `Winset`, `Profile`, `StreamManager`, `CompetitionTrace` and
  `CompetitionExperiment` should carry the same one-thread-at-a-time warning.
- Add a ThreadSanitizer stress test to CI: concurrent calls on separate objects must
  report zero races.
- For Stage 8 / Q15, not a library change: the website runs simulations in FastAPI's
  thread pool (up to 40 threads by default, per AnyIO docs). It has no per-request
  timeout, and requests may ask for up to 5,000 voters, 500 rounds and 12 competitors
  (`socialchoicestudiowebsite/backend/app/models.py:34, 64, 85`). That's fine for its
  current local single-user use. For hosted use, consider fixed-size worker processes or a
  job queue (FastAPI docs point heavy computation to multi-process tools such as Celery).

---

## Needed before Stage 3 (C API)

### Q10. Competition bounds
The C API silently sets the competition space to the bounding box of competitors and
voters ± 1.0 in absolute units (`scs_api.cpp:4083–4103`). R and Python cannot set bounds.
Is this intended? Should the bindings expose bounds?

Stage 2 adds: bounds change results, because parties that hit the edge are stopped or
bounced. The ± 1.0 margin is in absolute units, so it is negligible on a 0–1000 scale but
100× the data range on a 0–0.01 scale. The same code is duplicated at
`scs_api.cpp:4378–4396`.

**Answer:**
**Decision: bounds are optional; when omitted, they are inferred with a margin relative
to the data's range, and the bounds used are recorded in the results (option 2).**

- **Explicit bounds.** The bounds define the issue space, shared by voters and
  competitors. The C API and the R/Python engine configs accept a lower and upper bound
  for each dimension, used as given. A voter or starting competitor outside them is
  rejected with an end-user error.
- **Default when omitted.** The smallest axis-aligned box holding the starting competitors
  and the voters, widened on each side by 10% of its range in that dimension. If a
  dimension has zero range, its margin is 10% of the largest range in any dimension. If
  every dimension has zero range, the call fails with an end-user error asking for
  explicit bounds. No margin is in absolute units.
- **Recorded.** The bounds actually used are stored with the trace and the experiment and
  can be read from the C API, R and Python, so a study can report and reproduce them.
- **Background.** Today the C API has no bounds input. It always uses the bounding box of
  competitors and voters ± 1.0 in absolute units (`scs_api.cpp:4165–4186`, duplicated at
  `4460–4479`; the line numbers in the question are out of date). That margin is
  negligible on a 0–1000 scale and 100× the data range on a 0–0.01 scale, moves with any
  outlying voter, and is never reported. The C++ core already takes explicit bounds
  (`competition_types.h:46`, `engine.h:41`). The website's user-set box
  (`models.py:17–21`) is used only to place voters. For reference, Laver & Sergenti use a
  fixed space set in the model (Ch5: −35 to 35 on each axis), not one inferred from data.
- **For reviewers.** Report any absolute-unit margin, bounds inference duplicated rather
  than shared, a competition entry point that cannot take explicit bounds, a run that
  accepts voters or starting competitors outside explicit bounds, a run whose bounds
  cannot be read back, and docs that don't state the default.

Implies:
- `include/scs_api.h:1286–1294` (`SCS_CompetitionEngineConfig`) should accept optional
  per-dimension bounds.
- `src/c_api/scs_api.cpp:4165–4186` and `4460–4479` should be replaced by one shared
  helper that uses explicit bounds when given and the relative-margin rule otherwise.
- `CompetitionTrace` (`engine.h:25–38`) and the experiment result should store the bounds
  used, with a C API accessor (e.g. `scs_competition_trace_bounds`).
- R `make_competition_engine_config` (`r/R/utils.R:188–234`) and Python
  `CompetitionEngineConfig` (`_competition.py:96`) gain a `bounds` argument (default:
  inferred); `CompetitionTrace` in both exposes the bounds used.
- `docs/architecture/competition_design.md` (§ Motion policy decisions, lines 159–168)
  should document bounds and the default. `c_api_design.md` has no competition section
  today; document the rule in the `scs_api.h` comments.
- **Website:** `socialchoicestudiowebsite/backend/app/simulation.py:135–160` should pass
  `request.bounds` to the engine, so the box the user sets is the box competitors are held
  to.
- Tests:
  - Explicit bounds are used as given.
  - Scale invariance: multiplying positions, voters and step sizes by 1e-3 or 1e3 gives
    the same trajectory, rescaled, within a relative tolerance.
  - The zero-range-dimension fallback, and the all-zero-range error.
  - The error for a voter or starting competitor outside explicit bounds.
  - The bounds used can be read back from C API, R and Python, with identical values.

### Q11. Version numbers
CMake says 0.1.0, `SCS_API_VERSION` says 0.2.0, and the packages are 0.3.0. Which is
authoritative? Should the C API version track the package version?

**Answer:**
**Decision: one version number for the whole project (option 1). The current number is
0.3.0.**

- **One source.** The version is set once, in `CMakeLists.txt` (`project(... VERSION ...)`).
  The C API version (`SCS_API_VERSION_*`), `r/DESCRIPTION`, `python/pyproject.toml` and
  Python's `__version__` must equal it. `scripts/check-all.sh` fails if any copy differs.
- **Meaning.** `scs_version()` in R and Python, the package versions and the git tag all
  report the same number. This is the "library version" users record with results (Q4).
  The C API number therefore goes up when only R or Python changed; before the project
  opens, nothing depends on the C API version signalling C-level changes alone.
- **Load check.** When R or Python loads `libscs_api`, it compares `scs_api_version()`
  with its own package version and, if they differ, fails with an end-user error naming
  both versions and saying to rebuild the library or point `SCS_LIB_PATH` at a matching
  build.
- **Background.** Today CMake says 0.1.0 (read by nothing), the C API 0.2.0 (returned by
  `scs_version()`), and R, Python and `__version__` 0.3.0. The tags (`v0.2.0`, `v0.3.0`)
  and `CHANGELOG.md` agree with 0.3.0. The numbers already disagreed at the `v0.3.0` tag
  (CMake 0.1.0, C API 0.2.0, R 0.2.0), and the competition C API, "declared stable at
  v0.3.0" (`c_api_design.md:44–49`), was added without the minor bump the policy at
  `c_api_design.md:37–42` requires. Nothing checks that the copies match.
- **Later.** Whether outside C users need a separate C API version is to be revisited
  when the project opens, with Q12.
- **For reviewers.** Report any version copy that differs from `CMakeLists.txt`, any code
  or doc that treats the C API version as independent of the project version, and
  experiment outputs that record any other version.

Implies:
- `CMakeLists.txt:2` should say 0.3.0, and `include/scs_api.h:29–31` should say 0.3.0.
- `scripts/check-all.sh` should compare all five copies and fail on a mismatch.
- R and Python should add the load-time version check, with a test for the mismatch
  error.
- `docs/architecture/c_api_design.md:37–42` should say the C API version is the project
  version. Lines 44–49 (stability declarations) and 620–625 (soname, "matching source and
  header versions is the contract") should be reconciled with this answer and Q12.
- Website: not affected (it doesn't read any version).

### Q12. Deprecation language
`c_api_design.md` describes a deprecation period for API changes. Does that apply before
the project opens, given the no-backward-compatibility rule?

**Answer:**
**Decision: no. Until the project opens to outside developers, the no-backward-
compatibility rule applies to the C API; the stability and deprecation language takes
effect only when it opens (option 1).**

- **Until opening.** Breaking C API changes (removed functions, changed signatures,
  changed struct layouts, changed meanings) go in directly, with no deprecation period and
  no parallel old function. R, Python and the website are updated in the same change, so
  nothing outside the project breaks.
- **From opening.** The stability section of `c_api_design.md` (lines 629–642), its
  stability declarations (lines 44–49) and the pre-1.0 gate in `MILESTONE_GATES.md:96`
  take effect.
- **Background.** The stability section promises additive-only changes, no signature or
  struct-layout changes, and a deprecation period otherwise. Applied now, it would
  conflict with Q1 (remove the Heart functions), Q6 (new weighted-winset threshold
  meaning), Q8 (remove `hunter_sticker`) and Q10 (new `SCS_CompetitionEngineConfig`
  layout). Nothing outside the project calls the C API; the website goes through the
  Python package. The rule (`.cursor/rules/No-Backward-Compat-Until-Open.mdc:19`) says
  that after opening it is superseded by "the deprecation policy in `milestone_gates.md`
  (First binding / 1.0) and ROADMAP.md (Documentation and citation standards)", but
  neither has one: there is no "First binding" section, and the ROADMAP section is about
  citations. The only deprecation policy is the one in `c_api_design.md`.
- **For reviewers.** Do not report a breaking C API change as a defect for lacking a
  deprecation period, a parallel old function or a CHANGELOG breaking-change entry. Do
  report old code kept only for compatibility, a breaking change not carried through to
  R, Python and the website in the same change, and docs that present the stability
  promise as already in force.

Implies:
- `docs/architecture/c_api_design.md:629–642` and `:44–49` should say they take effect
  when the project opens, and that until then the no-backward-compatibility rule applies.
- `docs/status/MILESTONE_GATES.md:96` should say the same. Its heading "First public
  release" (line 87) doesn't match the project's closed status.
- `c_api_design.md:620–625`: an explicit `SOVERSION` is a post-opening task; until then,
  Q11's load-time version check is the contract.
- Before opening, write the post-opening deprecation policy (the `c_api_design.md`
  section is a starting draft) and fix the pointers at
  `.cursor/rules/No-Backward-Compat-Until-Open.mdc:19`, which name a section and a policy
  that don't exist.
- Website: not affected.

---

## Needed before Stages 5–7 (bindings, parity, plotting)

### Q13. Visualization "renderers only" exceptions
The rule is that plotting layers only render what the core computes. Exceptions found:
R/Python draw Euclidean indifference circles themselves when no distance config is given;
the JS competition stats panel computes Euclidean distances regardless of metric; the JS
utility surface computes contours with marching squares. Are any of these acceptable?

**Answer:**
**Decision: no exceptions; the plotting layers only render (option b).** Every distance,
indifference curve or other shape that depends on the distance/loss configuration is
computed by the C++ core and reaches R, Python and JS ready to draw
(`Design_Document.md:157, 166–170`).

- **Indifference curves and preferred-to regions.** When no `dist_config` is given,
  `layer_ic` and `layer_preferred_regions` use the core's Euclidean default through
  `ic_polygon_2d`, as `layer_winset` already does. The local circle code is removed.
- **Competition stats panel.** R/Python compute the per-frame "Centroid dist." and
  "Median dist." averages (all competitors, seat holders) with the core, under the trace's
  own `dist_config`, and put them in the payload. JS only displays them. This covers the 1D
  panel too, which today uses |Δ| and ignores the weight.
- **Utility-surface rings.** R/Python get each ring from `level_set_polygon_2d` at the
  payload's `level_values`. JS draws the rings and clips them to the plot box. Marching
  squares is removed.
- **What JS may still compute:** coordinate transforms, clipping to the plot box, zoom/pan,
  trails, KDE heatmaps from raw voter positions, and measurements of a polygon it was given
  that don't depend on the metric (winset area by the shoelace formula).
- **Background.** The rule was added on 2026-03-11 (`cae5cd9`).
  - The local circle predates it (`69885c0`, 2026-03-08). It was kept "unchanged" as a
    "fast Euclidean circle path" when non-Euclidean support was added (`ba2bd26`).
  - The stats panel (`afe15fb`, 2026-03-14) and the marching-squares rings (`3d5d8d2`,
    2026-04-06) came later. Competition runs already accepted a `dist_cfg` then, so the
    panel has been wrong for non-Euclidean or weighted runs since it was added.
  - The rule exists only in the design doc and no `.cursor/rules` file. That is the likely
    reason later sessions missed it (inference, not checked against session transcripts).
- **Performance** (review scratchpad, Python binding, macOS arm64, best of 3; R not
  timed):
  - Core indifference curves: 5.7 vs 5.3 ms for 1,000 voters, and 57 vs 54 ms for 10,000.
    They match the local circle to 2×10⁻¹⁶.
  - Stats distances for 12 competitors × 501 frames × 2 points: 34 ms. A competition run of
    that size with 5,000 voters takes about 1,000 ms.
  - Five core level sets: 0.03 ms, against 16 ms for the existing 60×60 grid. For Manhattan
    and Chebyshev, the core returns the exact 4-corner curve, where marching squares rounds
    the corners.
  - No feature depends on computing these in JS: zoom and the overlay toggles don't change
    the inputs, and the ring levels are fixed in the payload.
- **For reviewers.** Report any distance, indifference curve, level set, cutline, Voronoi
  cell, winset or other metric-dependent quantity computed in R, Python or JS instead of the
  core; any "fast path", "heuristic" or Euclidean special case in plotting code; and any
  stats or labels shown under a metric other than the run's.

Implies:
- Add a rules file (e.g. `.cursor/rules/Visualization-Renderers-Only.mdc`,
  `alwaysApply: true`) stating the rule and the allowed JS computations above, and import
  it in `socialchoicelab/CLAUDE.md`, so every session loads it.
- `python/src/socialchoicelab/plots.py:1307–1309, 1366–1368` and
  `r/R/spatial_voting_canvas.R:261–263, 324–325` should drop the local circle.
  `plots.py:86` (`_circle_pts`) and R's `.circle_pts` should be removed if nothing else
  uses them.
- `animate_competition_canvas` (`plots.py:730`, `r/R/competition_canvas.R:415`) should
  add per-frame distance stats to the payload, computed with the trace's `dist_config`.
  `competition_canvas.js:2318–2323` (`stDist`) and `:1955–1973` (1D) should read them
  instead of computing.
- `plot_utility_surface` (`plots.py:1655`, `r/R/functions.R:432`) should add ring polygons
  from `level_set_polygon_2d`. `utility_surface_canvas.js:147–200` should draw them,
  clipped to the plot box, instead of running marching squares. Check by eye that the rings
  sit on the surface mesh.
- `docs/development/visualization_design.md:107–108` ("historical Euclidean circle
  construction") and `ROADMAP.md:122` ("marching-squares contours") should be updated.
- **Website:** it serves the library's `competition_canvas.js` (`main.py:43–59`) but builds
  its own payload (`socialchoicestudiowebsite/backend/app/simulation.py:63`,
  `_build_canvas_payload`). That builder must add the new stats fields, or the panel will be
  empty there.
- Tests (R and Python, identical results):
  - `layer_ic` / `layer_preferred_regions` without `dist_config` give the same polygons as
    with an explicit Euclidean config.
  - The payload stats equal core `calculate_distance` values for a Manhattan and a weighted
    trace, in 2D and 1D.
  - Utility-surface rings for Manhattan have exactly 4 corners and equal
    `level_set_polygon_2d`.

### Q14. Yolk and Heart in the bindings
`scs_yolk_2d` and the three Heart functions are in the C API but not bound in Python (and
not exposed in R). Should they stay unbound until replaced? Should `layer_yolk` (which
takes a user-supplied centre and radius) stay?

**Answer:**
**Decision: the Yolk stays unbound in R and Python until its solver is replaced, and
`layer_yolk` is removed until then (option b). The Heart is never bound in its current
form.**

- **Heart.** Q1 withdraws the Heart and removes the three `scs_heart_*` functions from the
  C API, so there is nothing to bind.
- **Yolk binding.** `yolk_2d` is added to R and Python only when all three conditions hold:
  - the solver is replaced (S02b-002);
  - Q22 (even number of voters, supermajority) and Q23 (Yolk centre and the uncovered set)
    are answered;
  - tests that fail on today's solver pass. They include the triangle (0,0), (4,0), (0,3),
    whose Yolk is the incircle (r = 1 at (1,1)), and at least one other asymmetric case.
- **Metric.** The Yolk is Euclidean only. Today `scs_yolk_2d` validates `dist_cfg` and then
  ignores it. The R and Python bindings must reject a non-Euclidean or unequally weighted
  config with an end-user error.
- **`layer_yolk`.** It is removed from R and Python now. It comes back in the same change
  that binds `yolk_2d`, and it then draws only a Yolk computed by the core, from `voters`
  or from a `yolk_2d` result. It does not accept a hand-typed centre and radius.
- **C API and C++ core.** `scs_yolk_2d` and `yolk_2d` stay. Replacing their solver is
  covered by S02b-002, not by this answer.
- **Background.**
  - `yolk_2d` returns the voter centroid for almost every input (S02b-002, P0). For the
    triangle above it returns r = 1.333 at (1.333, 1). No existing test can catch the error
    (S04c-001, S04f-001).
  - `layer_yolk` computes nothing. It draws a circle from a centre and radius the caller
    types in. The Python notebook uses it to draw an invented circle (70, 58, r = 20) under
    the title "Yolk (approximate)".
  - Removing the layer means users cannot draw a Yolk taken from a paper or another tool
    until the layer returns. That cost is accepted.
- **For reviewers.** Do not report the missing Yolk or Heart bindings as a parity gap.
  Report any R or Python binding of `scs_yolk_2d` before the three conditions hold, any
  binding of a Heart function, any remaining `layer_yolk` code, test, example or doc as "to
  be removed", and any doc that says R or Python users can compute the Yolk or the Heart.

Implies:
- Remove `layer_yolk` from `python/src/socialchoicelab/plots.py:69, 1437–1458` and
  `r/R/spatial_voting_canvas.R:414–443`, along with `r/NAMESPACE:47`,
  `r/man/layer_yolk.Rd`, `r/_pkgdown.yml:119`, `docs/python/api/plots.md:19` and the link
  at `spatial_voting_canvas.R:97`.
- Remove the Yolk drawing, hover, legend and toggle code from both copies of
  `spatial_voting_canvas.js` (`:33–34, 585–589, 639, 762, 797–800, 902–912, 1189–1197`),
  keeping the two copies identical.
- Remove the `"yolk"` theme entries: `palette.py:93, 104, 303`, `plots.py:132, 152–153`,
  `palette.R:69, 79, 240` and `spatial_voting_canvas.R:38, 58–59`.
- Remove the unused `SCS_Yolk2d` struct from Python's cdef (`_loader.py:141–145`).
- Remove or rewrite the Yolk tests in `python/tests/test_plots.py`,
  `python/tests/test_palette.py`, `r/tests/testthat/test_plots.R` and
  `r/tests/testthat/test_palette.R`. Keep `python/tests/test_service.py:102–107`, which
  checks that a Yolk overlay request is rejected.
- Remove the Yolk cell and the second `layer_yolk` call from
  `python/notebooks/spatial_voting.ipynb` (lines 395–399 and 424).
- `README.md:16` lists the yolk and the heart among the concepts the library computes. Drop
  both until they are available and correct.
- Update `docs/development/visualization_design.md:21, 54, 147` and the Yolk entries in
  `docs/architecture/canvas_overlay_schema.md`. Add a `CHANGELOG.md` entry for the removal.
- `core_2d`, which is bound in R and Python, uses the Yolk centre as its first candidate
  point (`include/socialchoicelab/geometry/core.h:162`). Recheck `core_2d` when the solver
  is replaced.
- When `yolk_2d` is bound: add R and Python tests that give identical results, the
  known-answer cases above, and the non-Euclidean error.
- Website: not affected (it doesn't use the Yolk or the Heart).

---

## Needed before Stage 8 (app and website)

### Q15. Website integration
The website imports the library by inserting the sibling repo into `sys.path`, and
partly duplicates the plot payload builder. Is that the intended long-term design? Is the
website in scope for parity updates when the library API changes?

**Answer:**

---

## Needed before Stage 9 (docs and hygiene)

### Q16. Stale status docs
`WHERE_WE_ARE.md` and `.cursor/HANDOFF.md` say the October work is uncommitted, but it was
committed (fbc52da…aa19b05). Treat these as stale and report them?

**Answer:**

### Q17. Doc file names
Links point to `design_document.md` and `development.md`, but the files are
`Design_Document.md` and `DEVELOPMENT.md`. Which names are correct under the naming
convention?

**Answer:**

---

## Raised by Stage 2 (C++ core) — needed before the fix phase

These came out of the Stage 2 reports. None blocks Stage 3. Each lists the options the
reviewers saw; pick one, or write your own.

### Q18. A weight of 0 in 2D geometry
A salience weight of 0 means "ignore this dimension". That works for distances, but in 2D
geometry it turns a voter's preferred region into an endless strip, which crashed R or
Python (S02b-003). The alternative to an error was to cut the strip off at a box.

**Answer:** Error (approved 2026-10-29, implemented in PR #1). Every 2D function that builds
a bounded shape from salience weights (indifference curves, preferred-to sets, and
everything built on them: winsets, core, uncovered set) rejects a zero, negative or
non-finite weight with an end-user error. In distance and loss calculations, weight 0
still means "ignore this dimension". The Yolk ignores the distance config entirely and
Voronoi takes no weights, so this rule does not apply to them; Voronoi instead rejects
non-finite sites and bounding-box values.

### Q19. Threshold loss: the indifference curve through a point inside the "don't care" zone
With threshold loss, a voter doesn't care about any point within distance τ of their
ideal. If you ask for the indifference curve through such a point, the code returns the
edge of the zone, not a curve through the point (S02a open question 1).
Options: (a) keep returning the zone edge and document it; (b) return the circle through
the point; (c) return an error saying the point is inside the zone.

**Answer:**

### Q20. Random numbers in a range: can the top value come out?
`uniform_real(min, max)` is meant to give values from min up to, but not including, max.
For very narrow ranges, rounding can produce exactly max (S02a-011).
Options: (a) guarantee max never comes out, by clamping; (b) allow max and document the
narrow-range exception.

**Answer:**

### Q21. Source for the Gaussian and threshold loss formulas
The reviewer could not check the Gaussian loss formula against Conevska & Mutlu (2025):
the PDF text has no readable formula. Threshold loss has no citation at all. Neither
paper is in `REFERENCE_INDEX.md`.
What is the source for each formula? (The reviewer will add the papers to the index.)

**Answer:**

### Q22. Yolk with an even number of voters, or a supermajority
For an even number of voters there are two "median lines" per direction, with a band
between them. The code makes the yolk touch only one of them. Koehler (1992) says it
should touch both, for simple majority. For supermajority (k-majority) the reviewer found
no source.
Options: (a) touch both edges, as Koehler; (b) keep one edge and document why. And: which
source should the k-majority yolk follow?

**Answer:**

### Q23. "The yolk centre is always in the uncovered set"
Tests and docs rely on this, but the cited paper (Feld, Grofman & Miller 1988) does not
prove it. Should the project keep relying on it? If yes, what is the source?

**Answer:**

### Q24. Voronoi: when do two candidates count as being at the same place?
Q7 says candidates at the same place share a Voronoi cell. Should "same place" mean
exactly identical coordinates, or within a small tolerance?

**Answer:**

### Q25. Uncovered set with only one or two corner points
The uncovered-set boundary can come back as a single point or a line segment, not a
shape (S02b-008). Is that an acceptable result, or should it be flagged or raised as an
error?

**Answer:**

### Q26. Who wins a tied last seat?
Each seat method breaks ties in a fixed order, ending with "first listed wins":
- Plurality top-k: most votes, then first listed (`seat_allocation.h:16–25`).
- Hare largest remainder: largest remainder, then most votes, then first listed
  (`seat_allocation.h:109–115`). For example, votes [1, 3] with 2 seats give [0, 2]: the
  remainders are equal, so the vote total decides.
- Competition runs use these methods, so the same order applies there.

Q7 chose random tie-breaks for voters and the Predator so that earlier-listed parties
aren't favoured. Flag both ways.
Options: (a) replace only the final "first listed" step with a random draw from a named
stream, keeping each method's earlier rules (e.g. Hare's vote-total rule); (b) make any
remaining tie random, including Hare's vote-total rule; (c) keep the fixed order and
document it (ties are rare with many voters).

**Answer:**

### Q27. Copeland ranking: which definition of "beats"?
There are two Copeland functions, and they disagree (S02c-002). One counts x as beating
y when more voters prefer x than y (indifferent voters don't count). The other needs a
majority of all voters. Which should both use? And should the score be "wins minus
losses" (the standard Copeland score)?

**Answer:**

### Q28. `is_majority_consistent`: rename or redefine?
The name suggests "does this voting rule always pick the majority winner?". What it
actually checks is "is this candidate the Condorcet winner?" (S02c-003). Should the code
change to match the name, or the name change to match the code?

**Answer:**

### Q29. A Predator tied for largest party
The Predator moves toward the largest party. If the Predator itself is tied for largest,
should it (a) stand still, as in the Laver & Sergenti code, or (b) pick at random among
the tied parties, including itself (a literal reading of Q7)?

**Answer:**

### Q30. Bouncing off the wall
With the "reflect" boundary rule, a party that hits the edge bounces back. But its
direction isn't flipped, so a Hunter that just gained votes heads straight back into the
wall next round. Should the direction flip on a bounce?

**Answer:**

### Q31. Scenarios that share a seed
In a parameter sweep, every scenario with the same master seed gets identical random
numbers. That's a standard technique (common random numbers) that makes comparisons
fairer. Is it intended? If so, the reviewer suggests documenting it.

**Answer:**

### Q32. "Share-delta" step size
One step-size option never moves anyone (S02d-002). Was the step meant to depend on the
party's own change in vote share, or on its gap to the leading party
("share-gap-proportional" in `competition_plan.md`)?

**Answer:**

### Q33. Hunter "same move" with random step sizes
A Hunter that gained votes repeats its last move. With random step sizes, a new step
length is drawn every round, so the move isn't really the same. Should a Hunter that
gained votes reuse its last step length?

**Answer:**

---

## Raised by Stage 7 (plotting and JS): needed before the fix phase

These came out of the four Stage 7 reports. None blocks Stage 8 or Stage 9. Each lists the
options the reviewers saw; pick one, or write your own. Questions that two slices asked
are merged, and each names the findings it came from.

One reviewer question needs no answer from the owner and is left for Stage 8 to check: does
the website still send the older 2D payload fields (`voronoi_cells`, `winsets`, flat
`indifference_curves`)? If it does, the unused branches in `competition_canvas.js` cannot
be removed in the JS alone (S07d-012).

### Q34. The last frame of a competition animation
Each round's frame shows an election held at that round's positions. Then the competitors
move. The last frame, "Final", shows the positions after the last move, with the vote
shares, seat holders, indifference curves and winsets of the election held before that
move (S07b-001; the cause in the core is S02d-008). In a checked run the Final frame showed
36.6% for a competitor whose share at the positions drawn is 37.6%.
Options: (a) hold one more election at the final positions, so the last frame has its own
shares, seats and overlays (a change in the core, which also fixes `final_vote_shares` for
R and Python users); (b) keep the last frame as a picture of where the competitors ended
up, labelled "Final positions", with no shares, seats or overlays; (c) drop the last frame.

**Answer:**

### Q35. The winset "Area" number when there are several seat holders
The statistics panel of the animation shows one "Area" number. With several seat holders it
is the sum of every holder's winset area. Where the winsets overlap, the number is larger
than the area shaded on screen (1.14 to 2.13 times in the runs measured, S07d-001).
Options: (a) the area of the union, which is the shaded region (the core has to supply it,
because Q13 lets the browser measure only a polygon it was given); (b) one number per seat
holder; (c) keep the sum and label it as a sum.

**Answer:**

### Q36. The legend line "Seats: N"
The number shown is how many competitors hold a seat in the first frame, not the number of
seats. A 3-seat run in which one competitor wins every seat says "Seats: 1" (S07d-004). The
data sent to the browser has no seat count today.
Options: (a) show the number of seats in the run (R and Python add it to the data);
(b) show the number of seat holders, labelled as such, and update it each frame; (c) show
both.

**Answer:**

### Q37. Names and titles that contain HTML markup
Python builds its pages by pasting titles, voter names, competitor names and axis labels
into the page text. A name containing `</script><script>...` adds a working script to the
saved page; this also happens when the name comes from a loaded `.scsview` file (S07a-004,
S07b-002). R is safe for that text, but `<!--<script>` in a name breaks the page in both
languages (S07a-006).
Options: (a) escape the text, so every name works and none can run as code (the reviewers'
suggestion and the usual choice); (b) reject names that contain `<` with an error.

**Answer:**

### Q38. A matrix of voters passed to the plot functions
The documentation says voters are a flat vector `x0, y0, x1, y1, ...`. Given an n x 2
matrix (one row per voter), Python reads it by rows, which is what the user means. R reads
it column by column with no error, so the wrong voters are drawn (S07a-003; the same kind
of problem as S05a-001).
Options: (a) accept an n x 2 matrix in both languages and read it by rows; (b) reject a
matrix in both languages with an error that says to pass a flat vector.

**Answer:**

### Q39. Do layer functions change the figure they are given?
In R, `layer_ic(fig, ...)` returns a new figure and leaves `fig` as it was. In Python the
same call changes `fig` itself. Building two figures from one base figure therefore gives
the second figure the layers of the first, in Python only (S07a-002).
Options: (a) Python returns a copy, as R does; (b) keep Python as it is and document the
difference. Is the Python behaviour relied on anywhere, for example a notebook that calls
`layer_x(fig, ...)` without keeping the result?

**Answer:**

### Q40. How a winset with a hole is sent and drawn
Today a hole is sent as a separate polygon and painted over the winset in a fixed
near-white colour. Grid lines, axes and other layers under the hole are hidden, the colour
is not the plot's background colour (it shows as a grey patch in the black-and-white
theme), and hovering inside the hole still says "Win set" (S07c-003, S07a-009).
Options: (a) send each piece with its hole rings and cut the holes out when drawing (this
changes the data R and Python send); (b) keep the painted hole and use the plot's
background colour.

**Answer:**

### Q41. Axis ranges
Two decisions:
1. The automatic range always includes the origin. Voters between 100 and 101.5 on both
   axes get an axis from 0 to 101.5, so the data fill about 1% of the plot (S07a-008,
   S07b-012). Should the origin always be inside the automatic range, or only when the data
   are near it?
2. When the user gives `xlim` and `ylim`, the browser stretches them to a square plot area
   (S07c-014). A square keeps the two scales equal, so Euclidean indifference curves stay
   round. Should explicit limits be used exactly, giving a plot that may not be square, or
   stay stretched to a square?

**Answer:**

### Q42. Should a layer use the figure's theme?
A figure stores its theme, but each `layer_*` function has its own `theme` argument with
the default `"dark2"`. A figure made with `theme = "bw"` followed by `layer_winset(fig, ws)`
gets a green winset on a black-and-white figure (S07a-015).
Options: (a) a layer uses the figure's theme unless told otherwise; (b) keep the separate
argument and document it.

**Answer:**

### Q43. The `name` argument of the layer functions
The layer functions accept `name`, but it is not sent to the browser. The legend, tooltip
and toggle texts are fixed in the JavaScript, so the argument has no effect (S07c-012).
Options: (a) `name` sets the legend text; (b) remove the argument.

**Answer:**

### Q44. UK spellings in R only
Five R layer functions accept `line_colour` and `fill_colour` beside `line_color` and
`fill_color`. Python accepts only the US spelling (S07a-012).
Options: (a) add the UK spellings to Python; (b) remove them from R.

**Answer:**

### Q45. Colours in the competition animation
Two decisions:
1. `theme = "bw"` raises an error in the competition animation in both languages, although
   the documentation says the themes match `plot_spatial_voting` (S07b-006). Should the
   animation support a black-and-white theme (competitors would need different shapes or
   line styles), or should the documentation say it does not?
2. The default theme has 8 colours, so with 9 or more competitors two competitors share a
   colour (S07b-007). Options: (a) the default becomes `"auto"`, which picks a 12-colour
   palette above 8; (b) keep the default and warn; (c) add shapes or patterns for larger
   fields. And what should happen above 12?

**Answer:**

### Q46. What the plot functions return, and the save functions
For the competition animation and for `load_competition_canvas`, R returns a widget and
Python returns the page as text. R has `save_competition_canvas` and no
`save_utility_surface`; Python has `save_utility_surface` and no `save_competition_canvas`
(it writes the file through the `payload_path` argument). A 1D animation is 900 by 400 by
default in R and 900 by 800 in Python (S07b-013). The parity rule says names and behaviour
should match.
Which of these differences are intended? For the others, which language's version should
both use?

**Answer:**

### Q47. The centroid and median markers in a 1D animation
In 2D the markers come from the core (`centroid_2d`, `marginal_median_2d`). In 1D, R and
Python compute the mean and median of the voter positions themselves (S07b-008). The
result does not depend on the distance settings, but Q13 says the plotting layers only
draw what the core computes.
Options: (a) the core supplies the 1D values too; (b) allow this case and add it to Q13's
list of allowed computations.

**Answer:**

### Q48. Two layout checks that need a look at a real page
The reviewers could not open a browser, so two layout findings are unconfirmed:
1. In a 2D animation with winsets switched on, an extra row of controls appears. The
   controls bar keeps its height while the canvas is sized as if the bar had grown, so the
   row may be cut off or may overlap the plot (S07d-007).
2. In the static plot, the control rows and the legend are sized from fixed numbers, so
   extra rows may be cut off (S07c-009).
Please look once at each and say what you see. If a row is cut off or overlaps, should the
plot shrink to make room?

**Answer:**
