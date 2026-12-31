// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// copeland.h — Copeland scores and Copeland winner (F3).
//
// The Copeland score of an alternative is the number of alternatives it
// beats minus the number that beat it.  The Copeland winner is the
// alternative with the highest score.
//
// Definition (Zwicker 2016, eq. 2.2; Brams and Fishburn 2002, p. 210):
//   Copeland(x) = |{y : x beats y}| − |{y : y beats x}|.
//   Under simple majority, x beats y when more voters prefer x to y than
//   prefer y to x.  A voter at the same distance from both counts for
//   neither side (Brams and Fishburn 2002, p. 203: such a voter abstains).
//
// Project extension, with no published source: for a whole-number threshold
// k, x beats y when at least k voters prefer x to y.  For k at or below half
// the voters, x and y can both reach k votes in one pair; the pair then
// counts as a win and a loss for each, which nets to 0 for both.
//
// copeland_scores_from_pairwise() is the one place the score is computed.
// copeland_scores() with a simple majority and
// aggregation::pairwise_ranking() both call it, so the two cannot disagree.
//
// In the spatial voting literature the Copeland winner is sometimes called
// the "strong point" — the alternative with the smallest expected win-set
// area (Banks 1985; Straffin 1980).
//
// Properties:
//   - If a Condorcet winner exists it has the unique maximum Copeland score.
//   - In a Condorcet cycle all alternatives have the same Copeland score (0
//     for a three-alternative pure cycle).
//   - The Copeland winner always lies in the uncovered set (Miller 1980).
//   - Tie-breaking: copeland_winner returns the first maximum-score
//     alternative in the order of the input alternatives vector.
//
// References:
//   Copeland (1951), "A Reasonable Social Welfare Function," unpublished.
//   Zwicker (2016), "Introduction to the Theory of Voting," ch. 2 in
//     Handbook of Computational Social Choice, p. 28.
//   Brams and Fishburn (2002), "Voting Procedures," ch. 4 in Handbook of
//     Social Choice and Welfare, vol. 1, pp. 203, 210.
//   Miller (1980), AJPS 24(1), 68–96.
//   Banks (1985), "Sophisticated voting outcomes and agenda control,"
//     Social Choice and Welfare 1, 295–306.

#include <socialchoicelab/geometry/majority.h>

#include <Eigen/Dense>
#include <stdexcept>
#include <string>
#include <vector>

namespace socialchoicelab::geometry {

// ===========================================================================
// F3 — Copeland scores
// ===========================================================================

/**
 * @brief Copeland scores from a pairwise matrix.
 *
 * score[i] = #{j ≠ i : pairwise(i, j) > 0} − #{j ≠ i : pairwise(i, j) < 0}
 *
 * A positive entry (i, j) means i beats j, a negative entry means j beats
 * i, and 0 is a tie, which changes neither count (Zwicker 2016, eq. 2.2).
 * Only the sign of an entry is read, so a matrix of margins (from
 * pairwise_matrix()) and a matrix of +1 / 0 / −1 give the same scores.
 *
 * @param pairwise  Square m × m matrix; the diagonal is not read.
 * @return          Vector of m Copeland scores.
 * @throws std::invalid_argument if the matrix is not square.
 */
[[nodiscard]] inline std::vector<int> copeland_scores_from_pairwise(
    const Eigen::MatrixXi& pairwise) {
  if (pairwise.rows() != pairwise.cols()) {
    throw std::invalid_argument(
        "copeland_scores_from_pairwise: the pairwise matrix must be square "
        "(got " +
        std::to_string(pairwise.rows()) + " by " +
        std::to_string(pairwise.cols()) + ").");
  }
  const int m = static_cast<int>(pairwise.rows());
  std::vector<int> scores(static_cast<std::size_t>(m), 0);
  for (int i = 0; i < m; ++i) {
    for (int j = 0; j < m; ++j) {
      if (i == j) continue;
      if (pairwise(i, j) > 0) {
        ++scores[static_cast<std::size_t>(i)];
      } else if (pairwise(i, j) < 0) {
        --scores[static_cast<std::size_t>(i)];
      }
    }
  }
  return scores;
}

/**
 * @brief Compute the Copeland score for each alternative.
 *
 * score[i] = #{j ≠ i : alt[i] beats alt[j]} − #{j ≠ i : alt[j] beats alt[i]}
 *
 * Simple majority (k < 0): x beats y when more voters prefer x to y than
 * prefer y to x; a voter at the same distance from both counts for neither
 * (Zwicker 2016, eq. 2.2; Brams and Fishburn 2002, pp. 203, 210).  The
 * scores equal copeland_scores_from_pairwise(pairwise_matrix(...)).
 *
 * Whole-number k (project extension, no published source): x beats y when
 * at least k voters prefer x to y.  The two directions of a pair are counted
 * separately, so when both x and y reach k votes (possible only for k at or
 * below half the voters) each gets a win and a loss, which nets to 0.
 *
 * Time complexity: O(m² · n) where m = |alternatives|, n = |voter_ideals|.
 *
 * @param alternatives  Finite set of alternatives (at least 1).
 * @param voter_ideals  Voter ideal points.
 * @param cfg           Distance configuration.
 * @param k             Majority threshold; -1 = simple majority.
 * @return              Vector of Copeland scores, parallel to alternatives.
 * @throws std::invalid_argument if alternatives or voter_ideals is empty.
 */
[[nodiscard]] inline std::vector<int> copeland_scores(
    const std::vector<core::types::Point2d>& alternatives,
    const std::vector<core::types::Point2d>& voter_ideals,
    const DistConfig& cfg = {}, int k = -1) {
  if (alternatives.empty()) {
    throw std::invalid_argument(
        "copeland_scores: alternatives must not be empty.");
  }
  if (voter_ideals.empty()) {
    throw std::invalid_argument(
        "copeland_scores: voter_ideals must not be empty.");
  }

  if (k < 0) {
    return copeland_scores_from_pairwise(
        pairwise_matrix(alternatives, voter_ideals, cfg, k));
  }

  const int m = static_cast<int>(alternatives.size());
  std::vector<int> scores(static_cast<std::size_t>(m), 0);

  for (int i = 0; i < m; ++i) {
    for (int j = i + 1; j < m; ++j) {
      const bool ij = majority_prefers(
          alternatives[static_cast<std::size_t>(i)],
          alternatives[static_cast<std::size_t>(j)], voter_ideals, cfg, k);
      const bool ji = majority_prefers(
          alternatives[static_cast<std::size_t>(j)],
          alternatives[static_cast<std::size_t>(i)], voter_ideals, cfg, k);
      // Each direction is counted on its own: a win for one side is a loss
      // for the other. When both hold, both scores are unchanged.
      const int net = static_cast<int>(ij) - static_cast<int>(ji);
      scores[static_cast<std::size_t>(i)] += net;
      scores[static_cast<std::size_t>(j)] -= net;
    }
  }
  return scores;
}

// ===========================================================================
// F3 — Copeland winner
// ===========================================================================

/**
 * @brief Return the Copeland winner.
 *
 * The Copeland winner is the alternative with the maximum Copeland score.
 * Ties are broken by order of appearance in @p alternatives (the first
 * maximum-score alternative is returned).
 *
 * If a Condorcet winner exists it is guaranteed to have a strictly higher
 * score than any other alternative and is returned.
 *
 * @param alternatives  Finite set of alternatives (at least 1).
 * @param voter_ideals  Voter ideal points.
 * @param cfg           Distance configuration.
 * @param k             Majority threshold; -1 = simple majority (see
 *                      copeland_scores for what "beats" means).
 * @return              The Copeland winner (point from alternatives).
 * @throws std::invalid_argument if alternatives or voter_ideals is empty.
 */
[[nodiscard]] inline core::types::Point2d copeland_winner(
    const std::vector<core::types::Point2d>& alternatives,
    const std::vector<core::types::Point2d>& voter_ideals,
    const DistConfig& cfg = {}, int k = -1) {
  const std::vector<int> scores =
      copeland_scores(alternatives, voter_ideals, cfg, k);

  std::size_t best_idx = 0;
  for (std::size_t i = 1; i < scores.size(); ++i) {
    if (scores[i] > scores[best_idx]) best_idx = i;
  }
  return alternatives[best_idx];
}

}  // namespace socialchoicelab::geometry
