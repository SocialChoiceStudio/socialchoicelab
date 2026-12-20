// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// test_yolk.cpp — GTest suite for yolk.h (C1: quantile_lines_2d;
//                                          C2: yolk_2d; C3: yolk_radius).
//
// Tests cover:
//   - Correct line count (one per pair of distinct voters).
//   - Known k-quantile lines for specific configurations.
//   - Simple majority and supermajority thresholds for the quantile lines.
//   - Error handling (n < 2, k out of range, non-finite voters, a Yolk
//     threshold other than simple majority).
//   - Distance helper (distance_to_line).
//   - The Yolk: incircles of triangles, published examples (Koehler 1992,
//     Tovey 1992), even numbers of voters, invariance, large coordinates,
//     duplicate voters, and agreement with a copy of Tovey's (1992) exact
//     enumeration algorithm.
//
// Theoretical grounding:
//   Feld, Grofman & Miller (1988) "Centripetal Forces in Spatial Voting".
//   Under simple majority for n=3 voters, each voter is the "median" for a
//   range of directions, and exactly 3 distinct critical-direction k-quantile
//   lines exist (one per voter pair).

#include <gtest/gtest.h>
#include <socialchoicelab/geometry/yolk.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <string>
#include <vector>

using socialchoicelab::core::types::Point2d;
using socialchoicelab::geometry::distance_to_line;
using socialchoicelab::geometry::limiting_quantile_lines_2d;
using socialchoicelab::geometry::Line2E;
using socialchoicelab::geometry::quantile_lines_2d;
using socialchoicelab::geometry::quantile_lines_2d_annotated;
using socialchoicelab::geometry::QuantileLine2d;
using socialchoicelab::geometry::Yolk2d;
using socialchoicelab::geometry::yolk_2d;
using socialchoicelab::geometry::yolk_radius;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Signed distance from numeric point to CGAL line, via double conversion.
static double dist(const Point2d& p, const Line2E& line) {
  return socialchoicelab::geometry::distance_to_line(p, line);
}

// ---------------------------------------------------------------------------
// Line count
// ---------------------------------------------------------------------------

TEST(QuantileLines, LineCount_TwoVoters) {
  // n=2: 2*(2-1)/2 = 1 line.
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0)};
  auto lines = quantile_lines_2d(voters);
  EXPECT_EQ(static_cast<int>(lines.size()), 1);
}

TEST(QuantileLines, LineCount_ThreeVoters) {
  // n=3: 3*(3-1)/2 = 3 lines (one per voter pair).
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(0.5, 1.0)};
  auto lines = quantile_lines_2d(voters);
  EXPECT_EQ(static_cast<int>(lines.size()), 3);
}

TEST(QuantileLines, LineCount_FiveVoters) {
  // n=5: 5*(5-1)/2 = 10 lines.
  std::vector<Point2d> voters = {
    Point2d(0.0, 0.0),  Point2d(1.0, 0.0),  Point2d(0.5, 1.0),
    Point2d(-0.5, 0.5), Point2d(0.3, -0.4),
  };
  auto lines = quantile_lines_2d(voters);
  EXPECT_EQ(static_cast<int>(lines.size()), 10);
}

// ---------------------------------------------------------------------------
// Known median lines — two voters
// ---------------------------------------------------------------------------

// With 2 voters and k=1 (any preference), the k-quantile line at the critical
// direction e ⊥ (p2 − p1) passes through the 1st projection value.
// Voters: A=(0,0), B=(1,0). Direction e ⊥ (1,0) = (0,1).
// Projections onto (0,1): A→0, B→0. k=1: proj = 0. Line: y = 0.
TEST(QuantileLines, TwoVoters_Horizontal_K1) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0)};
  auto lines = quantile_lines_2d(voters, /*k=*/1);
  ASSERT_EQ(lines.size(), 1u);
  // Line is y = 0: distance from (0.5, 0) = 0; from (0.5, 1) = 1.
  EXPECT_NEAR(dist(Point2d(0.5, 0.0), lines[0]), 0.0, 1e-10);
  EXPECT_NEAR(dist(Point2d(0.5, 1.0), lines[0]), 1.0, 1e-10);
}

// With 2 voters and k=2, the k-quantile line passes through the 2nd (higher)
// projection value — same result as k=1 since both voters project to 0.
TEST(QuantileLines, TwoVoters_Horizontal_K2) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0)};
  auto lines = quantile_lines_2d(voters, /*k=*/2);
  ASSERT_EQ(lines.size(), 1u);
  EXPECT_NEAR(dist(Point2d(0.5, 0.0), lines[0]), 0.0, 1e-10);
}

// ---------------------------------------------------------------------------
// Right-triangle voters — known median lines
// ---------------------------------------------------------------------------
// Voters: A=(0,0), B=(1,0), C=(0,1). n=3, k=2 (simple majority).
// Pair (A,B): dv=(1,0), normal=(0,1). Projections onto (0,1): 0,0,1.
//   k=2: proj=0. Line: y=0.
// Pair (A,C): dv=(0,1), normal=(-1,0). Projections onto (-1,0): 0,-1,0.
//   sorted: -1,0,0. k=2: proj=0. Line: -x=0, i.e. x=0.
// Pair (B,C): dv=(-1,1), normal=(-1,-1). Projections onto (-1,-1): 0,-1,-1.
//   sorted: -1,-1,0. k=2: proj=-1. Line: -x-y=-1, i.e. x+y=1.

TEST(QuantileLines, RightTriangle_MedianLines) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(0.0, 1.0)};
  auto lines = quantile_lines_2d(voters);  // k=-1 → simple majority k=2
  ASSERT_EQ(lines.size(), 3u);

  // Each of the 3 known median lines must be present (as one of the 3 lines).
  // Test by checking that known "on-line" points are at distance ≈ 0 from
  // exactly one line, and known "off-line" points are at the expected distance.

  // Known lines (up to sign/order):
  //   L1: y = 0        — passes through A=(0,0) and B=(1,0).
  //   L2: x = 0        — passes through A=(0,0) and C=(0,1).
  //   L3: x + y = 1    — passes through B=(1,0) and C=(0,1).

  auto near_zero = [](double v) { return std::abs(v) < 1e-9; };

  bool found_L1 = false, found_L2 = false, found_L3 = false;
  for (const auto& line : lines) {
    bool on_A_and_B = near_zero(dist(Point2d(0.0, 0.0), line)) &&
                      near_zero(dist(Point2d(1.0, 0.0), line));
    bool on_A_and_C = near_zero(dist(Point2d(0.0, 0.0), line)) &&
                      near_zero(dist(Point2d(0.0, 1.0), line));
    bool on_B_and_C = near_zero(dist(Point2d(1.0, 0.0), line)) &&
                      near_zero(dist(Point2d(0.0, 1.0), line));
    if (on_A_and_B) found_L1 = true;
    if (on_A_and_C) found_L2 = true;
    if (on_B_and_C) found_L3 = true;
  }
  EXPECT_TRUE(found_L1) << "Missing L1: y=0 (through A and B)";
  EXPECT_TRUE(found_L2) << "Missing L2: x=0 (through A and C)";
  EXPECT_TRUE(found_L3) << "Missing L3: x+y=1 (through B and C)";
}

// ---------------------------------------------------------------------------
// Supermajority changes which voter is at the k-th quantile
// ---------------------------------------------------------------------------

// Voters: A=(0,0), B=(1,0), C=(3,0) — collinear on x-axis.
// Pair (A,C): dv=(3,0), normal=(0,3) ∝ (0,1).
// Projections onto (0,1): all 0 (everyone on x-axis).
// k=2 (simple majority of 3): proj=0 → line y=0.
// k=3 (unanimity): proj=0 → still line y=0 (all projections are 0).
// So the line y=0 appears for all k on this collinear case.
TEST(QuantileLines, CollinearVoters_AlwaysYAxis) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(3.0, 0.0)};
  for (int k : {1, 2, 3}) {
    auto lines = quantile_lines_2d(voters, k);
    ASSERT_EQ(lines.size(), 3u);
    // Every line must pass through some point on the x-axis (y=0).
    for (const auto& line : lines) {
      // All voters on x-axis project to 0 in any vertical direction,
      // so all critical lines are horizontal (y = constant).
      // The point (0.5, 0) should be on or near every such line.
      EXPECT_NEAR(dist(Point2d(0.5, 0.0), line), 0.0, 1e-9)
          << "Line is not y=0 for collinear voters (k=" << k << ")";
    }
  }
}

// Voters: A=(0,0), B=(1,0), C=(3,0), D=(5,0) — 4 voters on x-axis.
// Simple majority k=3: 3rd of 4 projections.
// Pair (A,D): dv=(5,0), normal=(0,5) ∝ (0,1).
//   Projections onto (0,1): 0,0,0,0 → k=3: 0. Line y=0.
// All pairs give the same: all voters project to 0 in (0,1) direction → y=0.
TEST(QuantileLines, FourCollinearVoters_AllLinesHorizontal) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(3.0, 0.0), Point2d(5.0, 0.0)};
  auto lines = quantile_lines_2d(voters);  // k=3 (simple majority of 4)
  ASSERT_EQ(lines.size(), 6u);             // C(4,2)=6
  for (const auto& line : lines) {
    EXPECT_NEAR(dist(Point2d(2.0, 0.0), line), 0.0, 1e-9)
        << "Line is not y=0 for collinear voters";
  }
}

// ---------------------------------------------------------------------------
// Supermajority: k=n (unanimity) pushes k-quantile line to outermost voter
// ---------------------------------------------------------------------------

// Voters: A=(0,0), B=(2,0), C=(4,0). In vertical critical direction (0,1),
// all project to 0. But for pair (A,B): dv=(2,0), normal=(0,2) ∝ (0,1) →
// same as above. For pair (A,C): same. For pair (B,C): same.
// This collinear case is degenerate. Use a 2D layout instead.

// Voters: A=(0,0), B=(2,0), C=(0,2). n=3.
// Pair (A,B): dv=(2,0), normal=(0,2). Projections onto (0,2): 0,0,4.
//   k=1: proj=0 → y=0 (multiplied by 2, so line 0x + 2y = 0 → y=0).
//   k=2: proj=0 → y=0.
//   k=3: proj=4 → 2y=4 → y=2 (line through C=(0,2)).
// The pair (A,B) line is picked by its voter indices, so a k that is handled
// wrongly changes the asserted coefficients (S04c-003).
TEST(QuantileLines, Unanimity_ShiftsLineToOutermostVoter) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(2.0, 0.0),
                                 Point2d(0.0, 2.0)};
  auto ab_line = [&](int k) {
    for (const auto& ql : quantile_lines_2d_annotated(voters, k)) {
      if (ql.voter_i == 0 && ql.voter_j == 1) return ql.line;
    }
    ADD_FAILURE() << "no line for pair (A, B) at k = " << k;
    return Line2E(0, 1, 0);
  };
  for (int k : {1, 2, 3}) {
    const Line2E l = ab_line(k);
    // The line is a·x + b·y + c = 0 with a = 0, b = 2.
    EXPECT_TRUE(CGAL::is_zero(l.a())) << "k = " << k;
    EXPECT_DOUBLE_EQ(CGAL::to_double(l.b()), 2.0) << "k = " << k;
    const double y_line = -CGAL::to_double(l.c()) / 2.0;
    EXPECT_DOUBLE_EQ(y_line, k == 3 ? 2.0 : 0.0) << "k = " << k;
  }
}

// ---------------------------------------------------------------------------
// Distance helper
// ---------------------------------------------------------------------------

TEST(DistanceToLine, Horizontal_Line_Y0) {
  // Line: y = 0 (represented as 0x + 1y + 0 = 0).
  Line2E line(0, 1, 0);
  EXPECT_NEAR(dist(Point2d(3.0, 5.0), line), 5.0, 1e-10);
  EXPECT_NEAR(dist(Point2d(-1.0, 0.0), line), 0.0, 1e-10);
  EXPECT_NEAR(dist(Point2d(0.0, -3.0), line), 3.0, 1e-10);
}

TEST(DistanceToLine, Diagonal_Line_XPlusY_Equals_1) {
  // Line: x + y = 1, i.e. x + y − 1 = 0.
  Line2E line(1, 1, -1);
  // Distance from origin = 1/sqrt(2).
  EXPECT_NEAR(dist(Point2d(0.0, 0.0), line), 1.0 / std::sqrt(2.0), 1e-10);
  // Points on the line: (0.5, 0.5), (1, 0), (0, 1).
  EXPECT_NEAR(dist(Point2d(0.5, 0.5), line), 0.0, 1e-10);
  EXPECT_NEAR(dist(Point2d(1.0, 0.0), line), 0.0, 1e-10);
}

// ---------------------------------------------------------------------------
// Error handling
// ---------------------------------------------------------------------------

TEST(QuantileLines, ThrowsOnSingleVoter) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0)};
  EXPECT_THROW(quantile_lines_2d(voters), std::invalid_argument);
}

TEST(QuantileLines, ThrowsOnEmptyVoters) {
  std::vector<Point2d> voters;
  EXPECT_THROW(quantile_lines_2d(voters), std::invalid_argument);
}

TEST(QuantileLines, ThrowsOnKOutOfRange) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0)};
  EXPECT_THROW(quantile_lines_2d(voters, 3), std::invalid_argument);
  EXPECT_THROW(quantile_lines_2d(voters, 0), std::invalid_argument);
}

// ===========================================================================
// C2: Yolk computation  (yolk_2d)
// C3: Yolk radius        (yolk_radius)
//
// Expected values come from three independent places:
//   - elementary geometry (for 3 voters the Yolk is the triangle's incircle,
//     because the three limiting median lines are the sides and every other
//     median line passes through a vertex inside its angle);
//   - published examples (Koehler 1992, p. 38, Fig. 1; Tovey 1992, p. 270);
//   - a direct copy of Tovey's (1992) exact enumeration algorithm
//     (Theorem 2 and Corollary 2), written below in this file. It shares no
//     code with yolk_2d.
// ===========================================================================

namespace {

constexpr double kPi = 3.14159265358979323846;

// Incircle of a triangle: centre = (a·A + b·B + c·C)/(a+b+c), where a is the
// length of the side opposite A; radius = area / semi-perimeter.
struct Circle {
  double x, y, r;
};
Circle incircle(const Point2d& A, const Point2d& B, const Point2d& C) {
  const double a = std::hypot(B.x() - C.x(), B.y() - C.y());
  const double b = std::hypot(A.x() - C.x(), A.y() - C.y());
  const double c = std::hypot(A.x() - B.x(), A.y() - B.y());
  const double p = a + b + c;
  const double area = 0.5 * std::abs((B.x() - A.x()) * (C.y() - A.y()) -
                                     (C.x() - A.x()) * (B.y() - A.y()));
  return {(a * A.x() + b * B.x() + c * C.x()) / p,
          (a * A.y() + b * B.y() + c * C.y()) / p, area / (0.5 * p)};
}

// ---------------------------------------------------------------------------
// Tovey (1992) reference implementation
// ---------------------------------------------------------------------------

// A median line has at least half the voters on each closed side (Tovey
// 1992, p. 261). The tolerance treats voters within 1e-9 of the line as on it.
bool tovey_is_median(const std::vector<Point2d>& V, double px, double py,
                     double p0) {
  const double n = static_cast<double>(V.size());
  int ge = 0, le = 0;
  for (const auto& v : V) {
    const double s = px * v.x() + py * v.y() - p0;
    if (s >= -1e-9) ++ge;
    if (s <= 1e-9) ++le;
  }
  return ge >= n / 2.0 && le >= n / 2.0;
}

// Corollary 1: the radius of the e-centred yolk is the distance from e to the
// farthest determining median line. In 2D the determining lines are the lines
// through two voters and, for each voter v, the line through v perpendicular
// to v − e.
double tovey_radius_at(const std::vector<Point2d>& V, double ex, double ey) {
  double best = 0.0;
  const std::size_t n = V.size();
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double dx = V[j].x() - V[i].x(), dy = V[j].y() - V[i].y();
      const double len = std::hypot(dx, dy);
      if (len == 0.0) continue;
      const double px = -dy / len, py = dx / len;
      const double p0 = px * V[i].x() + py * V[i].y();
      if (tovey_is_median(V, px, py, p0)) {
        best = std::max(best, std::abs(px * ex + py * ey - p0));
      }
    }
  }
  for (const auto& v : V) {
    const double dx = v.x() - ex, dy = v.y() - ey;
    const double len = std::hypot(dx, dy);
    if (len == 0.0) continue;
    const double px = dx / len, py = dy / len;
    if (tovey_is_median(V, px, py, px * v.x() + py * v.y())) {
      best = std::max(best, len);
    }
  }
  return best;
}

// An "affine hull" of 1 voter (a point) or 2 voters (a line n·x = c, |n|=1).
struct Hull {
  bool is_point;
  double x, y;       // the point
  double nx, ny, c;  // the line
};

// Points on the line a·x = b (a ≠ 0) with |x − q| = s0·(n0·x − c0) ≥ 0.
void tovey_line_quad(double ax, double ay, double b, const Hull& L0, double s0,
                     double qx, double qy, std::vector<Point2d>& out) {
  const double na = std::hypot(ax, ay);
  if (na < 1e-12) return;
  const double x0 = ax * b / (na * na), y0 = ay * b / (na * na);
  const double dx = -ay / na, dy = ax / na;
  const double R0 = s0 * (L0.nx * x0 + L0.ny * y0 - L0.c);
  const double R1 = s0 * (L0.nx * dx + L0.ny * dy);
  const double gx = x0 - qx, gy = y0 - qy;
  const double A2 = 1.0 - R1 * R1;
  const double A1 = 2.0 * (gx * dx + gy * dy) - 2.0 * R0 * R1;
  const double A0 = gx * gx + gy * gy - R0 * R0;
  std::vector<double> ts;
  if (std::abs(A2) < 1e-14) {
    if (std::abs(A1) > 1e-14) ts.push_back(-A0 / A1);
  } else {
    const double disc = A1 * A1 - 4.0 * A2 * A0;
    if (disc < -1e-14) return;
    const double sq = std::sqrt(std::max(disc, 0.0));
    ts.push_back((-A1 + sq) / (2.0 * A2));
    ts.push_back((-A1 - sq) / (2.0 * A2));
  }
  for (double t : ts) {
    if (R0 + R1 * t >= -1e-12) out.emplace_back(x0 + t * dx, y0 + t * dy);
  }
}

// Theorem 2: every point equally far from three hulls.
void tovey_equidistant(const Hull& h1, const Hull& h2, const Hull& h3,
                       std::vector<Point2d>& out) {
  std::vector<const Hull*> pts, lns;
  for (const Hull* h : {&h1, &h2, &h3}) (h->is_point ? pts : lns).push_back(h);
  if (pts.size() == 3) {
    // Circumcentre.
    const double ax = 2 * (pts[1]->x - pts[0]->x),
                 ay = 2 * (pts[1]->y - pts[0]->y);
    const double bx = 2 * (pts[2]->x - pts[0]->x),
                 by = 2 * (pts[2]->y - pts[0]->y);
    const double r1 = pts[1]->x * pts[1]->x + pts[1]->y * pts[1]->y -
                      pts[0]->x * pts[0]->x - pts[0]->y * pts[0]->y;
    const double r2 = pts[2]->x * pts[2]->x + pts[2]->y * pts[2]->y -
                      pts[0]->x * pts[0]->x - pts[0]->y * pts[0]->y;
    const double det = ax * by - ay * bx;
    if (std::abs(det) > 1e-12) {
      out.emplace_back((r1 * by - ay * r2) / det, (ax * r2 - r1 * bx) / det);
    }
    return;
  }
  const int nl = static_cast<int>(lns.size());
  for (int mask = 0; mask < (1 << nl); ++mask) {
    auto sgn = [&](int i) { return ((mask >> i) & 1) ? -1.0 : 1.0; };
    if (nl == 3) {
      // s_i (n_i·x − c_i) = r for i = 0, 1, 2: three linear equations.
      double M[3][3], rhs[3];
      for (int i = 0; i < 3; ++i) {
        M[i][0] = sgn(i) * lns[i]->nx;
        M[i][1] = sgn(i) * lns[i]->ny;
        M[i][2] = -1.0;
        rhs[i] = sgn(i) * lns[i]->c;
      }
      const double det = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
                         M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
                         M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
      if (std::abs(det) < 1e-12) continue;
      auto det_with = [&](int col) {
        double A[3][3];
        for (int i = 0; i < 3; ++i)
          for (int j = 0; j < 3; ++j) A[i][j] = (j == col) ? rhs[i] : M[i][j];
        return A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1]) -
               A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0]) +
               A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
      };
      out.emplace_back(det_with(0) / det, det_with(1) / det);
    } else if (nl == 2) {
      const Hull& L0 = *lns[0];
      const Hull& L1 = *lns[1];
      const double ax = sgn(0) * L0.nx - sgn(1) * L1.nx;
      const double ay = sgn(0) * L0.ny - sgn(1) * L1.ny;
      const double b = sgn(0) * L0.c - sgn(1) * L1.c;
      tovey_line_quad(ax, ay, b, L0, sgn(0), pts[0]->x, pts[0]->y, out);
    } else {
      const Hull& L0 = *lns[0];
      const double ax = 2 * (pts[1]->x - pts[0]->x);
      const double ay = 2 * (pts[1]->y - pts[0]->y);
      const double b = pts[1]->x * pts[1]->x + pts[1]->y * pts[1]->y -
                       pts[0]->x * pts[0]->x - pts[0]->y * pts[0]->y;
      tovey_line_quad(ax, ay, b, L0, sgn(0), pts[0]->x, pts[0]->y, out);
    }
  }
}

// Theorem 2 (with the even-n midpoints) and Corollary 2: the Yolk centre is
// among the candidate points; the Yolk is the candidate with the smallest
// e-centred radius.
Circle tovey_yolk(const std::vector<Point2d>& V) {
  std::vector<Hull> hulls;
  for (const auto& v : V) hulls.push_back({true, v.x(), v.y(), 0, 0, 0});
  for (std::size_t i = 0; i < V.size(); ++i) {
    for (std::size_t j = i + 1; j < V.size(); ++j) {
      const double dx = V[j].x() - V[i].x(), dy = V[j].y() - V[i].y();
      const double len = std::hypot(dx, dy);
      if (len == 0.0) continue;
      const double nx = -dy / len, ny = dx / len;
      hulls.push_back({false, 0, 0, nx, ny, nx * V[i].x() + ny * V[i].y()});
    }
  }
  std::vector<Point2d> E;
  const std::size_t H = hulls.size();
  for (std::size_t a = 0; a < H; ++a)
    for (std::size_t b = a + 1; b < H; ++b)
      for (std::size_t c = b + 1; c < H; ++c)
        tovey_equidistant(hulls[a], hulls[b], hulls[c], E);
  if (V.size() % 2 == 0) {
    for (std::size_t a = 0; a < H; ++a) {
      for (std::size_t b = a + 1; b < H; ++b) {
        const Hull& p = hulls[a].is_point ? hulls[a] : hulls[b];
        const Hull& q = hulls[a].is_point ? hulls[b] : hulls[a];
        if (!p.is_point) continue;  // two lines: no unique midpoint
        if (q.is_point) {
          E.emplace_back(0.5 * (p.x + q.x), 0.5 * (p.y + q.y));
        } else {
          const double s = q.nx * p.x + q.ny * p.y - q.c;
          E.emplace_back(p.x - 0.5 * s * q.nx, p.y - 0.5 * s * q.ny);
        }
      }
    }
  }
  Circle best{0, 0, std::numeric_limits<double>::infinity()};
  for (const auto& e : E) {
    if (!std::isfinite(e.x()) || !std::isfinite(e.y())) continue;
    const double r = tovey_radius_at(V, e.x(), e.y());
    if (r < best.r - 1e-12) best = {e.x(), e.y(), r};
  }
  return best;
}

// Portable pseudo-random coordinates in [-1, 1): std::mt19937 output is
// fixed by the standard, unlike the standard distributions.
std::vector<Point2d> random_voters(std::mt19937& gen, int n) {
  auto u = [&] {
    return 2.0 * (static_cast<double>(gen()) / 4294967296.0) - 1.0;
  };
  std::vector<Point2d> v;
  for (int i = 0; i < n; ++i) {
    const double x = u();
    v.emplace_back(x, u());
  }
  return v;
}

}  // namespace

// ---------------------------------------------------------------------------
// Error handling
// ---------------------------------------------------------------------------

TEST(Yolk2d, ThrowsOnSingleVoter) {
  std::vector<Point2d> voters = {Point2d(0.5, 0.5)};
  EXPECT_THROW((void)yolk_2d(voters), std::invalid_argument);
}

TEST(Yolk2d, ThrowsOnEmptyVoters) {
  std::vector<Point2d> voters;
  EXPECT_THROW((void)yolk_2d(voters), std::invalid_argument);
}

TEST(YolkRadius, ThrowsOnSingleVoter) {
  std::vector<Point2d> voters = {Point2d(0.5, 0.5)};
  EXPECT_THROW((void)yolk_radius(voters), std::invalid_argument);
}

TEST(Yolk2d, ThrowsOnNonFiniteVoter) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  EXPECT_THROW((void)yolk_2d({Point2d(0, 0), Point2d(nan, 1), Point2d(1, 0)}),
               std::invalid_argument);
  EXPECT_THROW((void)yolk_2d({Point2d(0, 0), Point2d(1, inf), Point2d(1, 0)}),
               std::invalid_argument);
}

// Owner decision Q22: no published source defines a supermajority Yolk.
TEST(Yolk2d, RejectsThresholdOtherThanSimpleMajority) {
  std::vector<Point2d> voters = {Point2d(0, 0), Point2d(4, 0), Point2d(0, 3)};
  for (int k : {0, 1, 3, 4}) {
    try {
      (void)yolk_2d(voters, k);
      ADD_FAILURE() << "k = " << k << " should be rejected";
    } catch (const std::invalid_argument& e) {
      const std::string msg = e.what();
      EXPECT_NE(msg.find("yolk_2d"), std::string::npos) << msg;
      EXPECT_NE(msg.find("simple majority"), std::string::npos) << msg;
      EXPECT_NE(msg.find("k = " + std::to_string(k)), std::string::npos) << msg;
    }
  }
  // k = 2 is simple majority for 3 voters; it equals the default.
  const Yolk2d a = yolk_2d(voters, 2);
  const Yolk2d b = yolk_2d(voters);
  EXPECT_EQ(a.radius, b.radius);
  EXPECT_EQ(a.center.x(), b.center.x());
  EXPECT_EQ(a.center.y(), b.center.y());
}

// ---------------------------------------------------------------------------
// Radius 0: a majority Condorcet point
// ---------------------------------------------------------------------------

TEST(Yolk2d, AllVotersAtOnePoint_RadiusZero) {
  std::vector<Point2d> voters(4, Point2d(2.5, -1.0));
  const Yolk2d y = yolk_2d(voters);
  EXPECT_EQ(y.radius, 0.0);
  EXPECT_EQ(y.center.x(), 2.5);
  EXPECT_EQ(y.center.y(), -1.0);
}

// Voters (0,0), (0.5,0), (1,0): every median line passes through (0.5, 0).
TEST(Yolk2d, CollinearMedian_RadiusZeroAtMedianVoter) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(0.5, 0.0),
                                 Point2d(1.0, 0.0)};
  const Yolk2d y = yolk_2d(voters);
  EXPECT_NEAR(y.radius, 0.0, 1e-12);
  EXPECT_NEAR(y.center.x(), 0.5, 1e-12);
  EXPECT_NEAR(y.center.y(), 0.0, 1e-12);
}

// Plott symmetry: a voter at (0,0) with the others paired across it.
TEST(Yolk2d, PlottSymmetry_RadiusZeroAtCentreVoter) {
  std::vector<Point2d> voters = {Point2d(0.3, 0.2), Point2d(1.3, 0.2),
                                 Point2d(-0.7, 0.2), Point2d(0.3, 2.2),
                                 Point2d(0.3, -1.8)};
  const Yolk2d y = yolk_2d(voters);
  EXPECT_NEAR(y.radius, 0.0, 1e-12);
  EXPECT_NEAR(y.center.x(), 0.3, 1e-12);
  EXPECT_NEAR(y.center.y(), 0.2, 1e-12);
}

// ---------------------------------------------------------------------------
// Three voters: the Yolk is the incircle
// ---------------------------------------------------------------------------

TEST(Yolk2d, Triangles_YolkIsIncircle) {
  const double sqrt3 = std::sqrt(3.0);
  const std::vector<std::vector<Point2d>> triangles = {
    {Point2d(0, 0), Point2d(4, 0), Point2d(0, 3)},   // 3-4-5: (1,1), r = 1
    {Point2d(0, 0), Point2d(8, 0), Point2d(0, 6)},   // 6-8-10: (2,2), r = 2
    {Point2d(0, 0), Point2d(10, 0), Point2d(0, 1)},  // thin 10-by-1
    {Point2d(0, 0), Point2d(10, 0), Point2d(1, 1)},  // obtuse, flat
    {Point2d(0, 0), Point2d(1, 0), Point2d(0.5, sqrt3 / 2)},  // equilateral
  };
  for (const auto& t : triangles) {
    const Circle want = incircle(t[0], t[1], t[2]);
    const Yolk2d y = yolk_2d(t);
    EXPECT_NEAR(y.radius, want.r, 1e-9);
    EXPECT_NEAR(y.center.x(), want.x, 1e-9);
    EXPECT_NEAR(y.center.y(), want.y, 1e-9);
  }
  // The hand values for the first two (owner decision Q14's test case).
  const Yolk2d y345 = yolk_2d(triangles[0]);
  EXPECT_NEAR(y345.radius, 1.0, 1e-12);
  EXPECT_NEAR(y345.center.x(), 1.0, 1e-12);
  EXPECT_NEAR(y345.center.y(), 1.0, 1e-12);
  const Yolk2d y6810 = yolk_2d(triangles[1]);
  EXPECT_NEAR(y6810.radius, 2.0, 1e-12);
  EXPECT_NEAR(y6810.center.x(), 2.0, 1e-12);
  EXPECT_NEAR(y6810.center.y(), 2.0, 1e-12);
}

// Coordinates near 3e7 (S03b-004): the old solver returned NaN here.
TEST(Yolk2d, LargeCoordinates_FiniteAndCorrect) {
  const double o = 3e7;
  std::vector<Point2d> voters = {Point2d(o, o), Point2d(o + 4, o),
                                 Point2d(o, o + 3)};
  const Yolk2d y = yolk_2d(voters);
  ASSERT_TRUE(std::isfinite(y.radius));
  EXPECT_NEAR(y.radius, 1.0, 1e-6);
  EXPECT_NEAR(y.center.x(), o + 1.0, 1e-6);
  EXPECT_NEAR(y.center.y(), o + 1.0, 1e-6);

  std::vector<Point2d> wide = {Point2d(0, 0), Point2d(4e7, 0), Point2d(0, 3e7)};
  const Yolk2d w = yolk_2d(wide);
  EXPECT_NEAR(w.radius / 1e7, 1.0, 1e-9);
  EXPECT_NEAR(w.center.x() / 1e7, 1.0, 1e-9);
  EXPECT_NEAR(w.center.y() / 1e7, 1.0, 1e-9);
}

// Finite coordinates near the largest double must not overflow while the
// solver shifts and scales them (PR #16 review).
TEST(Yolk2d, HugeFiniteCoordinates_NoOverflow) {
  const Yolk2d two = yolk_2d({Point2d(1e308, 0.0), Point2d(1e308, 1e308)});
  ASSERT_TRUE(std::isfinite(two.radius));
  EXPECT_NEAR(two.radius / 5e307, 1.0, 1e-12);
  EXPECT_NEAR(two.center.x() / 1e308, 1.0, 1e-12);
  EXPECT_NEAR(two.center.y() / 5e307, 1.0, 1e-12);

  const Yolk2d tri =
      yolk_2d({Point2d(0.0, 0.0), Point2d(4e307, 0.0), Point2d(0.0, 3e307)});
  ASSERT_TRUE(std::isfinite(tri.radius));
  EXPECT_NEAR(tri.radius / 1e307, 1.0, 1e-9);
  EXPECT_NEAR(tri.center.x() / 1e307, 1.0, 1e-9);
  EXPECT_NEAR(tri.center.y() / 1e307, 1.0, 1e-9);
}

// ---------------------------------------------------------------------------
// Published examples
// ---------------------------------------------------------------------------

// Koehler (1992), p. 38 and Fig. 1: seven voters whose LP yolk (the "maximum
// radius circle", centre (2.407, 1.699)) is not the Yolk, because a median
// line through x3 = (2.40, 2.00) misses it (the Stone–Tovey anomaly). The
// Yolk must be larger than the LP yolk.
TEST(Yolk2d, Koehler1992_StoneToveyAnomaly) {
  const std::vector<Point2d> voters = {Point2d(0.80, 3.40), Point2d(2.10, 0.90),
                                       Point2d(2.40, 2.00), Point2d(2.50, 3.70),
                                       Point2d(2.60, 0.20), Point2d(2.90, 0.70),
                                       Point2d(4.00, 3.50)};
  const Yolk2d y = yolk_2d(voters);
  EXPECT_GT(y.radius, 0.2240 + 0.02) << "the LP yolk is not the Yolk here";
  const Circle ref = tovey_yolk(voters);
  EXPECT_NEAR(y.radius, ref.r, 1e-9);
  EXPECT_NEAR(y.center.x(), ref.x, 1e-7);
  EXPECT_NEAR(y.center.y(), ref.y, 1e-7);
  // Regression values (agree with the Tovey reference above).
  EXPECT_NEAR(y.radius, 0.252882257932, 1e-9);
  EXPECT_NEAR(y.center.x(), 2.405888580, 1e-7);
  EXPECT_NEAR(y.center.y(), 1.747186310, 1e-7);
  // The Yolk circle passes through x3: the median line that decides it is
  // the one through x3 perpendicular to x3 − centre.
  EXPECT_NEAR(std::hypot(2.40 - y.center.x(), 2.00 - y.center.y()), y.radius,
              1e-9);
}

// Koehler's LP yolk itself: the first linear program of the solver, over the
// limiting median lines only, reproduces his published centre (2.407, 1.699)
// (footnote 1, p. 38). The same footnote prints the radius as 0.2290, which
// disagrees with that centre: the farthest of the nine limiting median lines
// from (2.407, 1.699) is 0.2244 away, and the smallest circle meeting them all
// has radius 0.22398 (checked independently of this solver). A likely cause is
// that the printed ideal points are rounded to two decimals; the paper does
// not say. This test pins the value computed from the printed points.
TEST(Yolk2d, Koehler1992_LpYolkMatchesPublishedValue) {
  namespace d = socialchoicelab::geometry::detail;
  const std::vector<Point2d> V = {Point2d(0.80, 3.40), Point2d(2.10, 0.90),
                                  Point2d(2.40, 2.00), Point2d(2.50, 3.70),
                                  Point2d(2.60, 0.20), Point2d(2.90, 0.70),
                                  Point2d(4.00, 3.50)};
  const auto arcs = d::yolk_arcs(V);
  std::vector<d::YolkCut> cuts;
  for (const auto& a : arcs) cuts.push_back(d::yolk_cut(V, a.begin, a.voter));
  const auto lp = d::yolk_solve_lp(cuts, 100.0);
  EXPECT_NEAR(lp[0], 2.407, 0.0005);
  EXPECT_NEAR(lp[1], 1.699, 0.0005);
  EXPECT_NEAR(lp[2], 0.22398, 0.00001);
}

// Tovey (1992), p. 270: four voters at the corners of a 2-by-1 rectangle.
// Every point (1, α), 0 ≤ α ≤ 1, is a Yolk centre, with radius 1. The
// centre reported is the one closest to the voter mean (owner decision
// Q22): (1, 0.5).
TEST(Yolk2d, Tovey1992_RectangleCentreClosestToMean) {
  const std::vector<Point2d> voters = {Point2d(0, 0), Point2d(2, 0),
                                       Point2d(0, 1), Point2d(2, 1)};
  const Yolk2d y = yolk_2d(voters);
  EXPECT_NEAR(y.radius, 1.0, 1e-9);
  EXPECT_NEAR(y.center.x(), 1.0, 1e-8);
  EXPECT_NEAR(y.center.y(), 0.5, 1e-8);
  // Other points of the centre segment have the same radius (Tovey's claim),
  // so the tie is real and the rule is needed.
  EXPECT_NEAR(tovey_radius_at(voters, 1.0, 0.1), 1.0, 1e-12);
  EXPECT_NEAR(tovey_radius_at(voters, 1.0, 0.9), 1.0, 1e-12);
}

// Six voters symmetric about the line x = 1, with mean (1, 4/3). The set of
// Yolk centres is convex and symmetric about x = 1, so the centre closest to
// the mean lies on x = 1. The reported centre must be a Yolk centre there.
TEST(Yolk2d, EvenVoters_CentreIsAYolkCentre) {
  const std::vector<Point2d> voters = {Point2d(0, 0), Point2d(2, 0),
                                       Point2d(0, 1), Point2d(2, 1),
                                       Point2d(0, 3), Point2d(2, 3)};
  const Yolk2d y = yolk_2d(voters);
  const Circle ref = tovey_yolk(voters);
  EXPECT_NEAR(y.radius, ref.r, 1e-9);
  EXPECT_NEAR(tovey_radius_at(voters, y.center.x(), y.center.y()), ref.r, 1e-9);
  EXPECT_NEAR(y.center.x(), 1.0, 1e-8);
}

// An even number of voters with a unique Yolk centre whose radius grows only
// with the square of the distance from it: (-1,0), (1,0), (-2,0.5), (2,0.5)
// have the Yolk centre (0,0) and radius 1 (the circle through (-1,0) and
// (1,0)). The voter mean is (0, 0.25); the centre must not be pulled towards
// it (PR #16 review). The radius is certified to 1e-12 of the voter spread
// (here 2.06), so it is within 3e-12. Moving the centre by y raises the
// radius only by about y²/2, so the certificate pins the centre to about
// sqrt(2 · 2e-12) ≈ 2e-6; the old rule moved it by about 2e-5.
TEST(Yolk2d, EvenVoters_UniqueCentreNotPulledTowardsMean) {
  const std::vector<Point2d> voters = {Point2d(-1, 0), Point2d(1, 0),
                                       Point2d(-2, 0.5), Point2d(2, 0.5)};
  const Yolk2d y = yolk_2d(voters);
  EXPECT_NEAR(y.radius, 1.0, 3e-12);
  EXPECT_NEAR(y.center.x(), 0.0, 1e-9);
  EXPECT_NEAR(y.center.y(), 0.0, 2e-6);
  const Circle ref = tovey_yolk(voters);
  EXPECT_NEAR(ref.r, 1.0, 1e-9);
  EXPECT_NEAR(ref.y, 0.0, 1e-9);
}

// ---------------------------------------------------------------------------
// Even numbers of voters: both edges of the median band (owner decision Q22)
// ---------------------------------------------------------------------------

// Two voters: every line through either voter is a median line, so the Yolk
// must contain both: it is the circle on the segment as diameter.
TEST(Yolk2d, TwoVoters_CircleOnSegment) {
  const Yolk2d y = yolk_2d({Point2d(1, 2), Point2d(5, 5)});
  EXPECT_NEAR(y.radius, 2.5, 1e-9);
  EXPECT_NEAR(y.center.x(), 3.0, 1e-8);
  EXPECT_NEAR(y.center.y(), 3.5, 1e-8);
}

// Reflecting every voter through the origin cannot change the Yolk radius.
// The old solver used one edge of each band and failed this for n = 6 and 8
// (S04c-002).
TEST(Yolk2d, Invariance_ReflectionTranslationRotationPermutationScale) {
  std::mt19937 gen(20261219u);
  for (int n : {4, 5, 6, 7, 8}) {
    for (int rep = 0; rep < 4; ++rep) {
      const auto V = random_voters(gen, n);
      const Yolk2d base = yolk_2d(V);
      const double tol = 1e-9 * std::max(1.0, base.radius);

      std::vector<Point2d> refl, moved, rot, perm, scaled;
      const double c = std::cos(0.7), s = std::sin(0.7);
      for (const auto& v : V) {
        refl.emplace_back(-v.x(), -v.y());
        moved.emplace_back(v.x() + 12.5, v.y() - 7.25);
        rot.emplace_back(c * v.x() - s * v.y(), s * v.x() + c * v.y());
        scaled.emplace_back(3.0 * v.x(), 3.0 * v.y());
      }
      perm.assign(V.rbegin(), V.rend());

      const Yolk2d yr = yolk_2d(refl);
      EXPECT_NEAR(yr.radius, base.radius, tol) << "reflection, n = " << n;
      EXPECT_NEAR(yr.center.x(), -base.center.x(), 1e-7);
      EXPECT_NEAR(yr.center.y(), -base.center.y(), 1e-7);
      const Yolk2d ym = yolk_2d(moved);
      EXPECT_NEAR(ym.radius, base.radius, tol) << "translation, n = " << n;
      EXPECT_NEAR(ym.center.x(), base.center.x() + 12.5, 1e-7);
      EXPECT_NEAR(ym.center.y(), base.center.y() - 7.25, 1e-7);
      EXPECT_NEAR(yolk_2d(rot).radius, base.radius, tol)
          << "rotation, n = " << n;
      const Yolk2d yp = yolk_2d(perm);
      EXPECT_NEAR(yp.radius, base.radius, tol) << "permutation, n = " << n;
      EXPECT_NEAR(yp.center.x(), base.center.x(), 1e-7);
      EXPECT_NEAR(yp.center.y(), base.center.y(), 1e-7);
      EXPECT_NEAR(yolk_2d(scaled).radius, 3.0 * base.radius, 3.0 * tol)
          << "scale, n = " << n;
    }
  }
}

// ---------------------------------------------------------------------------
// Against Tovey's exact algorithm
// ---------------------------------------------------------------------------

TEST(Yolk2d, MatchesToveyEnumeration_RandomConfigurations) {
  std::mt19937 gen(7u);
  for (int trial = 0; trial < 30; ++trial) {
    const int n = 3 + trial % 6;  // 3 to 8 voters
    const auto V = random_voters(gen, n);
    const Yolk2d y = yolk_2d(V);
    const Circle ref = tovey_yolk(V);
    EXPECT_NEAR(y.radius, ref.r, 1e-9) << "trial " << trial << ", n = " << n;
    // The reported circle meets every median line (independent check).
    EXPECT_NEAR(tovey_radius_at(V, y.center.x(), y.center.y()), y.radius, 1e-9)
        << "trial " << trial;
    if (n % 2 == 1) {  // unique centre for odd n (Tovey 1992, p. 270)
      EXPECT_NEAR(y.center.x(), ref.x, 1e-7) << "trial " << trial;
      EXPECT_NEAR(y.center.y(), ref.y, 1e-7) << "trial " << trial;
    }
  }
}

// No other point has a smaller radius than the reported centre.
TEST(Yolk2d, NoProbePointBeatsTheCentre) {
  std::mt19937 gen(11u);
  for (int n : {9, 10, 15, 20}) {
    const auto V = random_voters(gen, n);
    const Yolk2d y = yolk_2d(V);
    std::mt19937 probe_gen(static_cast<unsigned>(n));
    auto u = [&] {
      return 2.0 * (static_cast<double>(probe_gen()) / 4294967296.0) - 1.0;
    };
    for (int i = 0; i < 300; ++i) {
      const double scale = (i < 150) ? 1.0 : 0.01;  // far and near probes
      const double px = y.center.x() + scale * u();
      const double py = y.center.y() + scale * u();
      EXPECT_GE(tovey_radius_at(V, px, py), y.radius - 1e-9) << "n = " << n;
    }
  }
}

// The exact farthest-line evaluation agrees with a dense scan of directions.
TEST(Yolk2d, FarthestMedianLineMatchesDenseScan) {
  namespace d = socialchoicelab::geometry::detail;
  std::mt19937 gen(3u);
  for (int n : {3, 4, 7, 10}) {
    const auto V = random_voters(gen, n);
    const auto arcs = d::yolk_arcs(V);
    for (int probe = 0; probe < 5; ++probe) {
      const double cx = 0.3 * probe - 0.6, cy = 0.1 * probe;
      const double exact =
          d::yolk_farthest_median_line(V, arcs, cx, cy).distance;
      double dense = 0.0;
      const int steps = 200000;
      std::vector<double> proj(static_cast<std::size_t>(n));
      for (int t = 0; t < steps; ++t) {
        const double th = 2.0 * kPi * t / steps;
        const double ux = std::cos(th), uy = std::sin(th);
        for (int i = 0; i < n; ++i) {
          proj[static_cast<std::size_t>(i)] =
              ux * V[static_cast<std::size_t>(i)].x() +
              uy * V[static_cast<std::size_t>(i)].y();
        }
        std::nth_element(proj.begin(), proj.begin() + n / 2, proj.end());
        dense = std::max(
            dense, proj[static_cast<std::size_t>(n / 2)] - (ux * cx + uy * cy));
      }
      EXPECT_GE(exact, dense - 1e-12) << "n = " << n;
      // A scan with step 3e-5 rad can miss a corner by up to about 3e-5·|v−c|.
      EXPECT_LE(exact, dense + 1e-4) << "n = " << n;
      EXPECT_NEAR(tovey_radius_at(V, cx, cy), exact, 1e-9) << "n = " << n;
    }
  }
}

// ---------------------------------------------------------------------------
// Duplicate voters (S02b-011)
// ---------------------------------------------------------------------------

TEST(Yolk2d, DuplicateVoters) {
  const std::vector<Point2d> V = {Point2d(0, 0), Point2d(0, 0), Point2d(1, 0),
                                  Point2d(0, 1), Point2d(1, 1)};
  const Yolk2d y = yolk_2d(V);
  const Circle ref = tovey_yolk(V);
  EXPECT_NEAR(y.radius, ref.r, 1e-9);
  EXPECT_NEAR(y.center.x(), ref.x, 1e-7);
  EXPECT_NEAR(y.center.y(), ref.y, 1e-7);
  // A duplicate voter counts twice: the result differs from the same
  // configuration with the duplicate removed.
  const Yolk2d distinct =
      yolk_2d({Point2d(0, 0), Point2d(1, 0), Point2d(0, 1), Point2d(1, 1)});
  EXPECT_GT(std::abs(y.radius - distinct.radius) +
                std::abs(y.center.x() - distinct.center.x()),
            1e-3)
      << "the duplicate voter must count";
}

TEST(QuantileLines, DuplicateVoters_NoDegenerateLines) {
  const std::vector<Point2d> V = {Point2d(0, 0), Point2d(0, 0), Point2d(1, 0),
                                  Point2d(0, 1), Point2d(1, 1)};
  const auto lines = quantile_lines_2d(V);
  EXPECT_EQ(lines.size(), 9u) << "10 pairs minus the identical pair";
  for (const auto& l : lines) {
    EXPECT_FALSE(CGAL::is_zero(l.a()) && CGAL::is_zero(l.b()));
  }
  const auto annotated = quantile_lines_2d_annotated(V);
  EXPECT_EQ(annotated.size(), 9u);
  for (const auto& ql : annotated) {
    EXPECT_FALSE(ql.voter_i == 0 && ql.voter_j == 1);
  }
  for (const auto& l : limiting_quantile_lines_2d(V)) {
    EXPECT_FALSE(CGAL::is_zero(l.a()) && CGAL::is_zero(l.b()));
  }
}

// ---------------------------------------------------------------------------
// Larger configurations: finishes, and the result is a checked Yolk
// ---------------------------------------------------------------------------

TEST(Yolk2d, FiftyVoters_FinishesAndIsCertified) {
  std::mt19937 gen(50u);
  const auto V = random_voters(gen, 50);
  const Yolk2d y = yolk_2d(V);
  EXPECT_GT(y.radius, 0.0);
  EXPECT_NEAR(tovey_radius_at(V, y.center.x(), y.center.y()), y.radius, 1e-9);
}

// ---------------------------------------------------------------------------
// C3: yolk_radius convenience wrapper produces the same value as yolk_2d
// ---------------------------------------------------------------------------

TEST(YolkRadius, MatchesYolk2d) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(0.5, std::sqrt(3.0) / 2.0)};
  Yolk2d y = yolk_2d(voters);
  double r = yolk_radius(voters);
  EXPECT_DOUBLE_EQ(r, y.radius)
      << "yolk_radius convenience function must return the same value as "
         "yolk_2d.radius";
}

// ===========================================================================
// C1b: Annotated and limiting k-quantile lines
// ===========================================================================

// ---------------------------------------------------------------------------
// Right-triangle: n=3, k=2 → all 3 critical-direction lines are limiting
// (each pair's common projection IS the median).
// ---------------------------------------------------------------------------

TEST(AnnotatedLines, RightTriangle_AllLimiting) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(0.0, 1.0)};
  auto annotated = quantile_lines_2d_annotated(voters);
  ASSERT_EQ(annotated.size(), 3u);
  for (const auto& ql : annotated) {
    EXPECT_TRUE(ql.is_limiting)
        << "For n=3 right-triangle with k=2, every critical-direction line "
           "should be limiting (pair "
        << ql.voter_i << "," << ql.voter_j << ")";
  }
}

TEST(AnnotatedLines, RightTriangle_VoterPairIndices) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(0.0, 1.0)};
  auto annotated = quantile_lines_2d_annotated(voters);
  ASSERT_EQ(annotated.size(), 3u);
  EXPECT_EQ(annotated[0].voter_i, 0);
  EXPECT_EQ(annotated[0].voter_j, 1);
  EXPECT_EQ(annotated[1].voter_i, 0);
  EXPECT_EQ(annotated[1].voter_j, 2);
  EXPECT_EQ(annotated[2].voter_i, 1);
  EXPECT_EQ(annotated[2].voter_j, 2);
}

// ---------------------------------------------------------------------------
// Laing-Olmsted-Bear 5-voter: 10 lines total, 6 limiting, 4 non-limiting
// ---------------------------------------------------------------------------

TEST(AnnotatedLines, LaingOlmstedBear_LimitingCount) {
  std::vector<Point2d> voters = {
    Point2d(20.8, 79.6),    // P1
    Point2d(100.4, 69.2),   // P2
    Point2d(121.2, 115.2),  // P3
    Point2d(100.4, 6.4),    // P4
    Point2d(7.2, 20.0),     // P5
  };
  auto annotated = quantile_lines_2d_annotated(voters);
  ASSERT_EQ(annotated.size(), 10u);

  int n_limiting = 0;
  for (const auto& ql : annotated) {
    if (ql.is_limiting) ++n_limiting;
  }
  EXPECT_EQ(n_limiting, 6)
      << "Laing-Olmsted-Bear should have exactly 6 limiting median lines";
}

TEST(AnnotatedLines, LaingOlmstedBear_LimitingPairs) {
  std::vector<Point2d> voters = {
    Point2d(20.8, 79.6),    // P1=0
    Point2d(100.4, 69.2),   // P2=1
    Point2d(121.2, 115.2),  // P3=2
    Point2d(100.4, 6.4),    // P4=3
    Point2d(7.2, 20.0),     // P5=4
  };
  auto annotated = quantile_lines_2d_annotated(voters);

  // Expected limiting pairs: (0,1),(0,3),(1,2),(1,3),(1,4),(2,4)
  auto is_pair = [](const QuantileLine2d& ql, int a, int b) {
    return ql.voter_i == a && ql.voter_j == b;
  };

  for (const auto& ql : annotated) {
    bool expected_limiting = is_pair(ql, 0, 1) || is_pair(ql, 0, 3) ||
                             is_pair(ql, 1, 2) || is_pair(ql, 1, 3) ||
                             is_pair(ql, 1, 4) || is_pair(ql, 2, 4);
    EXPECT_EQ(ql.is_limiting, expected_limiting)
        << "Pair (" << ql.voter_i << "," << ql.voter_j << ") limiting flag "
        << "should be " << expected_limiting;
  }
}

TEST(AnnotatedLines, LimitingLines_PassThroughBothVoters) {
  std::vector<Point2d> voters = {
    Point2d(20.8, 79.6), Point2d(100.4, 69.2), Point2d(121.2, 115.2),
    Point2d(100.4, 6.4), Point2d(7.2, 20.0),
  };
  auto annotated = quantile_lines_2d_annotated(voters);

  for (const auto& ql : annotated) {
    double d_i = dist(voters[static_cast<std::size_t>(ql.voter_i)], ql.line);
    double d_j = dist(voters[static_cast<std::size_t>(ql.voter_j)], ql.line);
    if (ql.is_limiting) {
      EXPECT_NEAR(d_i, 0.0, 1e-8)
          << "Limiting line for pair (" << ql.voter_i << "," << ql.voter_j
          << ") should pass through voter " << ql.voter_i;
      EXPECT_NEAR(d_j, 0.0, 1e-8)
          << "Limiting line for pair (" << ql.voter_i << "," << ql.voter_j
          << ") should pass through voter " << ql.voter_j;
    }
  }
}

TEST(AnnotatedLines, NonLimitingLines_DoNotPassThroughBoth) {
  std::vector<Point2d> voters = {
    Point2d(20.8, 79.6), Point2d(100.4, 69.2), Point2d(121.2, 115.2),
    Point2d(100.4, 6.4), Point2d(7.2, 20.0),
  };
  auto annotated = quantile_lines_2d_annotated(voters);

  for (const auto& ql : annotated) {
    if (ql.is_limiting) continue;
    double d_i = dist(voters[static_cast<std::size_t>(ql.voter_i)], ql.line);
    double d_j = dist(voters[static_cast<std::size_t>(ql.voter_j)], ql.line);
    bool both_on = (d_i < 1e-8) && (d_j < 1e-8);
    EXPECT_FALSE(both_on)
        << "Non-limiting line for pair (" << ql.voter_i << "," << ql.voter_j
        << ") should NOT pass through both voters of the pair";
  }
}

// ---------------------------------------------------------------------------
// limiting_quantile_lines_2d convenience wrapper
// ---------------------------------------------------------------------------

TEST(LimitingLines, ConvenienceWrapper_ReturnsOnlyLimiting) {
  std::vector<Point2d> voters = {
    Point2d(20.8, 79.6), Point2d(100.4, 69.2), Point2d(121.2, 115.2),
    Point2d(100.4, 6.4), Point2d(7.2, 20.0),
  };
  auto limiting = limiting_quantile_lines_2d(voters);
  EXPECT_EQ(static_cast<int>(limiting.size()), 6);
}

TEST(LimitingLines, RightTriangle_AllThreeReturned) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0), Point2d(1.0, 0.0),
                                 Point2d(0.0, 1.0)};
  auto limiting = limiting_quantile_lines_2d(voters);
  EXPECT_EQ(static_cast<int>(limiting.size()), 3);
}

// ---------------------------------------------------------------------------
// Error handling for annotated/limiting functions
// ---------------------------------------------------------------------------

TEST(AnnotatedLines, ThrowsOnSingleVoter) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0)};
  EXPECT_THROW(quantile_lines_2d_annotated(voters), std::invalid_argument);
}

TEST(LimitingLines, ThrowsOnSingleVoter) {
  std::vector<Point2d> voters = {Point2d(0.0, 0.0)};
  EXPECT_THROW(limiting_quantile_lines_2d(voters), std::invalid_argument);
}
