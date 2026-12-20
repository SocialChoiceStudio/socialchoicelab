// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// yolk.h — k-quantile lines and the Yolk for 2D spatial voting models.
//
//   C1: quantile_lines_2d (and the annotated and limiting variants) — exact
//       k-quantile lines at the critical directions.
//   C2: yolk_2d — the Yolk: the smallest circle that meets every median line
//       (Tovey 1992), for simple majority and any number of voters.
//   C3: yolk_radius — convenience wrapper.
//
// Background — k-quantile lines:
//   In a 2D voter configuration with ideal points p₁…pₙ, a k-quantile line in
//   direction e (a unit vector) is the line perpendicular to e at the k-th
//   smallest voter projection onto e.  Formally, if proj_i = pᵢ · e, sorted
//   so proj_(1) ≤ … ≤ proj_(n), the k-quantile line is {x : x·e = proj_(k)}.
//   Under simple majority (k = ⌊n/2⌋ + 1) and odd n these are the median
//   lines.
//
// Background — the Yolk:
//   A median line is a line whose two closed sides each contain at least half
//   of the voter ideal points. The Yolk is the smallest circle that meets
//   every median line (McKelvey 1986; Tovey 1992, p. 261). A zero radius
//   means a majority Condorcet point exists at the centre. The "LP yolk", the
//   smallest circle that meets the limiting median lines (lines through two
//   voters) only, can be smaller than the Yolk (Stone & Tovey 1992); yolk_2d
//   computes the Yolk itself. See yolk_2d for the method.
//
// Algorithm — C1:
//   For each unordered pair of distinct voters {i, j} the critical direction
//   where pᵢ and pⱼ project to the same value is e_crit ⊥ (pⱼ − pᵢ). At each
//   critical direction the k-quantile line is computed exactly using CGAL
//   EPEC arithmetic. Pairs of identical voters have no critical direction and
//   are skipped.
//
// References:
//   Tovey (1992), "A polynomial-time algorithm for computing the yolk in
//     fixed dimension," Mathematical Programming 57, 259–277.
//   Stone & Tovey (1992), "Limiting median lines do not suffice to determine
//     the yolk," Social Choice and Welfare 9, 33–35.
//   Koehler (1992), "Limiting median lines frequently determine the yolk: a
//     rejoinder," Social Choice and Welfare 9, 37–41.
//   McKelvey (1986), "Covering, dominance, and institution-free properties of
//     social choice," American Journal of Political Science 30, 283–314.
//   Feld, Grofman & Miller (1988), "Centripetal Forces in Spatial Voting:
//     The Yolk and the Grid," American Journal of Political Science 32(2).

#include <CGAL/Gmpzf.h>
#include <CGAL/Line_2.h>
#include <CGAL/QP_functions.h>
#include <CGAL/QP_models.h>
#include <socialchoicelab/core/kernels.h>
#include <socialchoicelab/geometry/geom2d.h>
#include <socialchoicelab/geometry/majority.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace socialchoicelab::geometry {

// ---------------------------------------------------------------------------
// C1 — k-quantile lines (exact)
// ---------------------------------------------------------------------------

/**
 * @brief Compute the k-quantile lines for a 2D voter configuration.
 *
 * For each unordered voter pair {i, j}, computes the k-quantile line at the
 * critical direction perpendicular to (p_j − p_i).  At that direction voters
 * i and j project to identical values; sorting all projections and taking the
 * k-th defines the k-quantile line exactly.
 *
 * Under simple majority (k = ⌊n/2⌋ + 1) these are the classical median lines.
 * Under unanimity (k = n) the line separates all voters from the empty set,
 * so every k-quantile line passes beyond all voters.
 *
 * The returned vector has one entry per pair of distinct voters, so at most
 * n(n−1)/2 entries; pairs of identical voters are skipped.  Duplicate
 * lines may occur for symmetric or collinear configurations; callers that
 * need a deduplicated set should filter by comparing coefficients.
 *
 * All computation uses CGAL EPEC exact arithmetic: results are never wrong
 * due to floating-point rounding.
 *
 * @param voter_ideals  At least 2 voter ideal points in 2D.
 * @param k             Majority threshold; -1 = ⌊n/2⌋ + 1 (simple majority).
 * @return              k-quantile lines as exact CGAL Line_2 objects.
 * @throws std::invalid_argument if n < 2 or k ∉ [1, n].
 */
[[nodiscard]] inline std::vector<Line2E> quantile_lines_2d(
    const std::vector<core::types::Point2d>& voter_ideals, int k = -1) {
  const int n = static_cast<int>(voter_ideals.size());
  if (n < 2) {
    throw std::invalid_argument(
        "quantile_lines_2d: need at least 2 voter ideals (got " +
        std::to_string(n) + ").");
  }
  const int threshold = detail::resolve_k(k, n);

  // Lift voter ideals to exact CGAL points.
  std::vector<Point2E> pts;
  pts.reserve(static_cast<std::size_t>(n));
  for (const auto& v : voter_ideals) pts.push_back(to_exact(v));

  using FT = core::EpecKernel::FT;

  std::vector<Line2E> lines;
  lines.reserve(static_cast<std::size_t>(n) * static_cast<std::size_t>(n - 1) /
                2);

  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      // Direction vector from p_i to p_j: dv = (dx, dy).
      // The critical direction e ⊥ dv is e = (−dy, dx).
      // In direction e, voter projections are: p · e = −dy·p.x + dx·p.y.
      FT dx = pts[static_cast<std::size_t>(j)].x() -
              pts[static_cast<std::size_t>(i)].x();
      FT dy = pts[static_cast<std::size_t>(j)].y() -
              pts[static_cast<std::size_t>(i)].y();

      // Identical voters have no critical direction (S02b-011).
      if (CGAL::is_zero(dx) && CGAL::is_zero(dy)) continue;

      // Normal direction of the k-quantile line: (ndx, ndy) = (−dy, dx).
      FT ndx = -dy;
      FT ndy = dx;

      // Compute projections of all voters onto the normal direction.
      std::vector<FT> projs;
      projs.reserve(static_cast<std::size_t>(n));
      for (const auto& p : pts) {
        projs.push_back(ndx * p.x() + ndy * p.y());
      }
      std::sort(projs.begin(), projs.end());

      // k-quantile value: k-th smallest projection (1-indexed threshold).
      FT pk = projs[static_cast<std::size_t>(threshold - 1)];

      // k-quantile line: ndx·x + ndy·y = pk, i.e. ndx·x + ndy·y − pk = 0.
      lines.emplace_back(ndx, ndy, -pk);
    }
  }

  return lines;
}

// ---------------------------------------------------------------------------
// C1b — Annotated k-quantile lines (with metadata and limiting flag)
// ---------------------------------------------------------------------------

/**
 * @brief Metadata-carrying k-quantile line.
 *
 * Each entry records the exact line, the voter-pair indices that defined
 * the critical direction, and whether the line is "limiting" (passes
 * through both voters of the pair).
 *
 * A limiting median line is one where the defining pair's common projection
 * equals the k-th sorted projection value.  At such a direction the line
 * passes through two (or more) ideal points.  Non-limiting lines at a
 * critical direction pass through exactly one ideal point — whichever
 * voter provides the k-th projection.
 *
 * Reference:
 *   Miller, N. R. (2015), "The Spatial Model of Social Choice and Voting,"
 *     in Handbook of Social Choice and Voting, pp. 163–181.
 */
struct QuantileLine2d {
  Line2E line;       ///< Exact CGAL line (ax + by + c = 0).
  int voter_i;       ///< Index of first voter of the defining pair (0-based).
  int voter_j;       ///< Index of second voter of the defining pair (0-based).
  bool is_limiting;  ///< True iff the pair's projection is the k-th value.
};

/**
 * @brief Compute annotated k-quantile lines for a 2D voter configuration.
 *
 * Identical algorithm to quantile_lines_2d, but each returned entry carries
 * the voter-pair indices and a flag indicating whether the line is limiting.
 *
 * @param voter_ideals  At least 2 voter ideal points in 2D.
 * @param k             Majority threshold; -1 = ⌊n/2⌋ + 1 (simple majority).
 * @return              Annotated k-quantile lines (one per pair of distinct
 *                      voters, at most n(n−1)/2 entries).
 * @throws std::invalid_argument if n < 2 or k ∉ [1, n].
 */
[[nodiscard]] inline std::vector<QuantileLine2d> quantile_lines_2d_annotated(
    const std::vector<core::types::Point2d>& voter_ideals, int k = -1) {
  const int n = static_cast<int>(voter_ideals.size());
  if (n < 2) {
    throw std::invalid_argument(
        "quantile_lines_2d_annotated: need at least 2 voter ideals (got " +
        std::to_string(n) + ").");
  }
  const int threshold = detail::resolve_k(k, n);

  std::vector<Point2E> pts;
  pts.reserve(static_cast<std::size_t>(n));
  for (const auto& v : voter_ideals) pts.push_back(to_exact(v));

  using FT = core::EpecKernel::FT;

  std::vector<QuantileLine2d> result;
  result.reserve(static_cast<std::size_t>(n) * static_cast<std::size_t>(n - 1) /
                 2);

  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      FT dx = pts[static_cast<std::size_t>(j)].x() -
              pts[static_cast<std::size_t>(i)].x();
      FT dy = pts[static_cast<std::size_t>(j)].y() -
              pts[static_cast<std::size_t>(i)].y();

      if (CGAL::is_zero(dx) && CGAL::is_zero(dy)) continue;  // identical

      FT ndx = -dy;
      FT ndy = dx;

      std::vector<FT> projs;
      projs.reserve(static_cast<std::size_t>(n));
      for (const auto& p : pts) {
        projs.push_back(ndx * p.x() + ndy * p.y());
      }
      std::sort(projs.begin(), projs.end());

      FT pk = projs[static_cast<std::size_t>(threshold - 1)];
      FT pair_proj = ndx * pts[static_cast<std::size_t>(i)].x() +
                     ndy * pts[static_cast<std::size_t>(i)].y();

      result.push_back({Line2E(ndx, ndy, -pk), i, j, pair_proj == pk});
    }
  }

  return result;
}

/**
 * @brief Return only the limiting k-quantile lines.
 *
 * Limiting median lines pass through two (or more) voter ideal points.
 * They are the lines where the defining pair's common projection is the
 * k-th sorted value.
 *
 * For n odd under simple majority, these form the finite set of boundary
 * lines that Miller (2015) calls "limiting median lines."  Non-limiting
 * median lines are sandwiched between pairs of limiting lines that pass
 * through each ideal point.
 *
 * @param voter_ideals  At least 2 voter ideal points in 2D.
 * @param k             Majority threshold; -1 = ⌊n/2⌋ + 1 (simple majority).
 * @return              Only the limiting lines (subset of n(n−1)/2).
 * @throws std::invalid_argument if n < 2 or k ∉ [1, n].
 */
[[nodiscard]] inline std::vector<Line2E> limiting_quantile_lines_2d(
    const std::vector<core::types::Point2d>& voter_ideals, int k = -1) {
  auto annotated = quantile_lines_2d_annotated(voter_ideals, k);
  std::vector<Line2E> result;
  result.reserve(annotated.size());
  for (const auto& ql : annotated) {
    if (ql.is_limiting) result.push_back(ql.line);
  }
  return result;
}

// ---------------------------------------------------------------------------
// C1 — helpers
// ---------------------------------------------------------------------------

/**
 * @brief Compute the signed distance from a point to a line.
 *
 * The signed distance from point p = (px, py) to line ax + by + c = 0 is
 *   (a·px + b·py + c) / sqrt(a² + b²)
 * and its absolute value is the Euclidean distance.
 *
 * @param p    Query point (numeric double coordinates).
 * @param line Exact CGAL line.
 * @return     Signed distance (positive on the left side of the line's
 *             orientation, negative on the right).
 */
[[nodiscard]] inline double signed_distance_to_line(
    const core::types::Point2d& p, const Line2E& line) {
  double a = CGAL::to_double(line.a());
  double b = CGAL::to_double(line.b());
  double c = CGAL::to_double(line.c());
  double denom = std::sqrt(a * a + b * b);
  if (denom < 1e-300) return 0.0;  // degenerate zero-length line
  return (a * p.x() + b * p.y() + c) / denom;
}

/**
 * @brief Compute the (unsigned) Euclidean distance from a point to a line.
 */
[[nodiscard]] inline double distance_to_line(const core::types::Point2d& p,
                                             const Line2E& line) {
  return std::abs(signed_distance_to_line(p, line));
}

// ---------------------------------------------------------------------------
// C2 — Yolk (smallest circle that meets every median line)
// ---------------------------------------------------------------------------

/**
 * @brief Result of a Yolk computation.
 */
struct Yolk2d {
  core::types::Point2d center;  ///< Yolk centre.
  double radius;                ///< Yolk radius (≥ 0). Zero iff the median
                                ///< lines share a common point (a majority
                                ///< Condorcet point exists at @p center).
};

namespace detail {

// One stretch of directions θ over which the same voter gives the upper
// median projection h(θ) (see yolk_2d). `full` marks the case where one voter
// gives it in every direction, so the stretch has no end points.
struct YolkArc {
  double begin;  // start angle in radians
  double end;    // end angle, begin < end ≤ begin + 2π
  int voter;     // index into the normalised voter positions
  bool full;
};

// Linear constraint r + ux·cx + uy·cy ≥ b: the circle (c, r) reaches the
// median line in direction (ux, uy) through the voter that gives h(θ).
struct YolkCut {
  double ux;
  double uy;
  double b;
};

// Distance from a centre to the farthest median line, with the direction and
// voter where it occurs.
struct YolkFarthest {
  double distance;
  double theta;
  int voter;
};

inline constexpr double kYolkTwoPi = 2.0 * std::numbers::pi;

[[nodiscard]] inline double yolk_wrap_angle(double a) {
  double t = std::fmod(a, kYolkTwoPi);
  if (t < 0.0) t += kYolkTwoPi;
  return t;
}

[[nodiscard]] inline bool yolk_angle_in_arc(double phi, const YolkArc& arc) {
  return yolk_wrap_angle(phi - arc.begin) <= arc.end - arc.begin;
}

// Index (0-based) of the voter with the m-th smallest projection onto u, where
// m = ⌊n/2⌋ + 1 (the "upper median"). Ties are broken by voter index so the
// result is deterministic.
[[nodiscard]] inline int yolk_upper_median_voter(
    const std::vector<core::types::Point2d>& w, double ux, double uy) {
  const std::size_t n = w.size();
  std::vector<std::size_t> order(n);
  for (std::size_t i = 0; i < n; ++i) order[i] = i;
  std::vector<double> proj(n);
  for (std::size_t i = 0; i < n; ++i) proj[i] = ux * w[i].x() + uy * w[i].y();
  auto nth = order.begin() + static_cast<std::ptrdiff_t>(n / 2);
  std::nth_element(order.begin(), nth, order.end(),
                   [&](std::size_t a, std::size_t b) {
                     if (proj[a] != proj[b]) return proj[a] < proj[b];
                     return a < b;
                   });
  return static_cast<int>(*nth);
}

// Split the circle of directions into stretches with one upper-median voter
// each. The median voter can change only at a direction where two voters
// project to the same value (a direction perpendicular to v_j − v_i), so the
// stretches are found between consecutive critical directions and then merged
// where the voter does not change. The end points of the merged stretches are
// the limiting median lines (lines through two voters). Cost O(n³).
[[nodiscard]] inline std::vector<YolkArc> yolk_arcs(
    const std::vector<core::types::Point2d>& w) {
  const std::size_t n = w.size();
  std::vector<double> angles;
  angles.reserve(n * (n - 1));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double dx = w[j].x() - w[i].x();
      const double dy = w[j].y() - w[i].y();
      if (dx == 0.0 && dy == 0.0) continue;  // identical voters
      const double a = std::atan2(dy, dx);
      angles.push_back(yolk_wrap_angle(a + 0.5 * std::numbers::pi));
      angles.push_back(yolk_wrap_angle(a - 0.5 * std::numbers::pi));
    }
  }
  std::sort(angles.begin(), angles.end());
  angles.erase(std::unique(angles.begin(), angles.end()), angles.end());

  std::vector<YolkArc> raw;
  raw.reserve(angles.size());
  for (std::size_t k = 0; k < angles.size(); ++k) {
    const double a = angles[k];
    const double b =
        (k + 1 < angles.size()) ? angles[k + 1] : angles[0] + kYolkTwoPi;
    const double mid = 0.5 * (a + b);
    raw.push_back({a, b,
                   yolk_upper_median_voter(w, std::cos(mid), std::sin(mid)),
                   false});
  }

  std::vector<YolkArc> merged;
  for (const auto& arc : raw) {
    if (!merged.empty() && merged.back().voter == arc.voter) {
      merged.back().end = arc.end;
    } else {
      merged.push_back(arc);
    }
  }
  if (merged.size() > 1 && merged.front().voter == merged.back().voter) {
    merged.front().begin = merged.back().begin - kYolkTwoPi;
    merged.pop_back();
  }
  if (merged.size() <= 1) {
    const int voter = merged.empty() ? 0 : merged.front().voter;
    return {YolkArc{0.0, kYolkTwoPi, voter, true}};
  }
  return merged;
}

// Tovey (1992) Theorem 1 in two dimensions: the distance from c to the
// farthest median line is the largest of (a) the distances to the limiting
// median lines (the end points of the stretches) and (b) for each stretch
// whose voter v lies in a direction from c inside the stretch, the distance
// |v − c| to the line through v perpendicular to v − c (the line "swivels"
// with c). Cost O(number of stretches).
[[nodiscard]] inline YolkFarthest yolk_farthest_median_line(
    const std::vector<core::types::Point2d>& w,
    const std::vector<YolkArc>& arcs, double cx, double cy) {
  YolkFarthest best{-std::numeric_limits<double>::infinity(), 0.0, 0};
  auto consider = [&](double value, double theta, int voter) {
    if (value > best.distance) best = {value, theta, voter};
  };
  for (const auto& arc : arcs) {
    const auto& v = w[static_cast<std::size_t>(arc.voter)];
    const double dx = v.x() - cx;
    const double dy = v.y() - cy;
    const double len = std::hypot(dx, dy);
    const double phi = std::atan2(dy, dx);
    if (arc.full) {
      consider(len, phi, arc.voter);
      continue;
    }
    consider(std::cos(arc.begin) * dx + std::sin(arc.begin) * dy, arc.begin,
             arc.voter);
    consider(std::cos(arc.end) * dx + std::sin(arc.end) * dy, arc.end,
             arc.voter);
    if (len > 0.0 && yolk_angle_in_arc(phi, arc)) consider(len, phi, arc.voter);
  }
  return best;
}

[[nodiscard]] inline YolkCut yolk_cut(
    const std::vector<core::types::Point2d>& w, double theta, int voter) {
  const double ux = std::cos(theta);
  const double uy = std::sin(theta);
  const auto& v = w[static_cast<std::size_t>(voter)];
  return {ux, uy, ux * v.x() + uy * v.y()};
}

// Minimise r subject to r + u·c ≥ b for every cut, with c in a box and r ≥ 0.
// Solved exactly by CGAL's linear programming solver on the double inputs.
// Returns {cx, cy, r}.
[[nodiscard]] inline std::array<double, 3> yolk_solve_lp(
    const std::vector<YolkCut>& cuts, double box) {
  CGAL::Quadratic_program<double> lp(CGAL::LARGER, false, 0.0, false, 0.0);
  lp.set_l(0, true, -box);
  lp.set_u(0, true, box);
  lp.set_l(1, true, -box);
  lp.set_u(1, true, box);
  lp.set_l(2, true, 0.0);
  lp.set_c(2, 1.0);
  for (std::size_t i = 0; i < cuts.size(); ++i) {
    const int row = static_cast<int>(i);
    lp.set_a(0, row, cuts[i].ux);
    lp.set_a(1, row, cuts[i].uy);
    lp.set_a(2, row, 1.0);
    lp.set_b(row, cuts[i].b);
  }
  const auto sol = CGAL::solve_linear_program(lp, CGAL::Gmpzf());
  if (!sol.is_optimal()) {
    throw std::runtime_error(
        "yolk_2d: internal linear program had no optimal solution; this is a "
        "bug, please report it with the voter positions.");
  }
  auto it = sol.variable_values_begin();
  const double cx = CGAL::to_double(*it++);
  const double cy = CGAL::to_double(*it++);
  const double r = CGAL::to_double(*it);
  return {cx, cy, r};
}

// Minimise |c|² subject to u·c ≥ b − r_cap for every cut, with c in a box.
// Solved exactly by CGAL's quadratic programming solver. Returns {cx, cy}.
[[nodiscard]] inline std::array<double, 2> yolk_solve_qp(
    const std::vector<YolkCut>& cuts, double r_cap, double box) {
  CGAL::Quadratic_program<double> qp(CGAL::LARGER, false, 0.0, false, 0.0);
  qp.set_l(0, true, -box);
  qp.set_u(0, true, box);
  qp.set_l(1, true, -box);
  qp.set_u(1, true, box);
  qp.set_d(0, 0, 2.0);  // CGAL takes the entries of 2D: objective cx² + cy²
  qp.set_d(1, 1, 2.0);
  for (std::size_t i = 0; i < cuts.size(); ++i) {
    const int row = static_cast<int>(i);
    qp.set_a(0, row, cuts[i].ux);
    qp.set_a(1, row, cuts[i].uy);
    qp.set_b(row, cuts[i].b - r_cap);
  }
  const auto sol = CGAL::solve_quadratic_program(qp, CGAL::Gmpzf());
  if (!sol.is_optimal()) {
    throw std::runtime_error(
        "yolk_2d: internal quadratic program had no optimal solution; this "
        "is a bug, please report it with the voter positions.");
  }
  auto it = sol.variable_values_begin();
  const double cx = CGAL::to_double(*it++);
  const double cy = CGAL::to_double(*it);
  return {cx, cy};
}

}  // namespace detail

/**
 * @brief Compute the Yolk of a 2D voter configuration under simple majority.
 *
 * Definition (Tovey 1992, p. 261; Koehler 1992, p. 38): a median line is a
 * line whose two closed sides each contain at least half of the voter ideal
 * points. The Yolk is the smallest circle that meets every median line. This
 * is the definition for any number of voters. With an even number of voters
 * the median lines in each direction form a band between the two middle
 * voters, and the Yolk reaches both edges of the band.
 *
 * The Yolk is defined for Euclidean preferences and simple majority only.
 * No published source defines a supermajority Yolk, so any other threshold
 * is rejected (owner decision Q22).
 *
 * Method. For a direction u(θ) = (cos θ, sin θ) let h(θ) be the upper median
 * of the voter projections u(θ)·vᵢ (the (⌊n/2⌋+1)-th smallest). The distance
 * from a centre c to the farthest median line is
 *
 *     r(c) = max over θ in [0, 2π) of  h(θ) − u(θ)·c,
 *
 * which Tovey (1992) calls the radius of the c-centred yolk; it is convex in
 * c (Tovey, Lemma 1). r(c) is computed exactly with Tovey's Theorem 1: only
 * the limiting median lines (through two voters) and, for each voter v, the
 * line through v perpendicular to v − c need to be checked. The Yolk is the
 * minimum of r(c). It is found by the exchange method Tovey suggests
 * (p. 275): solve the linear program over the limiting median lines (the
 * "LP yolk" of McKelvey 1986), add the median line farthest from its centre,
 * and solve again. Each linear program gives a lower bound on the Yolk radius
 * and each centre gives an upper bound r(c); the method stops when the two
 * agree to 1e-12 of the voter spread. The linear and quadratic programs are
 * solved exactly by CGAL. The lower bound is what makes the answer checked:
 * unlike the LP yolk alone, which Stone and Tovey (1992) showed can be too
 * small, the returned radius is the true Yolk radius to that tolerance.
 *
 * Centre. With an odd number of voters the Yolk centre is unique (Tovey 1992,
 * p. 270, note 1). With an even number it can be a segment (Tovey's example:
 * the corners of a 2-by-1 rectangle). Then the centre reported is the one
 * closest to the mean of the voter ideal points (owner decision Q22). It is
 * found by a quadratic program over the minimisers of the solver's
 * cutting-plane model, so the reported radius stays within the certified
 * gap.
 *
 * Accuracy. The radius is certified to 1e-12 of the voter spread. The centre
 * is usually as accurate, but where the radius grows only with the square of
 * the distance from the centre (for example two voters on a circle whose
 * swivelling median lines meet the Yolk at the same tangent), the
 * certificate pins the centre only to about the square root of the gap,
 * roughly 1e-6 of the voter spread.
 *
 * Coordinates are first scaled by an exact power of two into (-1, 1), so
 * finite inputs near the largest double do not overflow, then shifted to the
 * voter mean and scaled by the largest distance from it; the result does not
 * depend on the coordinate scale.
 *
 * Cost: O(n³) to build the median-line structure, then a few dozen small
 * linear programs whose size is the number of limiting median lines.
 *
 * References:
 *   Tovey, C. A. (1992). "A polynomial-time algorithm for computing the yolk
 *     in fixed dimension." Mathematical Programming 57, 259–277.
 *   Stone, R. E. & Tovey, C. A. (1992). "Limiting median lines do not suffice
 *     to determine the yolk." Social Choice and Welfare 9, 33–35.
 *   Koehler, D. H. (1992). "Limiting median lines frequently determine the
 *     yolk: a rejoinder." Social Choice and Welfare 9, 37–41.
 *   McKelvey, R. D. (1986). "Covering, dominance, and institution-free
 *     properties of social choice." American Journal of Political Science
 *     30, 283–314.
 *
 * @param voter_ideals  At least 2 voter ideal points in 2D, all finite.
 * @param k             Majority threshold: any negative value or ⌊n/2⌋+1
 *                      (both mean simple majority).
 * @return              Yolk2d with centre and radius.
 * @throws std::invalid_argument if n < 2, a coordinate is not finite, or k is
 *         not simple majority.
 * @throws std::runtime_error if the solver fails to reach its tolerance (a
 *         bug; the message asks for a report).
 */
[[nodiscard]] inline Yolk2d yolk_2d(
    const std::vector<core::types::Point2d>& voter_ideals, int k = -1) {
  const int n = static_cast<int>(voter_ideals.size());
  if (n < 2) {
    throw std::invalid_argument(
        "yolk_2d: the Yolk needs at least 2 voter ideal points (got " +
        std::to_string(n) + "). Pass two or more voters.");
  }
  for (int i = 0; i < n; ++i) {
    const auto& v = voter_ideals[static_cast<std::size_t>(i)];
    if (!std::isfinite(v.x()) || !std::isfinite(v.y())) {
      throw std::invalid_argument(
          "yolk_2d: voter " + std::to_string(i) +
          " has a coordinate that is not a finite number. Pass finite "
          "coordinates for every voter.");
    }
  }
  const int simple = n / 2 + 1;
  if (k >= 0 && k != simple) {
    throw std::invalid_argument(
        "yolk_2d: the Yolk is defined for simple majority only (k = " +
        std::to_string(simple) + " for " + std::to_string(n) +
        " voters); got k = " + std::to_string(k) +
        ". No published source defines a supermajority Yolk. Pass k = -1 "
        "for simple majority.");
  }

  // First scale by an exact power of two so every coordinate lies in
  // (-1, 1): sums below cannot overflow, even for coordinates near the
  // largest double. Then shift to the mean and scale by the largest distance
  // from it.
  double max_abs = 0.0;
  for (const auto& v : voter_ideals) {
    max_abs = std::max({max_abs, std::abs(v.x()), std::abs(v.y())});
  }
  if (max_abs == 0.0) {
    return Yolk2d{voter_ideals[0], 0.0};  // all voters at the origin
  }
  int exponent = 0;
  (void)std::frexp(max_abs, &exponent);  // max_abs < 2^exponent
  std::vector<core::types::Point2d> u;
  u.reserve(voter_ideals.size());
  for (const auto& v : voter_ideals) {
    u.emplace_back(std::ldexp(v.x(), -exponent), std::ldexp(v.y(), -exponent));
  }
  double mx = 0.0, my = 0.0;
  for (const auto& v : u) {
    mx += v.x();
    my += v.y();
  }
  mx /= n;
  my /= n;
  double scale = 0.0;
  for (const auto& v : u) {
    scale = std::max(scale, std::hypot(v.x() - mx, v.y() - my));
  }
  if (!(scale > 0.0)) {
    return Yolk2d{voter_ideals[0], 0.0};  // all voters at one point
  }
  std::vector<core::types::Point2d> w;
  w.reserve(u.size());
  for (const auto& v : u) {
    w.emplace_back((v.x() - mx) / scale, (v.y() - my) / scale);
  }

  const auto arcs = detail::yolk_arcs(w);
  if (arcs.size() == 1 && arcs.front().full) {
    // One voter is the median in every direction: every median line passes
    // through that voter, so the Yolk is that point with radius 0.
    return Yolk2d{voter_ideals[static_cast<std::size_t>(arcs.front().voter)],
                  0.0};
  }

  // Every voter lies within distance 1 of the origin (the mean). Every median
  // line meets the voters' convex hull, so the Yolk radius is at most the
  // hull's diameter (2), and the Yolk centre is within that radius of the
  // hull. A box of half-width 4 therefore contains the Yolk centre and never
  // binds at the optimum, so each linear program's value is a valid lower
  // bound on the Yolk radius.
  constexpr double kBox = 4.0;
  constexpr double kGapTol = 1e-12;      // certified radius gap (scaled units)
  constexpr double kModelSlack = 1e-13;  // even-n centre choice (scaled)
  constexpr int kMaxSteps = 1000;

  std::vector<detail::YolkCut> cuts;
  cuts.reserve(arcs.size() + 64);
  for (const auto& arc : arcs) {
    cuts.push_back(detail::yolk_cut(w, arc.begin, arc.voter));
  }

  double best_r = std::numeric_limits<double>::infinity();
  double best_x = 0.0, best_y = 0.0;
  bool converged = false;
  for (int step = 0; step < kMaxSteps; ++step) {
    const auto lp = detail::yolk_solve_lp(cuts, kBox);
    const auto far = detail::yolk_farthest_median_line(w, arcs, lp[0], lp[1]);
    if (far.distance < best_r) {
      best_r = far.distance;
      best_x = lp[0];
      best_y = lp[1];
    }
    if (best_r - lp[2] <= kGapTol) {
      converged = true;
      break;
    }
    cuts.push_back(detail::yolk_cut(w, far.theta, far.voter));
  }
  if (!converged) {
    throw std::runtime_error(
        "yolk_2d: the solver did not reach its accuracy target in " +
        std::to_string(kMaxSteps) +
        " steps; this is a bug, please report it with the voter positions.");
  }

  double cx = best_x, cy = best_y;
  double r = best_r;
  if (n % 2 == 0) {
    // The set of Yolk centres may be a segment: report the one closest to the
    // voter mean (the origin here). The candidates are the minimisers of the
    // cutting-plane model (the maximum of the cuts), not the centres whose
    // true radius is within a tolerance of the minimum. The true radius can
    // grow with the square of the distance from a unique centre, so a radius
    // tolerance t would let the centre move by about sqrt(t); the model is a
    // maximum of planes and grows in proportion to the distance, so its
    // minimisers stay within about kModelSlack of the true centres. Every
    // true Yolk centre minimises the model too (the model is below the true
    // radius and its minimum equals the Yolk radius to kGapTol). A model
    // minimiser is accepted once its true radius is within kGapTol of the
    // Yolk radius; otherwise the cut it violates is added and the model
    // solved again.
    converged = false;
    for (int step = 0; step < kMaxSteps; ++step) {
      const auto lp = detail::yolk_solve_lp(cuts, kBox);
      const auto qp = detail::yolk_solve_qp(cuts, lp[2] + kModelSlack, kBox);
      const auto far = detail::yolk_farthest_median_line(w, arcs, qp[0], qp[1]);
      if (far.distance <= best_r + kGapTol) {
        cx = qp[0];
        cy = qp[1];
        r = far.distance;
        converged = true;
        break;
      }
      cuts.push_back(detail::yolk_cut(w, far.theta, far.voter));
    }
    if (!converged) {
      throw std::runtime_error(
          "yolk_2d: the centre choice for an even number of voters did not "
          "converge in " +
          std::to_string(kMaxSteps) +
          " steps; this is a bug, please report it with the voter positions.");
    }
  }

  return Yolk2d{core::types::Point2d(std::ldexp(mx + scale * cx, exponent),
                                     std::ldexp(my + scale * cy, exponent)),
                std::ldexp(std::max(0.0, scale * r), exponent)};
}

// ---------------------------------------------------------------------------
// C3 — Yolk radius convenience function
// ---------------------------------------------------------------------------

/**
 * @brief Compute the Yolk radius for a 2D voter configuration.
 *
 * Same as yolk_2d(voter_ideals, k).radius. A radius of 0 means the median
 * lines share a common point, which is then a majority Condorcet point.
 *
 * @param voter_ideals  At least 2 voter ideal points in 2D, all finite.
 * @param k             Majority threshold: any negative value or ⌊n/2⌋+1
 *                      (both mean simple majority).
 * @return              Yolk radius (≥ 0).
 * @throws std::invalid_argument under the same conditions as yolk_2d.
 */
[[nodiscard]] inline double yolk_radius(
    const std::vector<core::types::Point2d>& voter_ideals, int k = -1) {
  return yolk_2d(voter_ideals, k).radius;
}

}  // namespace socialchoicelab::geometry
