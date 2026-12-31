# Aggregation Layer Design Document

Covers Layers 4–5 of SocialChoiceLab: preference profiles, positional voting
rules, approval voting, social rankings, Pareto efficiency, Condorcet/
majority consistency, seat allocation, and voter samplers.

**Implementation status:** complete.  All headers in
`include/socialchoicelab/aggregation/`.  Tests in `tests/unit/test_profile.cpp`,
`test_voting_rules.cpp`, `test_aggregation_properties.cpp`,
`test_aggregation_integration.cpp`, `test_seat_allocation.cpp`,
`test_voter_sampler.cpp`.

---

## 1. Profile type and construction

### Header: `aggregation/profile.h`

```cpp
struct Profile {
  int n_voters = 0;
  int n_alts   = 0;
  std::vector<std::vector<int>> rankings;  // rankings[voter][rank] = alt index
};
```

**Indexing convention:** 0-based throughout the C++ core.
`rankings[i][0]` = voter i's most-preferred alternative.
`rankings[i][m-1]` = voter i's least-preferred alternative.
For R bindings, increment all alternative indices by 1 at the binding boundary.
Where possible, return the *named object* rather than its position index.

### `build_spatial_profile(alternatives, voter_ideals, cfg) → Profile`

For each voter, alternatives are sorted by ascending Lp-distance from
`voter_ideals[i]` to `alternatives[j]`, using `DistConfig` (default: Euclidean).
Ties at exactly equal distance are broken by ascending alternative index
(deterministic, no PRNG needed).

**Dependency:** uses `geometry::detail::voter_distance` (internal helper in
`geometry/majority.h`).

### `profile_from_utility_matrix(Eigen::MatrixXd utilities) → Profile`

`utilities(i, j)` = voter i's utility for alternative j (higher = better).
Each row is sorted in descending utility order. Ties in utility are broken
by ascending alternative index.

### `is_well_formed(profile) → bool`

Validates that:
- `rankings.size() == n_voters`
- Each `rankings[i].size() == n_alts`
- Each `rankings[i]` is a permutation of 0 … n_alts−1.

---

## 2. Profile generators

### Header: `aggregation/profile_generators.h`

All generators are seeded via `core::rng::PRNG&`.

| Function | Description |
|---|---|
| `uniform_spatial_profile(n, alts, xmin, xmax, ymin, ymax, cfg, prng)` | Voter ideals drawn from U([xmin,xmax]×[ymin,ymax]); then `build_spatial_profile`. |
| `gaussian_spatial_profile(n, alts, center, std_dev, cfg, prng)` | Voter ideals drawn from N(center, std_dev² I₂); then `build_spatial_profile`. |
| `impartial_culture(n_voters, n_alts, prng)` | Each voter's ranking drawn uniformly from all m! orderings via Fisher-Yates shuffle. No spatial model. |

---

## 3. Tie-breaking design

### Header: `aggregation/tie_break.h`

```cpp
enum class TieBreak {
  kRandom,         // Uniform random among tied winners. Requires PRNG.
  kSmallestIndex,  // Lowest index (deterministic; use in tests).
};

int break_tie(const std::vector<int>& tied, TieBreak tie_break, PRNG* prng);
```

**Default is `kRandom`** for all `*_one_winner()` functions — this is
appropriate for simulations and user-facing code.  Tests pass `kSmallestIndex`
explicitly when reproducibility is needed.  The burden is on the test author,
not the user.

### Category system

| Category | Rule behaviour | Function pattern |
|---|---|---|
| **1** | Rule natively returns a set (Approval, Pareto). | `*_all_winners()` only; no `*_one_winner()`. |
| **2** | Rule returns optional (Condorcet winner). | Returns `std::optional<int>`; no tie-breaking. |
| **3** | Rule doesn't specify ties (Plurality, Borda, Anti-plurality, generic). | `*_scores()`, `*_all_winners()`, `*_one_winner(profile, tie_break, prng)`. |

---

## 4. Positional voting rules

### Plurality — `aggregation/plurality.h`

**Rule:** score[j] = number of voters who rank j first.

```cpp
std::vector<int> plurality_scores(const Profile&);
std::vector<int> plurality_all_winners(const Profile&);          // Category 3
int              plurality_one_winner(const Profile&,
                   TieBreak = kRandom, PRNG* = nullptr);
```

**Reference:** Self-evident; Dummett (1984) gives modern treatment.

### Borda count — `aggregation/borda.h`

**Rule:** voter i contributes (m−1−rank) to the alternative at position rank.
Total Borda score = sum over all voters.

```cpp
std::vector<int> borda_scores(const Profile&);
std::vector<int> borda_all_winners(const Profile&);
int              borda_one_winner(const Profile&,
                   TieBreak = kRandom, PRNG* = nullptr);
std::vector<int> borda_ranking(const Profile&,
                   TieBreak = kRandom, PRNG* = nullptr);
```

Score identity: sum over all alternatives = n × m(m−1)/2.

**Reference:** Borda (1784; presented 1781).

### Anti-plurality — `aggregation/antiplurality.h`

**Rule:** score[j] = number of voters who do NOT rank j last.

```cpp
std::vector<int> antiplurality_scores(const Profile&);
std::vector<int> antiplurality_all_winners(const Profile&);
int              antiplurality_one_winner(const Profile&,
                   TieBreak = kRandom, PRNG* = nullptr);
```

Score identity: sum over all alternatives = n × (m−1).

**Reference:** Fishburn (1977).

### Generic positional scoring rule — `aggregation/scoring_rule.h`

**Rule:** voter i contributes `score_vector[rank]` to the alternative at
position rank.  `score_vector` must be non-increasing with length m.

```cpp
std::vector<double> scoring_rule_scores(const Profile&,
                      const std::vector<double>& score_vector);
std::vector<int>    scoring_rule_all_winners(const Profile&,
                      const std::vector<double>&);
int                 scoring_rule_one_winner(const Profile&,
                      const std::vector<double>&,
                      TieBreak = kRandom, PRNG* = nullptr);
```

Special cases: `(1,0,…,0)` = plurality; `(m-1,…,0)` = Borda;
`(1,…,1,0)` = anti-plurality.

**Reference:** Young (1975).

---

## 5. Approval voting

### Header: `aggregation/approval.h`

Category 1: no `_one_winner()` variant.

**Spatial variant** — voter i approves j iff dist(voter_ideals[i], alternatives[j]) ≤ threshold:

```cpp
std::vector<int> approval_scores_spatial(alts, voters, cfg, threshold);
std::vector<int> approval_all_winners_spatial(alts, voters, cfg, threshold);
```

Returns empty if no voter approves any alternative.

**Ordinal top-k variant** — voter i approves their top-k alternatives:

```cpp
std::vector<int> approval_scores_topk(const Profile&, int k);
std::vector<int> approval_all_winners_topk(const Profile&, int k);
```

Special cases: k=1 → same as plurality_all_winners; k=m → all approved.

**Reference:** Brams & Fishburn (1978, 1983).

---

## 6. Social rankings

### Header: `aggregation/social_ranking.h`

```cpp
std::vector<int> rank_by_scores(const std::vector<double>& scores,
                                 TieBreak = kRandom, PRNG* = nullptr);

std::vector<int> pairwise_ranking(const Eigen::MatrixXi& pairwise,
                                   TieBreak = kRandom, PRNG* = nullptr);
```

`rank_by_scores` returns alternative indices sorted by descending score.
Ties within a score group are ordered by `tie_break`.

`pairwise_ranking` computes Copeland scores from the geometry-layer pairwise
matrix and delegates to `rank_by_scores`. The score of alternative i is wins
minus losses (Zwicker 2016, eq. 2.2): the number of j with `pairwise(i,j) > 0`
minus the number of j with `pairwise(i,j) < 0`; a tie changes neither count.
The scores come from `geometry::copeland_scores_from_pairwise()`, the function
`geometry::copeland_scores()` uses under simple majority, so
`pairwise_ranking(pairwise_matrix(...))` is the order of those scores.
The pairwise matrix is obtained from `geometry::pairwise_matrix()`.

---

## 7. Pareto efficiency

### Header: `aggregation/pareto.h`

```cpp
bool             pareto_dominates(const Profile&, int a, int b);
std::vector<int> pareto_set(const Profile&);
bool             is_pareto_efficient(const Profile&, int winner);
```

`a` Pareto-dominates `b` iff every voter weakly prefers a and at least one
strictly prefers a.  The Pareto set is always non-empty.

**Properties:**
- Condorcet winner (when one exists) is always Pareto-efficient.
- In a Condorcet cycle all alternatives are Pareto-efficient.

**References:** Pareto (1906); Arrow (1951).

---

## 8. Condorcet and majority consistency

### Header: `aggregation/condorcet_consistency.h`

All functions operate on ordinal profiles (rank comparisons only); no spatial
geometry.

```cpp
bool              has_condorcet_winner_profile(const Profile&);
std::optional<int> condorcet_winner_profile(const Profile&);  // Category 2
bool              is_condorcet_consistent(const Profile&, int winner);
bool              is_majority_consistent(const Profile&, int winner);
```

**Strict majority threshold:** alternative a beats b iff more than n/2 voters
rank a ahead of b (integer division, equivalent to count > floor(n/2)).

**`is_condorcet_consistent(p, w)`:** true when (a) no Condorcet winner exists
(vacuously true), or (b) a Condorcet winner exists and w is that winner.

**`is_majority_consistent(p, w)`:** the majority criterion of Felsenthal
(2012, section 3.2.1.3). True when (a) no alternative is ranked first by more
than half of the voters (vacuously true), or (b) such an alternative exists and
w is that alternative. Weaker than Condorcet consistency: an alternative ranked
first by more than half of the voters is the Condorcet winner, so
`is_condorcet_consistent(p, w)` implies `is_majority_consistent(p, w)`, and the
reverse does not hold. Decided by the owner on 2026-12-31 (review question
Q28); until then the function tested "w is the Condorcet winner".

**References:** Condorcet (1785); Arrow (1951); Felsenthal (2012), "Review of
paradoxes afflicting procedures for electing a single candidate", in Felsenthal
and Machover (eds.), *Electoral Systems*, Springer; Kondratev and Nesterov
(2020), "Measuring majority power and veto power of voting rules", *Public
Choice* 183, 187-210.

---

## 8a. Seat allocation

### Header: `aggregation/seat_allocation.h`

Turns vote totals into seat counts. The competition layer calls these
functions once per round (`competition/election_feedback.h`).

| Function | Rule |
|---|---|
| `plurality_top_k_seat_allocation(vote_totals, seat_count)` | The `seat_count` competitors with the most votes win one seat each. `seat_count` may not exceed the number of competitors. |
| `hare_largest_remainder_allocation(vote_totals, seat_count)` | Hare-quota method with residual fit by greatest remainders. `seat_count` may exceed the number of competitors. |

**Hare largest remainder.** With V total votes and S seats, competitor i first
receives the whole-number part of v_i · S / V. The seats still unfilled go, one
each, to the competitors with the greatest remainders (Pukelsheim 2017,
Sect. 5.2, pp. 95–96). The same method is also called the largest remainder
method, the Hamilton method and the Hare–Niemeyer method (Sect. 5.7, p. 100).
Among the shift-quota methods it is the only one that on average favours
neither stronger nor weaker parties (Sect. 7.12, pp. 145–147).

**Exact remainders.** The remainders are computed in 64-bit whole numbers
(v_i · S divided by V, keeping the whole-number remainder), so two remainders
that are equal on paper always compare as equal. An earlier version held the
remainders as decimal numbers, and rounding then decided some exact ties
against the tie order below (about 5% of them in a check of every
three-party case with up to 60 votes and 12 seats; review finding S02c-001). With
very large numbers (for example a billion votes and two billion seats) the
decimal arithmetic could also treat two nearly equal remainders as a tie; the
whole-number arithmetic is exact at every size.

**Tie order.** The method itself does not say who wins a tie (Pukelsheim 2017,
p. 96); electoral laws add a provision (Sect. 4.9, p. 85). The library uses:

| Rule | Order for a tied seat | Source |
|---|---|---|
| Plurality top-k | More votes; then the competitor listed first. | Final step: the library's own rule. |
| Hare largest remainder | Greatest remainder; then more votes; then the competitor listed first. | "More votes" is the provision Pukelsheim calls "Stronger parties first". Final step: the library's own rule. |

Example: votes `{0, 7, 35}` with 9 seats have exact shares 0, 1.5 and 7.5. The
remainders tie, the 35-vote competitor is stronger, and the result is
`{0, 1, 8}`.

Whether the final "listed first" step should be replaced by a random draw is
open.

**All-zero votes.** The source assumes at least one vote was cast. When every
vote total is zero, the Hare rule spreads the seats as evenly as possible and
gives any seats left over to the competitors listed first. This is the
library's own rule.

**Errors.** Both functions throw `std::invalid_argument` for a negative
`seat_count` or a negative vote total; plurality top-k also throws when
`seat_count` exceeds the number of competitors. Each message states the value
entered and how to fix it.

**References:** Pukelsheim (2017).

---

## 8b. Voter samplers

### Header: `aggregation/voter_sampler.h`

`draw_voters(n_voters, n_dims, cfg, prng)` draws voter ideal points and
returns them as one flat row-major vector `[x0, y0, x1, y1, ...]` of length
`n_voters * n_dims`. It returns coordinates only, not a preference profile
(the profile generators of Section 2 do that).

| Configuration | Each coordinate is drawn from |
|---|---|
| `make_voter_sampler_uniform(lo, hi)` | the uniform distribution on the range from `lo` to `hi`; requires finite `lo < hi` |
| `make_voter_sampler_gaussian(mean, stddev)` | the normal distribution with that mean and standard deviation; requires finite values and `stddev > 0` |

All draws come from the `PRNG` passed in, in coordinate order, so the same
seeded stream gives the same voters. `n_voters` and `n_dims` must each be at
least 1.

---

## 9. Known limitations

1. **Weak preferences:** ties at exactly equal spatial distance are broken by
   alternative index.  If the caller requires a different tie-breaking for
   profile construction, a `TieBreak` parameter could be added to
   `build_spatial_profile` in a future update.

2. **Ties in `scoring_rule_all_winners`:** scores are computed from
   whole-number rank counts in a fixed order, so alternatives with the same
   rank counts always get the same score, whatever the order of the voters.
   An alternative is a winner when its score is within the project tolerance
   of the highest score (`k_near_zero_rel` = 1e-9 relative, see
   `core/numeric_constants.h`), so that sums that are equal as real numbers
   but differ in the last floating-point digit (0.1 + 0.2 and 0.3) are a tie.
   The cost: two scores that truly differ by less than one part in a billion
   are also called a tie.  Before review package F18 the scores were added
   voter by voter and compared with `==`, and ordinary decimal weights such
   as (0.3, 0.2, 0.1) gave a winner set that changed with the voter order.

3. **N-dimensional profiles:** `build_spatial_profile` works for any `Point2d`
   alternatives; extension to `PointNd` requires N-D distance support.

4. **Weighted voters:** not supported.  Follow-on work (voter expansion
   analogous to `weighted_winset_2d`).

---

## 10. Citation table

| Concept | Primary reference | Notes |
|---|---|---|
| Preference profile (ordinal) | Sen (1970) *Collective Choice and Social Welfare* | Standard reference for ordinal profiles. |
| Positional scoring rule | Young (1975) "Social choice scoring functions" | Axiomatic characterisation. |
| Plurality rule | Dummett (1984) *Voting Procedures* | Oldest electoral method. |
| Borda count | Borda (1784) | Published in *Histoire de l'Académie Royale des Sciences* 1784; presented to the Académie 1781. Standard citation year is 1784. |
| Anti-plurality | Fishburn (1977) "Condorcet Social Choice Functions" | Names and surveys the rule. |
| Approval voting | Brams & Fishburn (1978, 1983) | 1978 paper introduces the term; 1983 book gives full treatment. |
| Condorcet winner need not be the Borda winner (3 alternatives) | Counterexample in `tests/unit/test_voting_rules.cpp` | With 5 voters (three rank A > C > B, two rank C > B > A), A is the Condorcet winner but C is the Borda winner (scores A = 6, B = 2, C = 7). Tested in `Borda.CondorcetWinner_NeedNotBeBordaWinner_ThreeAlts`. An earlier version of this table claimed the opposite, citing Fishburn (1977); that claim was false and has been removed. |
| Pareto efficiency (ordinal) | Pareto (1906); Arrow (1951) | Pareto (1906) original; Arrow (1951) formalises in social choice setting. |
| Condorcet consistency | Condorcet (1785); Arrow (1951) | Condorcet (1785) proposes the concept. |
| Condorcet paradox / cycling | Condorcet (1785) | Demonstrates the majority cycle. |
| Hare largest remainder seat allocation | Pukelsheim (2017), Sect. 5.2, pp. 95–96 | Tie provisions in Sect. 4.9, p. 85; unbiasedness in Sect. 7.12, pp. 145–147. |
| Impartial culture | Guilbaud ([1952] 1966); Gehrlein & Lepelley (2011) | English translation in Lazarsfeld & Henry (eds.) 1966, MIT Press. |

---

## 11. Full reference list

- **Arrow, K. J. (1951).** *Social Choice and Individual Values.* Yale University
  Press. (2nd ed. 1963.)
- **Borda, J.-C. de (1784).** "Mémoire sur les élections au scrutin."
  *Histoire de l'Académie Royale des Sciences.* (Presented 1781.)
- **Brams, S. J. & Fishburn, P. C. (1978).** "Approval voting." *American
  Political Science Review* 72(3), 831–847.
- **Brams, S. J. & Fishburn, P. C. (1983).** *Approval Voting.* Birkhäuser.
- **Condorcet, M. J. A. N. de (1785).** *Essai sur l'Application de l'Analyse
  à la Probabilité des Décisions Rendues à la Pluralité des Voix.* Paris.
- **Dummett, M. (1984).** *Voting Procedures.* Oxford University Press.
- **Fishburn, P. C. (1977).** "Condorcet social choice functions." *SIAM Journal
  on Applied Mathematics* 33(3), 469–489.
- **Gehrlein, W. V. & Lepelley, D. (2011).** *Voting Paradoxes and Group
  Coherence.* Springer.
- **Guilbaud, G. T. ([1952] 1966).** "Theories of the General Interest, and the
  Logical Problem of Aggregation." In P. F. Lazarsfeld and N. W. Henry (eds.),
  *Readings in Mathematical Social Science.* Cambridge, MA: MIT Press, pp. 262–307.
  (Originally published in French as "Les théories de l'intérêt général et le problème
  logique de l'agrégation," *Économie Appliquée* 5 (1952), 501–584.)
- **Pareto, V. (1906).** *Manuale di economia politica.* Società Editrice Libraria,
  Milan. (English translation: *Manual of Political Economy*, 1971.)
- **Pukelsheim, F. (2017).** *Proportional Representation: Apportionment
  Methods and Their Applications.* 2nd ed. Springer.
  DOI 10.1007/978-3-319-64707-4.
- **Sen, A. K. (1970).** *Collective Choice and Social Welfare.* Holden-Day.
- **Young, H. P. (1975).** "Social choice scoring functions." *SIAM Journal on
  Applied Mathematics* 28(4), 824–838.
- **Zwicker, W. S. (2016).** "Introduction to the theory of voting." In
  F. Brandt, V. Conitzer, U. Endriss, J. Lang & A. D. Procaccia (eds.),
  *Handbook of Computational Social Choice*, ch. 2. Cambridge University Press.
