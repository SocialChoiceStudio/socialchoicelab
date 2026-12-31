// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// test_c_api.cpp — GTest suite for the scs_api C boundary.
//
// All calls use only the types and functions declared in scs_api.h
// (C types: plain structs, raw pointers, int, double, etc.).
// No C++ core headers are included here.

#include <gtest/gtest.h>

#include <array>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "scs_api.h"  // NOLINT(build/include_subdir)

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static SCS_LossConfig make_quadratic(double sensitivity = 1.0) {
  SCS_LossConfig cfg{};
  cfg.loss_type = SCS_LOSS_QUADRATIC;
  cfg.sensitivity = sensitivity;
  cfg.max_loss = 1.0;
  cfg.steepness = 1.0;
  return cfg;
}

static SCS_LossConfig make_linear(double sensitivity = 1.0) {
  SCS_LossConfig cfg{};
  cfg.loss_type = SCS_LOSS_LINEAR;
  cfg.sensitivity = sensitivity;
  cfg.max_loss = 1.0;
  cfg.steepness = 1.0;
  return cfg;
}

static SCS_LossConfig make_gaussian(double max_loss = 1.0,
                                    double steepness = 1.0) {
  SCS_LossConfig cfg{};
  cfg.loss_type = SCS_LOSS_GAUSSIAN;
  cfg.sensitivity = 1.0;
  cfg.max_loss = max_loss;
  cfg.steepness = steepness;
  return cfg;
}

// ---------------------------------------------------------------------------
// Distance tests
// ---------------------------------------------------------------------------

TEST(CApi_Distance, EuclideanTrivial) {
  double ideal[2] = {0.0, 0.0};
  double alt[2] = {3.0, 4.0};
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  double d = 0.0;
  char err[256] = {};
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_NEAR(d, 5.0, 1e-12);
}

TEST(CApi_Distance, ManhattanUnit) {
  double ideal[2] = {1.0, 1.0};
  double alt[2] = {3.0, 5.0};
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MANHATTAN;
  dc.order_p = 1.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  double d = 0.0;
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_NEAR(d, 6.0, 1e-12);
}

TEST(CApi_Distance, ChebyshevUnit) {
  double ideal[2] = {0.0, 0.0};
  double alt[2] = {2.0, 5.0};
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_CHEBYSHEV;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  double d = 0.0;
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_NEAR(d, 5.0, 1e-12);
}

TEST(CApi_Distance, MinkowskiP3) {
  double ideal[2] = {0.0, 0.0};
  double alt[2] = {1.0, 0.0};
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MINKOWSKI;
  dc.order_p = 3.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  double d = 0.0;
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_NEAR(d, 1.0, 1e-12);
}

TEST(CApi_Distance, ErrorOnDimensionMismatch) {
  double ideal[2] = {0.0, 0.0};
  double alt[2] = {1.0, 1.0};
  double weights[3] = {1.0, 1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.salience_weights = weights;
  dc.n_weights = 3;  // mismatch: n_dims=2, n_weights=3

  double d = 0.0;
  char err[256] = {};
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, err, 256);
  EXPECT_NE(rc, SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_Distance, ErrorOnNullPointer) {
  SCS_DistanceConfig dc{};
  double d = 0.0;
  char err[256] = {};
  int rc = scs_calculate_distance(nullptr, nullptr, 2, &dc, &d, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

// ---------------------------------------------------------------------------
// Loss / utility tests
// ---------------------------------------------------------------------------

TEST(CApi_Loss, QuadraticAtIdeal) {
  SCS_LossConfig cfg = make_quadratic();
  double u = 0.0;
  int rc = scs_distance_to_utility(0.0, &cfg, &u, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_NEAR(u, 0.0, 1e-12);
}

TEST(CApi_Loss, LinearAtDistance2) {
  SCS_LossConfig cfg = make_linear(2.0);
  double u = 0.0;
  int rc = scs_distance_to_utility(3.0, &cfg, &u, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_NEAR(u, -6.0, 1e-12);
}

TEST(CApi_Loss, NormalizeUtilityRoundTrip) {
  SCS_LossConfig cfg = make_quadratic(1.0);
  // At distance=0 utility=0, at distance=1 utility=-1.
  // normalize_utility(-0.5, max_distance=1.0) should be 0.5.
  double u_raw = -0.5;
  double norm = 0.0;
  int rc = scs_normalize_utility(u_raw, 1.0, &cfg, &norm, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_NEAR(norm, 0.5, 1e-12);
}

TEST(CApi_Loss, ErrorOnNullConfig) {
  double u = 0.0;
  char err[256] = {};
  int rc = scs_distance_to_utility(1.0, nullptr, &u, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

// ---------------------------------------------------------------------------
// Level set 1D tests
// ---------------------------------------------------------------------------

TEST(CApi_LevelSet1d, TwoPointsQuadratic) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  // u = -d^2 = -1.0 → d = 1.0; weight=1 → points at ideal ± 1.
  double ideal = 3.0;
  double pts[2] = {0.0, 0.0};
  int n = 0;
  char err[256] = {};
  int rc = scs_level_set_1d(ideal, 1.0, -1.0, &lcfg, pts, &n, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(n, 2);
  EXPECT_NEAR(pts[0], 2.0, 1e-12);
  EXPECT_NEAR(pts[1], 4.0, 1e-12);
}

TEST(CApi_LevelSet1d, ZeroPointsUnreachable) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  // Utility > 0 is unreachable for quadratic (level_set returns {}).
  double pts[2] = {0.0, 0.0};
  int n = 99;
  int rc = scs_level_set_1d(0.0, 1.0, 1.0, &lcfg, pts, &n, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(n, 0);
}

TEST(CApi_LevelSet1d, ErrorOnNullPointer) {
  SCS_LossConfig lcfg = make_quadratic();
  int n = 0;
  char err[256] = {};
  int rc = scs_level_set_1d(0.0, 1.0, -1.0, &lcfg, nullptr, &n, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_IcInterval1d, MatchesThreeCallPath) {
  SCS_LossConfig lc = make_linear();
  static double w1[1] = {1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = w1;
  dc.n_weights = 1;
  double ideal = 2.0;
  double ref = 5.0;
  double pts_compound[2] = {0.0, 0.0};
  int n_c = 0;
  char err[256] = {};
  ASSERT_EQ(
      scs_ic_interval_1d(ideal, ref, &lc, &dc, pts_compound, &n_c, err, 256),
      SCS_OK)
      << err;

  double dist = 0.0;
  const double ia[1] = {ideal};
  const double ra[1] = {ref};
  ASSERT_EQ(scs_calculate_distance(ia, ra, 1, &dc, &dist, err, 256), SCS_OK)
      << err;
  double ul = 0.0;
  ASSERT_EQ(scs_distance_to_utility(dist, &lc, &ul, err, 256), SCS_OK) << err;
  double pts_seq[2] = {0.0, 0.0};
  int n_s = 0;
  ASSERT_EQ(scs_level_set_1d(ideal, w1[0], ul, &lc, pts_seq, &n_s, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(n_c, n_s);
  for (int i = 0; i < n_c; ++i) {
    EXPECT_NEAR(pts_compound[i], pts_seq[i], 1e-12) << "i=" << i;
  }
}

// Fix package F09: bad loss settings are an error, not an empty result
// (review findings S02a-005, S04a-005).
TEST(CApi_LevelSet1d, InvalidLossSettingsAreAnError) {
  double pts[2] = {0.0, 0.0};
  int n = 99;
  char err[256] = {};
  SCS_LossConfig lcfg = make_linear(-1.0);
  EXPECT_EQ(scs_level_set_1d(0.0, 1.0, -1.0, &lcfg, pts, &n, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_STREQ(err,
               "level_set_1d: sensitivity is -1, but linear loss needs a "
               "sensitivity that is finite and greater than 0.");

  err[0] = '\0';
  lcfg = make_gaussian(-2.0);
  EXPECT_EQ(scs_level_set_1d(0.0, 1.0, -0.5, &lcfg, pts, &n, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("max_loss is -2"), std::string::npos) << err;

  // A weight that is not > 0 is an error too.
  err[0] = '\0';
  lcfg = make_quadratic();
  EXPECT_EQ(scs_level_set_1d(0.0, 0.0, -1.0, &lcfg, pts, &n, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("salience weight is 0"), std::string::npos)
      << err;
}

TEST(CApi_LevelSet1d, GaussianUnreachableLevelIsStillEmpty) {
  SCS_LossConfig lcfg = make_gaussian(2.0);
  double pts[2] = {0.0, 0.0};
  int n = 99;
  char err[256] = {};
  // Gaussian utility never reaches -max_loss.
  EXPECT_EQ(scs_level_set_1d(0.0, 1.0, -2.0, &lcfg, pts, &n, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(n, 0);
  n = 99;
  EXPECT_EQ(scs_level_set_1d(0.0, 1.0, -1.0, &lcfg, pts, &n, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(n, 2);
}

// Fix package F09: the 1D curve is the reference point and its mirror image,
// for every loss type and however far the reference is (review finding
// S02a-004: Gaussian with reference 7 away used to return no points).
TEST(CApi_IcInterval1d, GaussianFarAndNearReference) {
  static double w1[1] = {2.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = w1;
  dc.n_weights = 1;
  SCS_LossConfig lc = make_gaussian();
  double pts[2] = {0.0, 0.0};
  int n = 0;
  char err[256] = {};
  ASSERT_EQ(scs_ic_interval_1d(0.0, 7.0, &lc, &dc, pts, &n, err, 256), SCS_OK)
      << err;
  ASSERT_EQ(n, 2);
  EXPECT_EQ(pts[0], -7.0);
  EXPECT_EQ(pts[1], 7.0);

  ASSERT_EQ(scs_ic_interval_1d(3.0, 3.0 - 1e-9, &lc, &dc, pts, &n, err, 256),
            SCS_OK)
      << err;
  ASSERT_EQ(n, 2);
  EXPECT_EQ(pts[0], 3.0 - 1e-9);
  EXPECT_NEAR(pts[1], 3.0 + 1e-9, 1e-15);

  ASSERT_EQ(scs_ic_interval_1d(3.0, 3.0, &lc, &dc, pts, &n, err, 256), SCS_OK)
      << err;
  ASSERT_EQ(n, 1);
  EXPECT_EQ(pts[0], 3.0);
}

TEST(CApi_IcInterval1d, InvalidSettingsAreAnError) {
  static double w1[1] = {1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = w1;
  dc.n_weights = 1;
  double pts[2] = {0.0, 0.0};
  int n = 0;
  char err[256] = {};
  SCS_LossConfig lc = make_linear(-1.0);
  EXPECT_EQ(scs_ic_interval_1d(0.0, 1.0, &lc, &dc, pts, &n, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_STREQ(err,
               "ic_interval_1d: sensitivity is -1, but linear loss needs a "
               "sensitivity that is finite and greater than 0.");

  lc = make_linear();
  err[0] = '\0';
  dc.distance_type = static_cast<SCS_DistanceType>(99);
  EXPECT_EQ(scs_ic_interval_1d(0.0, 1.0, &lc, &dc, pts, &n, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_STREQ(
      err,
      "scs_ic_interval_1d: dist_cfg->distance_type is 99, but it must be 0 "
      "(euclidean), 1 (manhattan), 2 (chebyshev) or 3 (minkowski).");

  err[0] = '\0';
  dc.distance_type = SCS_DIST_MINKOWSKI;
  dc.order_p = 0.5;
  EXPECT_EQ(scs_ic_interval_1d(0.0, 1.0, &lc, &dc, pts, &n, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(err[0], '\0');
}

// ---------------------------------------------------------------------------
// Level set 2D tests
// ---------------------------------------------------------------------------

TEST(CApi_LevelSet2d, EuclideanEqualWeightsIsCircle) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  SCS_LevelSet2d out{};
  char err[256] = {};
  // u = -d^2 = -4.0 → d = 2.0; equal weights → circle with radius 2.
  int rc = scs_level_set_2d(1.0, 2.0, -4.0, &lcfg, &dc, &out, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out.type, SCS_LEVEL_SET_CIRCLE);
  EXPECT_NEAR(out.center_x, 1.0, 1e-12);
  EXPECT_NEAR(out.center_y, 2.0, 1e-12);
  EXPECT_NEAR(out.param0, 2.0, 1e-12);
}

TEST(CApi_LevelSet2d, EuclideanUnequalWeightsIsEllipse) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  double weights[2] = {1.0, 2.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  SCS_LevelSet2d out{};
  char err[256] = {};
  int rc = scs_level_set_2d(0.0, 0.0, -1.0, &lcfg, &dc, &out, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out.type, SCS_LEVEL_SET_ELLIPSE);
  EXPECT_NEAR(out.param0, 1.0, 1e-12);  // r/w0 = 1/1
  EXPECT_NEAR(out.param1, 0.5, 1e-12);  // r/w1 = 1/2
}

TEST(CApi_LevelSet2d, ManhattanIsPolygon4Vertices) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MANHATTAN;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  SCS_LevelSet2d out{};
  int rc = scs_level_set_2d(0.0, 0.0, -1.0, &lcfg, &dc, &out, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(out.type, SCS_LEVEL_SET_POLYGON);
  EXPECT_EQ(out.n_vertices, 4);
}

TEST(CApi_LevelSet2d, ChebyshevIsPolygon4Vertices) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_CHEBYSHEV;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  SCS_LevelSet2d out{};
  int rc = scs_level_set_2d(0.0, 0.0, -1.0, &lcfg, &dc, &out, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(out.type, SCS_LEVEL_SET_POLYGON);
  EXPECT_EQ(out.n_vertices, 4);
}

TEST(CApi_LevelSet2d, MinkowskiP3IsSuperellipse) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MINKOWSKI;
  dc.order_p = 3.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  SCS_LevelSet2d out{};
  int rc = scs_level_set_2d(0.0, 0.0, -1.0, &lcfg, &dc, &out, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(out.type, SCS_LEVEL_SET_SUPERELLIPSE);
  EXPECT_NEAR(out.exponent_p, 3.0, 1e-12);
}

TEST(CApi_LevelSet2d, ErrorOnWrongWeightCount) {
  SCS_LossConfig lcfg = make_quadratic();
  double weights[3] = {1.0, 1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.salience_weights = weights;
  dc.n_weights = 3;

  SCS_LevelSet2d out{};
  char err[256] = {};
  int rc = scs_level_set_2d(0.0, 0.0, -1.0, &lcfg, &dc, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

// ---------------------------------------------------------------------------
// API version tests  (C0.1)
// ---------------------------------------------------------------------------

TEST(CApi_Version, ReturnsCompiledVersion) {
  int major = -1, minor = -1, patch = -1;
  char err[256] = {};
  int rc = scs_api_version(&major, &minor, &patch, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(major, SCS_API_VERSION_MAJOR);
  EXPECT_EQ(minor, SCS_API_VERSION_MINOR);
  EXPECT_EQ(patch, SCS_API_VERSION_PATCH);
}

TEST(CApi_Version, ErrorOnNullOutput) {
  char err[256] = {};
  int rc = scs_api_version(nullptr, nullptr, nullptr, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

// ---------------------------------------------------------------------------
// Error code distinctness tests  (C0.2)
// ---------------------------------------------------------------------------

TEST(CApi_ErrorCodes, AllDistinct) {
  EXPECT_NE(SCS_OK, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(SCS_OK, SCS_ERROR_INTERNAL);
  EXPECT_NE(SCS_OK, SCS_ERROR_BUFFER_TOO_SMALL);
  EXPECT_NE(SCS_OK, SCS_ERROR_OUT_OF_MEMORY);
  EXPECT_NE(SCS_ERROR_INVALID_ARGUMENT, SCS_ERROR_INTERNAL);
  EXPECT_NE(SCS_ERROR_INVALID_ARGUMENT, SCS_ERROR_BUFFER_TOO_SMALL);
  EXPECT_NE(SCS_ERROR_INTERNAL, SCS_ERROR_BUFFER_TOO_SMALL);
  EXPECT_NE(SCS_ERROR_BUFFER_TOO_SMALL, SCS_ERROR_OUT_OF_MEMORY);
}

TEST(CApi_ErrorCodes, SentinelValues) {
  EXPECT_EQ(SCS_OK, 0);
  EXPECT_EQ(SCS_ERROR_INVALID_ARGUMENT, 1);
  EXPECT_EQ(SCS_ERROR_INTERNAL, 2);
  EXPECT_EQ(SCS_ERROR_BUFFER_TOO_SMALL, 3);
  EXPECT_EQ(SCS_ERROR_OUT_OF_MEMORY, 4);
}

// ---------------------------------------------------------------------------
// SCS_PairwiseResult domain tests  (C0.3)
// ---------------------------------------------------------------------------

TEST(CApi_Pairwise, ConstantValues) {
  EXPECT_EQ(SCS_PAIRWISE_LOSS, static_cast<SCS_PairwiseResult>(-1));
  EXPECT_EQ(SCS_PAIRWISE_TIE, static_cast<SCS_PairwiseResult>(0));
  EXPECT_EQ(SCS_PAIRWISE_WIN, static_cast<SCS_PairwiseResult>(1));
}

TEST(CApi_Pairwise, AllDistinct) {
  EXPECT_NE(SCS_PAIRWISE_LOSS, SCS_PAIRWISE_TIE);
  EXPECT_NE(SCS_PAIRWISE_TIE, SCS_PAIRWISE_WIN);
  EXPECT_NE(SCS_PAIRWISE_LOSS, SCS_PAIRWISE_WIN);
}

// ---------------------------------------------------------------------------
// Level set → polygon sampling tests
// ---------------------------------------------------------------------------

TEST(CApi_ToPolygon, CircleSamples64) {
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_CIRCLE;
  ls.center_x = 0.0;
  ls.center_y = 0.0;
  ls.param0 = 1.0;

  constexpr int N = 64;
  double xy[2 * N] = {};
  int n = 0;
  char err[256] = {};
  int rc = scs_level_set_to_polygon(&ls, N, xy, N, &n, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(n, N);
  // Every sampled point should be ~1 unit from origin.
  for (int i = 0; i < n; ++i) {
    double rx = xy[2 * i];
    double ry = xy[2 * i + 1];
    EXPECT_NEAR(std::sqrt(rx * rx + ry * ry), 1.0, 1e-12) << "vertex " << i;
  }
}

TEST(CApi_ToPolygon, PolygonPassthroughVertices) {
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_POLYGON;
  ls.n_vertices = 4;
  ls.vertices[0] = 2.0;
  ls.vertices[1] = 0.0;
  ls.vertices[2] = 0.0;
  ls.vertices[3] = 2.0;
  ls.vertices[4] = -2.0;
  ls.vertices[5] = 0.0;
  ls.vertices[6] = 0.0;
  ls.vertices[7] = -2.0;

  double xy[8] = {};
  int n = 0;
  int rc = scs_level_set_to_polygon(&ls, 64, xy, 4, &n, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(n, 4);
  EXPECT_NEAR(xy[0], 2.0, 1e-12);
  EXPECT_NEAR(xy[1], 0.0, 1e-12);
}

TEST(CApi_ToPolygon, ErrorOnFewSamplesForSmoothShape) {
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_CIRCLE;
  ls.param0 = 1.0;

  double xy[20] = {};
  int n = 0;
  char err[256] = {};
  int rc = scs_level_set_to_polygon(&ls, 2, xy, 20, &n, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_ToPolygon, SizeQueryNullBuffer) {
  // Size-query mode: pass null buffer, receive required capacity in *out_n.
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_CIRCLE;
  ls.center_x = 0.0;
  ls.center_y = 0.0;
  ls.param0 = 1.0;

  constexpr int N = 32;
  int n = 0;
  char err[256] = {};
  int rc = scs_level_set_to_polygon(&ls, N, nullptr, 0, &n, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(n, N);
}

TEST(CApi_ToPolygon, BufferTooSmallReturnsError) {
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_CIRCLE;
  ls.center_x = 0.0;
  ls.center_y = 0.0;
  ls.param0 = 1.0;

  constexpr int N = 64;
  double xy[2 * 8] = {};  // only 8 pairs — far too small for 64 samples
  int n = 0;
  char err[256] = {};
  int rc = scs_level_set_to_polygon(&ls, N, xy, 8, &n, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_BUFFER_TOO_SMALL);
  // *out_n must report the required capacity so the caller can resize.
  EXPECT_EQ(n, N);
  EXPECT_GT(std::strlen(err), 0u);
}

// --- F11: scs_level_set_to_polygon checks the level set it is given ---
// (review findings S03a-003, S04e-005, S03a-011)

namespace {

SCS_LevelSet2d f11_polygon(int n_vertices) {
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_POLYGON;
  ls.n_vertices = n_vertices;
  const double v[8] = {2.0, 0.0, 0.0, 2.0, -2.0, 0.0, 0.0, -2.0};
  for (int i = 0; i < 8; ++i) ls.vertices[i] = v[i];
  return ls;
}

SCS_LevelSet2d f11_superellipse(double exponent_p) {
  SCS_LevelSet2d ls{};
  ls.type = SCS_LEVEL_SET_SUPERELLIPSE;
  ls.param0 = 1.0;
  ls.param1 = 1.0;
  ls.exponent_p = exponent_p;
  return ls;
}

// Runs the size query and the fill call; both must give `expected`. On an
// error the buffer must be untouched and the message must contain `needle`.
void f11_expect(const SCS_LevelSet2d& ls, int expected, const char* needle) {
  char err[256] = {};
  int n = -5;
  EXPECT_EQ(scs_level_set_to_polygon(&ls, 8, nullptr, 0, &n, err, 256),
            expected)
      << err;
  double xy[64];
  for (double& v : xy) v = -777.0;
  char err2[256] = {};
  EXPECT_EQ(scs_level_set_to_polygon(&ls, 8, xy, 32, &n, err2, 256), expected)
      << err2;
  if (expected != SCS_OK) {
    EXPECT_NE(std::string(err2).find(needle), std::string::npos) << err2;
    for (double v : xy) EXPECT_EQ(v, -777.0);
  } else {
    for (int i = 0; i < 2 * n; ++i) EXPECT_TRUE(std::isfinite(xy[i])) << i;
  }
}

}  // namespace

TEST(CApi_ToPolygon, PolygonMustHaveFourVertices) {
  for (int nv : {-1, 0, 3, 5, 6, 1 << 30, INT_MAX, INT_MIN}) {
    SCOPED_TRACE(nv);
    f11_expect(f11_polygon(nv), SCS_ERROR_INVALID_ARGUMENT,
               ("n_vertices is " + std::to_string(nv)).c_str());
  }
  f11_expect(f11_polygon(4), SCS_OK, "");
}

TEST(CApi_ToPolygon, PolygonVerticesAndCentreMustBeFinite) {
  SCS_LevelSet2d ls = f11_polygon(4);
  ls.vertices[5] = std::numeric_limits<double>::quiet_NaN();
  f11_expect(ls, SCS_ERROR_INVALID_ARGUMENT, "y coordinate of vertex 2");
  ls = f11_polygon(4);
  ls.center_x = std::numeric_limits<double>::infinity();
  f11_expect(ls, SCS_ERROR_INVALID_ARGUMENT, "centre");
}

TEST(CApi_ToPolygon, SuperellipseExponentMustBeFromOneToHundred) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  for (double p : {0.0, -2.0, 0.999, 100.5, 5000.0, nan, inf}) {
    SCOPED_TRACE(p);
    f11_expect(f11_superellipse(p), SCS_ERROR_INVALID_ARGUMENT, "exponent_p");
  }
  for (double p : {1.0, 1.5, 3.0, 100.0}) {
    SCOPED_TRACE(p);
    f11_expect(f11_superellipse(p), SCS_OK, "");
  }
}

TEST(CApi_ToPolygon, RadiusAndSemiAxesMustNotBeNegative) {
  SCS_LevelSet2d c{};
  c.type = SCS_LEVEL_SET_CIRCLE;
  c.param0 = -3.0;
  f11_expect(c, SCS_ERROR_INVALID_ARGUMENT, "param0 (the radius)");
  c.param0 = std::numeric_limits<double>::quiet_NaN();
  f11_expect(c, SCS_ERROR_INVALID_ARGUMENT, "param0 (the radius)");
  c.param0 = 0.0;  // the single point at utility level 0
  f11_expect(c, SCS_OK, "");
  c.param0 = 1.0;
  c.center_y = std::numeric_limits<double>::quiet_NaN();
  f11_expect(c, SCS_ERROR_INVALID_ARGUMENT, "centre");

  SCS_LevelSet2d e{};
  e.type = SCS_LEVEL_SET_ELLIPSE;
  e.param0 = 1.0;
  e.param1 = -1.0;
  f11_expect(e, SCS_ERROR_INVALID_ARGUMENT,
             "param1 (the second semi-axis) of an ellipse level set");
  e.param0 = -1.0;
  e.param1 = 1.0;
  f11_expect(e, SCS_ERROR_INVALID_ARGUMENT, "param0 (the first semi-axis)");

  SCS_LevelSet2d s = f11_superellipse(3.0);
  s.param1 = -0.5;
  f11_expect(s, SCS_ERROR_INVALID_ARGUMENT, "param1 (the second semi-axis)");
}

TEST(CApi_ToPolygon, FieldsATypeDoesNotUseAreIgnored) {
  SCS_LevelSet2d c{};
  c.type = SCS_LEVEL_SET_CIRCLE;
  c.param0 = 1.0;
  c.param1 = -9.0;
  c.exponent_p = -2.0;
  c.n_vertices = 6;
  f11_expect(c, SCS_OK, "");
}

TEST(CApi_LevelSet2d, PolygonCentreIsTheIdealPoint) {
  SCS_LossConfig lcfg = make_linear(1.0);
  double weights[2] = {1.0, 1.0};
  for (SCS_DistanceType dt : {SCS_DIST_MANHATTAN, SCS_DIST_CHEBYSHEV}) {
    SCOPED_TRACE(static_cast<int>(dt));
    SCS_DistanceConfig dc{};
    dc.distance_type = dt;
    dc.order_p = 2.0;
    dc.salience_weights = weights;
    dc.n_weights = 2;
    SCS_LevelSet2d out{};
    char err[256] = {};
    ASSERT_EQ(scs_level_set_2d(3.0, 4.0, -1.0, &lcfg, &dc, &out, err, 256),
              SCS_OK)
        << err;
    ASSERT_EQ(out.type, SCS_LEVEL_SET_POLYGON);
    EXPECT_EQ(out.center_x, 3.0);
    EXPECT_EQ(out.center_y, 4.0);
    // The centre is the mean of the 4 vertices.
    double mx = 0.0, my = 0.0;
    for (int i = 0; i < 4; ++i) {
      mx += out.vertices[2 * i] / 4.0;
      my += out.vertices[2 * i + 1] / 4.0;
    }
    EXPECT_NEAR(mx, 3.0, 1e-12);
    EXPECT_NEAR(my, 4.0, 1e-12);
  }
}

TEST(CApi_ToPolygon, EveryLevelSetFromLevelSet2dStillConverts) {
  // Includes utility level 0, where the radius and semi-axes are 0.
  SCS_LossConfig lcfg = make_linear(1.0);
  double weights[2] = {1.0, 2.0};
  double equal[2] = {1.0, 1.0};
  struct Case {
    SCS_DistanceType dt;
    double order_p;
    double* w;
    SCS_LevelSetType want;
  };
  const Case cases[] = {
    {SCS_DIST_EUCLIDEAN, 2.0, equal, SCS_LEVEL_SET_CIRCLE},
    {SCS_DIST_EUCLIDEAN, 2.0, weights, SCS_LEVEL_SET_ELLIPSE},
    {SCS_DIST_MINKOWSKI, 3.0, weights, SCS_LEVEL_SET_SUPERELLIPSE},
    {SCS_DIST_MINKOWSKI, 99.0, weights, SCS_LEVEL_SET_SUPERELLIPSE},
    {SCS_DIST_MINKOWSKI, 100.0, weights, SCS_LEVEL_SET_POLYGON},
    {SCS_DIST_MANHATTAN, 2.0, weights, SCS_LEVEL_SET_POLYGON},
    {SCS_DIST_CHEBYSHEV, 2.0, weights, SCS_LEVEL_SET_POLYGON},
  };
  for (const Case& c : cases) {
    for (double level : {0.0, -1.0}) {
      SCOPED_TRACE(static_cast<int>(c.dt));
      SCOPED_TRACE(level);
      SCS_DistanceConfig dc{};
      dc.distance_type = c.dt;
      dc.order_p = c.order_p;
      dc.salience_weights = c.w;
      dc.n_weights = 2;
      SCS_LevelSet2d out{};
      char err[256] = {};
      ASSERT_EQ(scs_level_set_2d(3.0, 4.0, level, &lcfg, &dc, &out, err, 256),
                SCS_OK)
          << err;
      EXPECT_EQ(out.type, c.want);
      EXPECT_EQ(out.center_x, 3.0);
      EXPECT_EQ(out.center_y, 4.0);
      f11_expect(out, SCS_OK, "");
    }
  }
}

// ---------------------------------------------------------------------------
// scs_ic_polygon_2d tests
// ---------------------------------------------------------------------------

static SCS_DistanceConfig make_euclidean_2d() {
  static double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = w;
  dc.n_weights = 2;
  return dc;
}

// Fix package F09 (review finding S02a-004): with Gaussian loss a reference
// point 7 away used to be an error, and one 6 away gave radius 6.0036.
TEST(CApi_IcPolygon2d, GaussianCurveIsExactForFarReferencePoints) {
  SCS_LossConfig lc = make_gaussian();
  SCS_DistanceConfig dc = make_euclidean_2d();
  constexpr int N = 64;
  for (double d : {6.0, 7.0, 50.0}) {
    double xy[2 * N] = {};
    int out_n = 0;
    char err[256] = {};
    ASSERT_EQ(scs_ic_polygon_2d(0.0, 0.0, d, 0.0, &lc, &dc, N, xy, N, &out_n,
                                err, 256),
              SCS_OK)
        << "d = " << d << ": " << err;
    ASSERT_EQ(out_n, N);
    EXPECT_DOUBLE_EQ(xy[0], d);
    EXPECT_DOUBLE_EQ(xy[1], 0.0);
    for (int i = 0; i < N; ++i) {
      EXPECT_NEAR(std::hypot(xy[2 * i], xy[2 * i + 1]), d, d * 1e-12)
          << "d = " << d << ", vertex " << i;
    }
  }
}

TEST(CApi_IcPolygon2d, InvalidLossSettingsAreAnError) {
  SCS_LossConfig lc = make_gaussian(1.0, 0.0);
  SCS_DistanceConfig dc = make_euclidean_2d();
  double xy[2 * 8] = {};
  int out_n = 0;
  char err[256] = {};
  EXPECT_EQ(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &dc, 8, xy, 8, &out_n,
                              err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_STREQ(err,
               "ic_polygon_2d: steepness is 0, but Gaussian loss needs a "
               "steepness that is finite and greater than 0.");
}

TEST(CApi_IcPolygon2d, EuclideanCircleMatchesLevelSetPath) {
  // Voter at (0,0), SQ at (3,4) → distance = 5 (3-4-5 triangle).
  // The IC polygon should be a circle of radius 5 centred at (0,0).
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  constexpr int N = 64;
  double xy[2 * N] = {};
  int out_n = 0;
  char err[256] = {};
  int rc = scs_ic_polygon_2d(0.0, 0.0, 3.0, 4.0, &lc, &dc, N, xy, N, &out_n,
                             err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, N);
  // Every vertex should be at radius ~5 from (0,0).
  for (int i = 0; i < out_n; ++i) {
    double r = std::sqrt(xy[2 * i] * xy[2 * i] + xy[2 * i + 1] * xy[2 * i + 1]);
    EXPECT_NEAR(r, 5.0, 1e-9) << "vertex " << i;
  }
}

TEST(CApi_IcPolygon2d, ManhattanPolygon4Vertices) {
  static double w[2] = {1.0, 1.0};
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MANHATTAN;
  dc.order_p = 1.0;
  dc.salience_weights = w;
  dc.n_weights = 2;
  // Voter at (0,0), SQ at (1,0) → Manhattan distance = 1.
  // IC should be a diamond (4 vertices) with semi-axes 1.
  constexpr int N = 32;
  double xy[2 * N] = {};
  int out_n = 0;
  char err[256] = {};
  int rc = scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &dc, N, xy, N, &out_n,
                             err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, 4);
}

TEST(CApi_IcPolygon2d, SizeQueryNullBuffer) {
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  int out_n = 0;
  char err[256] = {};
  int rc = scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &dc, 48, nullptr, 0,
                             &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, 48);
}

TEST(CApi_IcPolygon2d, BufferTooSmallReturnsError) {
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  double xy[2 * 4] = {};
  int out_n = 0;
  char err[256] = {};
  int rc = scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &dc, 64, xy, 4, &out_n,
                             err, 256);
  EXPECT_EQ(rc, SCS_ERROR_BUFFER_TOO_SMALL);
  EXPECT_EQ(out_n, 64);
}

TEST(CApi_IcPolygon2d, ErrorOnNullPointer) {
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  int out_n = 0;
  char err[256] = {};
  // Null loss_cfg.
  EXPECT_NE(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, nullptr, &dc, 32, nullptr, 0,
                              &out_n, err, 256),
            SCS_OK);
  // Null dist_cfg.
  EXPECT_NE(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, nullptr, 32, nullptr, 0,
                              &out_n, err, 256),
            SCS_OK);
  // Null out_n.
  EXPECT_NE(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &dc, 32, nullptr, 0,
                              nullptr, err, 256),
            SCS_OK);
}

TEST(CApi_IcPolygon2d, ResultMatchesFourCallPath) {
  // Verify compound function produces identical output to the 4-call sequence.
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  constexpr int N = 32;

  // Four-call path.
  double dist = 0.0;
  char err[256] = {};
  const double voter_xy[2] = {1.0, 2.0};
  const double alt_xy[2] = {4.0, 6.0};
  ASSERT_EQ(scs_calculate_distance(voter_xy, alt_xy, 2, &dc, &dist, err, 256),
            SCS_OK)
      << err;
  double ul = 0.0;
  ASSERT_EQ(scs_distance_to_utility(dist, &lc, &ul, err, 256), SCS_OK) << err;
  SCS_LevelSet2d ls{};
  ASSERT_EQ(scs_level_set_2d(1.0, 2.0, ul, &lc, &dc, &ls, err, 256), SCS_OK)
      << err;
  double xy4[2 * N] = {};
  int n4 = 0;
  ASSERT_EQ(scs_level_set_to_polygon(&ls, N, xy4, N, &n4, err, 256), SCS_OK)
      << err;

  // Compound path.
  double xy1[2 * N] = {};
  int n1 = 0;
  ASSERT_EQ(
      scs_ic_polygon_2d(1.0, 2.0, 4.0, 6.0, &lc, &dc, N, xy1, N, &n1, err, 256),
      SCS_OK)
      << err;

  ASSERT_EQ(n1, n4);
  for (int i = 0; i < n1 * 2; ++i) {
    EXPECT_NEAR(xy1[i], xy4[i], 1e-12) << "index " << i;
  }
}

TEST(CApi_LevelSetPolygon2d, MatchesLevelSet2dPlusToPolygon) {
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  constexpr int N = 24;
  constexpr double util = -0.5;
  char err[256] = {};

  SCS_LevelSet2d ls{};
  ASSERT_EQ(scs_level_set_2d(1.0, -0.5, util, &lc, &dc, &ls, err, 256), SCS_OK)
      << err;
  double xy2[2 * N] = {};
  int n2 = 0;
  ASSERT_EQ(scs_level_set_to_polygon(&ls, N, xy2, N, &n2, err, 256), SCS_OK)
      << err;

  double xy1[2 * N] = {};
  int n1 = 0;
  ASSERT_EQ(scs_level_set_polygon_2d(1.0, -0.5, util, &lc, &dc, N, xy1, N, &n1,
                                     err, 256),
            SCS_OK)
      << err;

  ASSERT_EQ(n1, n2);
  for (int i = 0; i < n1 * 2; ++i) {
    EXPECT_NEAR(xy1[i], xy2[i], 1e-12) << "index " << i;
  }
}

TEST(CApi_LevelSetPolygon2d, ManhattanFourVerticesMatchesTwoStep) {
  static double w[2] = {1.0, 1.0};
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MANHATTAN;
  dc.order_p = 1.0;
  dc.salience_weights = w;
  dc.n_weights = 2;
  char err[256] = {};
  constexpr double util = -1.0;

  SCS_LevelSet2d ls{};
  ASSERT_EQ(scs_level_set_2d(0.0, 0.0, util, &lc, &dc, &ls, err, 256), SCS_OK)
      << err;
  double xy2[16] = {};
  int n2 = 0;
  ASSERT_EQ(scs_level_set_to_polygon(&ls, 64, xy2, 4, &n2, err, 256), SCS_OK)
      << err;

  double xy1[16] = {};
  int n1 = 0;
  ASSERT_EQ(scs_level_set_polygon_2d(0.0, 0.0, util, &lc, &dc, 64, xy1, 4, &n1,
                                     err, 256),
            SCS_OK)
      << err;
  ASSERT_EQ(n1, 4);
  ASSERT_EQ(n2, 4);
  for (int i = 0; i < 8; ++i) {
    EXPECT_NEAR(xy1[i], xy2[i], 1e-12) << "i=" << i;
  }
}

TEST(CApi_LevelSetPolygon2d, SizeQuery) {
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  int out_n = 0;
  char err[256] = {};
  ASSERT_EQ(scs_level_set_polygon_2d(0.0, 0.0, -1.0, &lc, &dc, 40, nullptr, 0,
                                     &out_n, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out_n, 40);
}

TEST(CApi_LevelSetPolygon2d, NullOutNFails) {
  SCS_LossConfig lc = make_linear();
  SCS_DistanceConfig dc = make_euclidean_2d();
  char err[256] = {};
  EXPECT_NE(scs_level_set_polygon_2d(0.0, 0.0, -1.0, &lc, &dc, 8, nullptr, 0,
                                     nullptr, err, 256),
            SCS_OK);
}

// ---------------------------------------------------------------------------
// StreamManager tests
// ---------------------------------------------------------------------------

TEST(CApi_StreamManager, CreateAndDestroy) {
  char err[256] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(42u, err, 256);
  ASSERT_NE(mgr, nullptr) << err;
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, DestroyNullIsNoOp) {
  scs_stream_manager_destroy(nullptr);  // must not crash
}

TEST(CApi_StreamManager, ReproducibleUniformReal) {
  SCS_StreamManager* m1 = scs_stream_manager_create(12345u, nullptr, 0);
  SCS_StreamManager* m2 = scs_stream_manager_create(12345u, nullptr, 0);
  ASSERT_NE(m1, nullptr);
  ASSERT_NE(m2, nullptr);

  double v1 = 0.0, v2 = 0.0;
  scs_uniform_real(m1, "voters", 0.0, 1.0, &v1, nullptr, 0);
  scs_uniform_real(m2, "voters", 0.0, 1.0, &v2, nullptr, 0);
  EXPECT_EQ(v1, v2);

  scs_stream_manager_destroy(m1);
  scs_stream_manager_destroy(m2);
}

TEST(CApi_StreamManager, RegisterAllowlist) {
  char err[256] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, err, 256);
  ASSERT_NE(mgr, nullptr) << err;

  const char* names[] = {"voters", "candidates"};
  int rc = scs_register_streams(mgr, names, 2, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;

  // Allowed stream should work.
  double v = 0.0;
  rc = scs_uniform_real(mgr, "voters", 0.0, 1.0, &v, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;

  // Unknown stream should fail.
  rc = scs_uniform_real(mgr, "unknown_stream", 0.0, 1.0, &v, err, 256);
  EXPECT_NE(rc, SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, ResetAllRestoresSeed) {
  SCS_StreamManager* mgr = scs_stream_manager_create(99u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  double v1 = 0.0;
  scs_uniform_real(mgr, "voters", 0.0, 1.0, &v1, nullptr, 0);

  scs_reset_all(mgr, 99u, nullptr, 0);  // reset to same seed

  double v2 = 0.0;
  scs_uniform_real(mgr, "voters", 0.0, 1.0, &v2, nullptr, 0);

  EXPECT_EQ(v1, v2);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_Competition, RunTraceAndExportRoundData) {
  double competitor_positions[2] = {0.0, 3.0};
  double competitor_headings[2] = {0.0, 0.0};
  int strategies[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                       SCS_COMPETITION_STRATEGY_STICKER};
  double voters[3] = {0.1, 0.2, 2.9};
  double weights[1] = {1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 1;

  SCS_CompetitionEngineConfig cfg{};
  cfg.seat_count = 1;
  cfg.seat_rule = SCS_COMPETITION_SEAT_RULE_PLURALITY_TOP_K;
  cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
  cfg.step_config.fixed_step_size = 1.0;
  cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_PROJECT_TO_BOX;
  cfg.objective_kind = SCS_COMPETITION_OBJECTIVE_VOTE_SHARE;
  cfg.max_rounds = 2;
  cfg.termination.signature_resolution = 1e-6;

  char err[256] = {};
  SCS_CompetitionTrace* trace =
      scs_competition_run(competitor_positions, competitor_headings, strategies,
                          2, voters, 3, 1, &dc, &cfg, nullptr, err, 256);
  ASSERT_NE(trace, nullptr) << err;

  int n_rounds = 0, n_competitors = 0, n_dims = 0;
  EXPECT_EQ(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                       &n_dims, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(n_rounds, 2);
  EXPECT_EQ(n_competitors, 2);
  EXPECT_EQ(n_dims, 1);

  int terminated_early = 0;
  SCS_CompetitionTerminationReason reason = SCS_COMPETITION_TERM_CONVERGED;
  EXPECT_EQ(scs_competition_trace_termination(trace, &terminated_early, &reason,
                                              err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(terminated_early, 0);
  EXPECT_EQ(reason, SCS_COMPETITION_TERM_MAX_ROUNDS);

  double round_positions[2] = {};
  EXPECT_EQ(scs_competition_trace_round_positions(trace, 0, round_positions, 2,
                                                  err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(round_positions[0], 0.0);
  EXPECT_DOUBLE_EQ(round_positions[1], 3.0);

  double vote_shares[2] = {};
  EXPECT_EQ(scs_competition_trace_round_vote_shares(trace, 0, vote_shares, 2,
                                                    err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(vote_shares[0], 2.0 / 3.0);
  EXPECT_DOUBLE_EQ(vote_shares[1], 1.0 / 3.0);

  int vote_totals[2] = {};
  EXPECT_EQ(scs_competition_trace_round_vote_totals(trace, 0, vote_totals, 2,
                                                    err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(vote_totals[0], 2);
  EXPECT_EQ(vote_totals[1], 1);

  int seat_totals[2] = {};
  EXPECT_EQ(scs_competition_trace_round_seat_totals(trace, 0, seat_totals, 2,
                                                    err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(seat_totals[0], 1);
  EXPECT_EQ(seat_totals[1], 0);

  double final_vote_shares[2] = {};
  EXPECT_EQ(scs_competition_trace_final_vote_shares(trace, final_vote_shares, 2,
                                                    err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(final_vote_shares[0], 2.0 / 3.0);
  EXPECT_DOUBLE_EQ(final_vote_shares[1], 1.0 / 3.0);

  double final_seat_shares[2] = {};
  EXPECT_EQ(scs_competition_trace_final_seat_shares(trace, final_seat_shares, 2,
                                                    err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(final_seat_shares[0], 1.0);
  EXPECT_DOUBLE_EQ(final_seat_shares[1], 0.0);

  int strategy_kinds[2] = {-1, -1};
  EXPECT_EQ(
      scs_competition_trace_strategy_kinds(trace, strategy_kinds, 2, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(strategy_kinds[0], SCS_COMPETITION_STRATEGY_STICKER);
  EXPECT_EQ(strategy_kinds[1], SCS_COMPETITION_STRATEGY_STICKER);

  scs_competition_trace_destroy(trace);
}

TEST(CApi_Competition, TraceDistConfigReportsMetricUsedToRunIt) {
  double competitor_positions[4] = {0.0, 0.0, 3.0, 3.0};
  int strategies[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                       SCS_COMPETITION_STRATEGY_STICKER};
  double voters[6] = {0.1, 0.1, 0.2, 0.2, 2.9, 2.9};
  double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_MANHATTAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;

  SCS_CompetitionEngineConfig cfg{};
  cfg.seat_count = 1;
  cfg.seat_rule = SCS_COMPETITION_SEAT_RULE_PLURALITY_TOP_K;
  cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
  cfg.step_config.fixed_step_size = 1.0;
  cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_PROJECT_TO_BOX;
  cfg.objective_kind = SCS_COMPETITION_OBJECTIVE_VOTE_SHARE;
  cfg.max_rounds = 1;
  cfg.termination.signature_resolution = 1e-6;

  char err[256] = {};
  SCS_CompetitionTrace* trace =
      scs_competition_run(competitor_positions, nullptr, strategies, 2, voters,
                          3, 2, &dc, &cfg, nullptr, err, 256);
  ASSERT_NE(trace, nullptr) << err;

  // Size-query mode: null out_weights only reports n_weights.
  SCS_DistanceType distance_type = SCS_DIST_EUCLIDEAN;
  double order_p = 0.0;
  int n_weights = 0;
  EXPECT_EQ(scs_competition_trace_dist_config(trace, &distance_type, &order_p,
                                              &n_weights, nullptr, 0, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(distance_type, SCS_DIST_MANHATTAN);
  EXPECT_EQ(n_weights, 2);

  // Buffer too small is reported, not silently truncated.
  double tiny_weights[1] = {};
  EXPECT_EQ(
      scs_competition_trace_dist_config(trace, &distance_type, &order_p,
                                        &n_weights, tiny_weights, 1, err, 256),
      SCS_ERROR_BUFFER_TOO_SMALL);

  // Fill mode returns the actual weights used.
  double out_weights[2] = {};
  EXPECT_EQ(
      scs_competition_trace_dist_config(trace, &distance_type, &order_p,
                                        &n_weights, out_weights, 2, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(distance_type, SCS_DIST_MANHATTAN);
  EXPECT_DOUBLE_EQ(out_weights[0], 1.0);
  EXPECT_DOUBLE_EQ(out_weights[1], 1.0);

  scs_competition_trace_destroy(trace);
}

TEST(CApi_Competition, RunExperimentAndExportSummary) {
  double competitor_positions[2] = {0.0, 3.0};
  int strategies[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                       SCS_COMPETITION_STRATEGY_STICKER};
  double voters[3] = {0.1, 0.2, 2.9};
  double weights[1] = {1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 1;

  SCS_CompetitionEngineConfig cfg{};
  cfg.seat_count = 1;
  cfg.seat_rule = SCS_COMPETITION_SEAT_RULE_PLURALITY_TOP_K;
  cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
  cfg.step_config.fixed_step_size = 1.0;
  cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_PROJECT_TO_BOX;
  cfg.objective_kind = SCS_COMPETITION_OBJECTIVE_VOTE_SHARE;
  cfg.max_rounds = 3;
  cfg.termination.signature_resolution = 1e-6;
  cfg.termination.stop_on_convergence = 1;
  cfg.termination.position_epsilon = 1e-12;

  char err[256] = {};
  SCS_CompetitionExperiment* experiment = scs_competition_run_experiment(
      competitor_positions, nullptr, strategies, 2, voters, 3, 1, &dc, &cfg,
      2026u, 3, err, 256);
  ASSERT_NE(experiment, nullptr) << err;

  int num_runs = 0, n_competitors = 0, n_dims = 0;
  EXPECT_EQ(scs_competition_experiment_dims(experiment, &num_runs,
                                            &n_competitors, &n_dims, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(num_runs, 3);
  EXPECT_EQ(n_competitors, 2);
  EXPECT_EQ(n_dims, 1);

  double mean_rounds = 0.0;
  double early_rate = 0.0;
  EXPECT_EQ(scs_competition_experiment_summary(experiment, &mean_rounds,
                                               &early_rate, err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(mean_rounds, 1.0);
  EXPECT_DOUBLE_EQ(early_rate, 1.0);

  double mean_vote_shares[2] = {};
  EXPECT_EQ(scs_competition_experiment_mean_final_vote_shares(
                experiment, mean_vote_shares, 2, err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(mean_vote_shares[0], 2.0 / 3.0);

  int round_counts[3] = {};
  EXPECT_EQ(scs_competition_experiment_run_round_counts(
                experiment, round_counts, 3, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(round_counts[0], 1);
  EXPECT_EQ(round_counts[1], 1);
  EXPECT_EQ(round_counts[2], 1);

  SCS_CompetitionTerminationReason reasons[3] = {};
  EXPECT_EQ(scs_competition_experiment_run_termination_reasons(
                experiment, reasons, 3, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(reasons[0], SCS_COMPETITION_TERM_CONVERGED);
  EXPECT_EQ(reasons[1], SCS_COMPETITION_TERM_CONVERGED);
  EXPECT_EQ(reasons[2], SCS_COMPETITION_TERM_CONVERGED);

  int early_flags[3] = {};
  EXPECT_EQ(scs_competition_experiment_run_terminated_early_flags(
                experiment, early_flags, 3, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(early_flags[0], 1);
  EXPECT_EQ(early_flags[1], 1);
  EXPECT_EQ(early_flags[2], 1);

  double run_vote_shares[6] = {};
  EXPECT_EQ(scs_competition_experiment_run_final_vote_shares(
                experiment, run_vote_shares, 6, err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(run_vote_shares[0], 2.0 / 3.0);
  EXPECT_DOUBLE_EQ(run_vote_shares[1], 1.0 / 3.0);
  EXPECT_DOUBLE_EQ(run_vote_shares[2], 2.0 / 3.0);
  EXPECT_DOUBLE_EQ(run_vote_shares[3], 1.0 / 3.0);

  double run_seat_shares[6] = {};
  EXPECT_EQ(scs_competition_experiment_run_final_seat_shares(
                experiment, run_seat_shares, 6, err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(run_seat_shares[0], 1.0);
  EXPECT_DOUBLE_EQ(run_seat_shares[1], 0.0);
  EXPECT_DOUBLE_EQ(run_seat_shares[2], 1.0);
  EXPECT_DOUBLE_EQ(run_seat_shares[3], 0.0);

  double run_final_positions[6] = {};
  EXPECT_EQ(scs_competition_experiment_run_final_positions(
                experiment, run_final_positions, 6, err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(run_final_positions[0], 0.0);
  EXPECT_DOUBLE_EQ(run_final_positions[1], 3.0);
  EXPECT_DOUBLE_EQ(run_final_positions[2], 0.0);
  EXPECT_DOUBLE_EQ(run_final_positions[3], 3.0);

  scs_competition_experiment_destroy(experiment);
}

TEST(CApi_StreamManager, ResetStreamRestoresSeed) {
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  double v1 = 0.0;
  scs_uniform_real(mgr, "voters", 0.0, 1.0, &v1, nullptr, 0);
  double stream_seed = 0.0;
  // Get the seed that was used the first time by resetting to a known value.
  scs_reset_stream(mgr, "voters", 777u, nullptr, 0);
  double va = 0.0;
  scs_uniform_real(mgr, "voters", 0.0, 1.0, &va, nullptr, 0);
  scs_reset_stream(mgr, "voters", 777u, nullptr, 0);
  double vb = 0.0;
  scs_uniform_real(mgr, "voters", 0.0, 1.0, &vb, nullptr, 0);
  EXPECT_EQ(va, vb);
  (void)v1;
  (void)stream_seed;

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, NormalDraw) {
  SCS_StreamManager* mgr = scs_stream_manager_create(42u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  double v = 0.0;
  int rc = scs_normal(mgr, "voters", 0.0, 1.0, &v, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  // Normal draw: basic sanity (finite; |value| < 10 is almost certain).
  EXPECT_TRUE(std::isfinite(v));
  EXPECT_LT(std::abs(v), 10.0);

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, BernoulliDraw) {
  SCS_StreamManager* mgr = scs_stream_manager_create(5u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  int v = -1;
  int rc = scs_bernoulli(mgr, "tiebreak", 0.5, &v, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_TRUE(v == 0 || v == 1);

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, UniformIntInRange) {
  SCS_StreamManager* mgr = scs_stream_manager_create(7u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  for (int i = 0; i < 20; ++i) {
    int64_t v = 0;
    int rc = scs_uniform_int(mgr, "candidates", 1, 10, &v, nullptr, 0);
    EXPECT_EQ(rc, SCS_OK);
    EXPECT_GE(v, 1);
    EXPECT_LE(v, 10);
  }

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, UniformChoiceInRange) {
  SCS_StreamManager* mgr = scs_stream_manager_create(8u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  for (int i = 0; i < 20; ++i) {
    int64_t v = -1;
    int rc = scs_uniform_choice(mgr, "voters", 5, &v, nullptr, 0);
    EXPECT_EQ(rc, SCS_OK);
    EXPECT_GE(v, 0);
    EXPECT_LT(v, 5);
  }

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, SkipAdvancesState) {
  SCS_StreamManager* mgr1 = scs_stream_manager_create(100u, nullptr, 0);
  SCS_StreamManager* mgr2 = scs_stream_manager_create(100u, nullptr, 0);
  ASSERT_NE(mgr1, nullptr);
  ASSERT_NE(mgr2, nullptr);

  // mgr1: draw 1, then skip 4, then draw 1.
  double v1_a = 0.0, v1_b = 0.0;
  scs_uniform_real(mgr1, "voters", 0.0, 1.0, &v1_a, nullptr, 0);
  scs_skip(mgr1, "voters", 4u, nullptr, 0);
  scs_uniform_real(mgr1, "voters", 0.0, 1.0, &v1_b, nullptr, 0);

  // mgr2: draw 6 sequentially, collect #1 and #6.
  double v2_a = 0.0, v2_b = 0.0;
  scs_uniform_real(mgr2, "voters", 0.0, 1.0, &v2_a, nullptr, 0);
  for (int i = 0; i < 4; ++i) {
    double tmp = 0.0;
    scs_uniform_real(mgr2, "voters", 0.0, 1.0, &tmp, nullptr, 0);
  }
  scs_uniform_real(mgr2, "voters", 0.0, 1.0, &v2_b, nullptr, 0);

  EXPECT_EQ(v1_a, v2_a);
  EXPECT_EQ(v1_b, v2_b);

  scs_stream_manager_destroy(mgr1);
  scs_stream_manager_destroy(mgr2);
}

TEST(CApi_StreamManager, ErrorOnNullStream) {
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  double v = 0.0;
  char err[256] = {};
  int rc = scs_uniform_real(nullptr, "voters", 0.0, 1.0, &v, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);

  scs_stream_manager_destroy(mgr);
}

TEST(CApi_StreamManager, ErrorOnInvalidUniformRealRange) {
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);

  double v = 0.0;
  char err[256] = {};
  // min >= max is invalid for uniform_real.
  int rc = scs_uniform_real(mgr, "voters", 1.0, 0.0, &v, err, 256);
  EXPECT_NE(rc, SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);

  scs_stream_manager_destroy(mgr);
}

// ---------------------------------------------------------------------------
// scs_convex_hull_2d
// ---------------------------------------------------------------------------

TEST(CApi_ConvexHull, Triangle_ThreeVertices) {
  double pts[] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0};
  double out[6];
  int n = 0;
  char err[256] = {};
  ASSERT_EQ(scs_convex_hull_2d(pts, 3, out, &n, err, 256), SCS_OK);
  EXPECT_EQ(n, 3);
}

TEST(CApi_ConvexHull, InteriorPointExcluded) {
  double pts[] = {0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0, 0.5, 0.5};
  double out[10];
  int n = 0;
  char err[256] = {};
  ASSERT_EQ(scs_convex_hull_2d(pts, 5, out, &n, err, 256), SCS_OK);
  EXPECT_EQ(n, 4);
}

TEST(CApi_ConvexHull, FiorinaPlott1978S1) {
  double pts[] = {
    0.2166667, 0.3777778, 0.1666667, 0.2888889, 0.1388889,
    0.4000000, 0.3444444, 0.6055556, 0.9166667, 0.1777778,
  };
  double out[10];
  int n = 0;
  char err[256] = {};
  ASSERT_EQ(scs_convex_hull_2d(pts, 5, out, &n, err, 256), SCS_OK);
  EXPECT_GE(n, 3);
  EXPECT_LE(n, 5);
  for (int i = 0; i < n; ++i) {
    EXPECT_GE(out[2 * i], 0.1);
    EXPECT_LE(out[2 * i], 1.0);
    EXPECT_GE(out[2 * i + 1], 0.1);
    EXPECT_LE(out[2 * i + 1], 0.7);
  }
}

TEST(CApi_ConvexHull, Error_NullPoints) {
  double out[6];
  int n = 0;
  char err[256] = {};
  EXPECT_NE(scs_convex_hull_2d(nullptr, 3, out, &n, err, 256), SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_ConvexHull, Error_ZeroPoints) {
  double pts[] = {0.0, 0.0};
  double out[2];
  int n = 0;
  char err[256] = {};
  EXPECT_NE(scs_convex_hull_2d(pts, 0, out, &n, err, 256), SCS_OK);
}

// ---------------------------------------------------------------------------
// scs_majority_prefers_2d, scs_pairwise_matrix_2d,
// scs_weighted_majority_prefers_2d  (C1)
// ---------------------------------------------------------------------------

static SCS_DistanceConfig make_euclidean_dist(double* weights, int n) {
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = n;
  return dc;
}

TEST(CApi_Majority, SimpleMajorityPrefers) {
  // 3 voters at (0,0), (1,0), (10,0).
  // A=(0.4,0), B=(5,0): voters 0 and 1 are closer to A; voter 2 to B.
  // Simple majority (k=2 of 3) → A wins.
  double voters[] = {0.0, 0.0, 1.0, 0.0, 10.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_majority_prefers_2d(0.4, 0.0, 5.0, 0.0, voters, 3, &dc,
                                   SCS_MAJORITY_SIMPLE, &out, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out, 1);
}

TEST(CApi_Majority, SimpleMajorityDoesNotPrefer) {
  // 3 voters at (0,0), (1,0), (10,0).
  // A=(8,0), B=(0.5,0): voter 2 is closer to A; voters 0 and 1 to B.
  // Simple majority → B wins (A does not have majority).
  double voters[] = {0.0, 0.0, 1.0, 0.0, 10.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  int rc = scs_majority_prefers_2d(8.0, 0.0, 0.5, 0.0, voters, 3, &dc,
                                   SCS_MAJORITY_SIMPLE, &out, nullptr, 0);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(out, 0);
}

TEST(CApi_Majority, UnanimityThreshold) {
  // 3 voters at (0,0), (1,0), (2,0). A=(0,0), B=(10,0).
  // All three voters are closer to A than to B, so k=3 (unanimity) holds.
  double voters[] = {0.0, 0.0, 1.0, 0.0, 2.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_majority_prefers_2d(0.0, 0.0, 10.0, 0.0, voters, 3, &dc, 3, &out,
                                   err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out, 1);
}

TEST(CApi_Majority, Error_NullVoters) {
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_majority_prefers_2d(0.0, 0.0, 1.0, 0.0, nullptr, 3, &dc,
                                   SCS_MAJORITY_SIMPLE, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_Majority, Error_ZeroVoters) {
  double voters[] = {0.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_majority_prefers_2d(0.0, 0.0, 1.0, 0.0, voters, 0, &dc,
                                   SCS_MAJORITY_SIMPLE, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_Majority, Error_WrongWeightCount) {
  double voters[] = {0.0, 0.0};
  double w[3] = {1.0, 1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 3);  // wrong: 3 weights for 2D
  int out = -1;
  char err[256] = {};
  int rc = scs_majority_prefers_2d(0.0, 0.0, 1.0, 0.0, voters, 1, &dc,
                                   SCS_MAJORITY_SIMPLE, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_PairwiseMatrix, CondorcetCycle_AntiSymmetry) {
  // 3-voter Condorcet cycle: A=(0,0), B=(1,0), C=(0.5,1).
  // Voters: (0,0) prefers A; (1,0) prefers B; (0.5,1) prefers C.
  // M is anti-symmetric and diagonal is TIE.
  double alts[] = {0.0, 0.0, 1.0, 0.0, 0.5, 1.0};
  double voters[] = {0.0, 0.0, 1.0, 0.0, 0.5, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_PairwiseResult M[9] = {};
  char err[256] = {};
  int rc = scs_pairwise_matrix_2d(alts, 3, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                  M, 9, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;

  // Diagonal must be TIE.
  EXPECT_EQ(M[0], SCS_PAIRWISE_TIE);
  EXPECT_EQ(M[4], SCS_PAIRWISE_TIE);
  EXPECT_EQ(M[8], SCS_PAIRWISE_TIE);

  // Anti-symmetry: M[i,j] = -M[j,i].
  EXPECT_EQ(M[1], -M[3]);
  EXPECT_EQ(M[2], -M[6]);
  EXPECT_EQ(M[5], -M[7]);
}

TEST(CApi_PairwiseMatrix, CondorcetWinner) {
  // 3 voters at (0,0), (1,0), (2,0) and alternatives A=(1,0), B=(5,0).
  // All 3 voters prefer A — A is Condorcet winner.
  double alts[] = {1.0, 0.0, 5.0, 0.0};
  double voters[] = {0.0, 0.0, 1.0, 0.0, 2.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_PairwiseResult M[4] = {};
  char err[256] = {};
  int rc = scs_pairwise_matrix_2d(alts, 2, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                  M, 4, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(M[0], SCS_PAIRWISE_TIE);   // A vs A
  EXPECT_EQ(M[1], SCS_PAIRWISE_WIN);   // A beats B
  EXPECT_EQ(M[2], SCS_PAIRWISE_LOSS);  // B loses to A
  EXPECT_EQ(M[3], SCS_PAIRWISE_TIE);   // B vs B
}

TEST(CApi_PairwiseMatrix, Error_BufferTooSmall) {
  double alts[] = {0.0, 0.0, 1.0, 0.0, 2.0, 0.0};  // 3 alts → need 9
  double voters[] = {0.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_PairwiseResult M[4] = {};  // only 4 — too small
  char err[256] = {};
  int rc = scs_pairwise_matrix_2d(alts, 3, voters, 1, &dc, SCS_MAJORITY_SIMPLE,
                                  M, 4, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_BUFFER_TOO_SMALL);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_WeightedMajority, HighWeightVoterDominates) {
  // 3 voters: 2 prefer B, 1 (with huge weight) prefers A.
  // voter 0 at (0,0) weight=100 prefers A=(0.1,0)
  // voter 1 at (5,0) weight=1 prefers B=(5,0) = ideal
  // voter 2 at (5,0) weight=1 prefers B
  // Weighted: A gets weight 100, B gets weight 2; threshold=0.5 → A wins.
  double voters[] = {0.0, 0.0, 5.0, 0.0, 5.0, 0.0};
  double weights[] = {100.0, 1.0, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_weighted_majority_prefers_2d(0.1, 0.0, 5.0, 0.0, voters, 3,
                                            weights, &dc, 0.5, &out, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out, 1);
}

TEST(CApi_WeightedMajority, UniformWeightsMatchesSimpleMajority) {
  // With equal weights and threshold=0.5, result must agree with simple
  // majority (ignoring the ⌊n/2⌋+1 vs ≥ half distinction for odd n).
  double voters[] = {0.0, 0.0, 1.0, 0.0, 10.0, 0.0};
  double weights[] = {1.0, 1.0, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);

  int out_weighted = -1, out_majority = -1;
  scs_weighted_majority_prefers_2d(0.4, 0.0, 5.0, 0.0, voters, 3, weights, &dc,
                                   0.5, &out_weighted, nullptr, 0);
  scs_majority_prefers_2d(0.4, 0.0, 5.0, 0.0, voters, 3, &dc,
                          SCS_MAJORITY_SIMPLE, &out_majority, nullptr, 0);
  EXPECT_EQ(out_weighted, out_majority);
}

TEST(CApi_WeightedMajority, Error_NullWeights) {
  double voters[] = {0.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_weighted_majority_prefers_2d(0.0, 0.0, 1.0, 0.0, voters, 1,
                                            nullptr, &dc, 0.5, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_WeightedMajority, Error_InvalidThreshold) {
  double voters[] = {0.0, 0.0};
  double weights[] = {1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  // threshold=0.0 is invalid (must be in (0,1]).
  int rc = scs_weighted_majority_prefers_2d(0.0, 0.0, 1.0, 0.0, voters, 1,
                                            weights, &dc, 0.0, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_WeightedMajority, Error_NegativeWeight) {
  double voters[] = {0.0, 0.0, 1.0, 0.0};
  double weights[] = {1.0, -1.0};  // negative weight
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int out = -1;
  char err[256] = {};
  int rc = scs_weighted_majority_prefers_2d(0.0, 0.0, 1.0, 0.0, voters, 2,
                                            weights, &dc, 0.5, &out, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

// ---------------------------------------------------------------------------
// scs_winset_2d and related winset functions  (C2)
// ---------------------------------------------------------------------------

// 3 voters forming a triangle; SQ at centroid gives a non-empty winset.
static void make_triangle_winset(SCS_Winset** out_ws, char* err, int err_len) {
  double voters[] = {0.0, 0.0, 2.0, 0.0, 1.0, 2.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  *out_ws = scs_winset_2d(1.0, 0.667, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                          SCS_DEFAULT_WINSET_SAMPLES, err, err_len);
}

TEST(CApi_Winset, CreateAndDestroy) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, DestroyNullIsNoOp) { scs_winset_destroy(nullptr); }

TEST(CApi_Winset, IsEmpty_NonEmpty) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(ws, &is_empty, err, 256), SCS_OK) << err;
  EXPECT_EQ(is_empty, 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, IsEmpty_AtCondorcetWinner) {
  // Single voter at SQ — no point beats it; winset is empty.
  double voters[] = {1.0, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws = scs_winset_2d(1.0, 1.0, voters, 1, &dc, SCS_MAJORITY_SIMPLE,
                                 SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(ws, &is_empty, err, 256), SCS_OK) << err;
  EXPECT_EQ(is_empty, 1);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, ContainsPoint_OutsideIsZero) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int contains = -1;
  EXPECT_EQ(scs_winset_contains_point_2d(ws, 100.0, 100.0, &contains, err, 256),
            SCS_OK);
  EXPECT_EQ(contains, 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, BoundingBox_NonEmpty) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int found = 0;
  double xmin = 0.0, ymin = 0.0, xmax = 0.0, ymax = 0.0;
  EXPECT_EQ(
      scs_winset_bbox_2d(ws, &found, &xmin, &ymin, &xmax, &ymax, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(found, 1);
  EXPECT_LT(xmin, xmax);
  EXPECT_LT(ymin, ymax);
  EXPECT_GE(xmin, -0.5);
  EXPECT_LE(xmax, 2.5);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, BoundingBox_Empty) {
  double voters[] = {1.0, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws = scs_winset_2d(1.0, 1.0, voters, 1, &dc, SCS_MAJORITY_SIMPLE,
                                 SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int found = -1;
  double xmin = 0.0, ymin = 0.0, xmax = 0.0, ymax = 0.0;
  EXPECT_EQ(
      scs_winset_bbox_2d(ws, &found, &xmin, &ymin, &xmax, &ymax, err, 256),
      SCS_OK);
  EXPECT_EQ(found, 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, BoundarySizeQuery) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int xy_pairs = -1, n_paths = -1;
  EXPECT_EQ(scs_winset_boundary_size_2d(ws, &xy_pairs, &n_paths, err, 256),
            SCS_OK)
      << err;
  EXPECT_GT(xy_pairs, 0);
  EXPECT_GT(n_paths, 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, BoundarySampleFill) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int xy_pairs = 0, n_paths = 0;
  ASSERT_EQ(scs_winset_boundary_size_2d(ws, &xy_pairs, &n_paths, err, 256),
            SCS_OK)
      << err;
  ASSERT_GT(xy_pairs, 0);
  ASSERT_GT(n_paths, 0);
  std::vector<double> xy(static_cast<std::size_t>(2 * xy_pairs), 0.0);
  std::vector<int> starts(static_cast<std::size_t>(n_paths), -1);
  std::vector<int> holes(static_cast<std::size_t>(n_paths), -1);
  int out_xy_n = 0, out_n_paths = 0;
  int rc = scs_winset_sample_boundary_2d(ws, xy.data(), xy_pairs, &out_xy_n,
                                         starts.data(), n_paths, holes.data(),
                                         &out_n_paths, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_xy_n, xy_pairs);
  EXPECT_EQ(out_n_paths, n_paths);
  EXPECT_EQ(starts[0], 0);
  EXPECT_GE(holes[0], 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, BoundarySampleNullBufferSizeQuery) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int out_xy_n = -1, out_n_paths = -1;
  int rc = scs_winset_sample_boundary_2d(ws, nullptr, 0, &out_xy_n, nullptr, 0,
                                         nullptr, &out_n_paths, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_GT(out_xy_n, 0);
  EXPECT_GT(out_n_paths, 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, ExportBoundaryMatchesHandlePath) {
  char err[256] = {};
  double voters[] = {0.0, 0.0, 2.0, 0.0, 1.0, 2.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int is_empty = -1, nx = 0, np = 0;
  ASSERT_EQ(scs_winset_2d_export_boundary(
                1.0, 0.667, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                SCS_DEFAULT_WINSET_SAMPLES, &is_empty, nullptr, 0, nullptr, 0,
                nullptr, &nx, &np, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(is_empty, 0);
  ASSERT_GT(nx, 0);
  ASSERT_GT(np, 0);
  std::vector<double> xy(static_cast<size_t>(2 * nx));
  std::vector<int> starts(static_cast<size_t>(np));
  std::vector<int> holes(static_cast<size_t>(np));
  int nx2 = 0, np2 = 0;
  ASSERT_EQ(scs_winset_2d_export_boundary(
                1.0, 0.667, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                SCS_DEFAULT_WINSET_SAMPLES, &is_empty, xy.data(), nx,
                starts.data(), np, holes.data(), &nx2, &np2, err, 256),
            SCS_OK)
      << err;
  SCS_Winset* ws =
      scs_winset_2d(1.0, 0.667, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                    SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int xy_pairs = 0, n_paths = 0;
  ASSERT_EQ(scs_winset_boundary_size_2d(ws, &xy_pairs, &n_paths, err, 256),
            SCS_OK)
      << err;
  std::vector<double> xy2(static_cast<size_t>(2 * xy_pairs));
  std::vector<int> starts2(static_cast<size_t>(n_paths));
  std::vector<int> holes2(static_cast<size_t>(n_paths));
  int oxn = 0, onp = 0;
  ASSERT_EQ(scs_winset_sample_boundary_2d(ws, xy2.data(), xy_pairs, &oxn,
                                          starts2.data(), n_paths,
                                          holes2.data(), &onp, err, 256),
            SCS_OK)
      << err;
  scs_winset_destroy(ws);
  EXPECT_EQ(nx2, oxn);
  EXPECT_EQ(np2, onp);
  for (int i = 0; i < oxn * 2; ++i) {
    EXPECT_NEAR(xy[static_cast<size_t>(i)], xy2[static_cast<size_t>(i)], 1e-9)
        << "i=" << i;
  }
}

// ---------------------------------------------------------------------------
// Voronoi cells 2D (C2.8)
// ---------------------------------------------------------------------------

TEST(CApi_Voronoi2d, SizeQuery) {
  char err[256] = {};
  double sites[] = {0.0, 0.0, 2.0, 0.0};
  int total_pairs = -1, n_cells = -1;
  int rc = scs_voronoi_cells_2d_size(sites, 2, -0.5, -0.5, 2.5, 0.5,
                                     &total_pairs, &n_cells, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(n_cells, 2);
  EXPECT_GT(total_pairs, 0);
}

TEST(CApi_Voronoi2d, ExportTwoSites) {
  char err[256] = {};
  double sites[] = {0.0, 0.0, 2.0, 0.0};
  int total_pairs = 0, n_cells = 0;
  ASSERT_EQ(scs_voronoi_cells_2d_size(sites, 2, -0.5, -0.5, 2.5, 0.5,
                                      &total_pairs, &n_cells, err, 256),
            SCS_OK)
      << err;
  std::vector<double> xy(static_cast<std::size_t>(2 * total_pairs), 0.0);
  std::vector<int> cell_start(static_cast<std::size_t>(n_cells + 1), -1);
  int out_xy_n = 0;
  int rc = scs_voronoi_cells_2d(sites, 2, -0.5, -0.5, 2.5, 0.5, xy.data(),
                                total_pairs, &out_xy_n, cell_start.data(),
                                n_cells + 1, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_xy_n, total_pairs);
  EXPECT_EQ(cell_start[0], 0);
  EXPECT_EQ(cell_start[2], out_xy_n);
  EXPECT_GT(cell_start[1] - cell_start[0], 0);
  EXPECT_GT(cell_start[2] - cell_start[1], 0);
}

TEST(CApi_Voronoi2d, HeapMatchesTwoStepExport) {
  char err[256] = {};
  double sites[] = {0.0, 0.0, 2.0, 0.0};
  SCS_VoronoiCellsHeap heap{};
  ASSERT_EQ(scs_voronoi_cells_2d_heap(sites, 2, -0.5, -0.5, 2.5, 0.5, &heap,
                                      err, 256),
            SCS_OK)
      << err;
  ASSERT_GT(heap.n_xy_pairs, 0);
  EXPECT_EQ(heap.cell_start_len, 3);
  std::vector<double> xy(static_cast<size_t>(2 * heap.n_xy_pairs));
  std::vector<int> cs(static_cast<size_t>(heap.cell_start_len));
  int out_xy_n = 0;
  ASSERT_EQ(scs_voronoi_cells_2d(sites, 2, -0.5, -0.5, 2.5, 0.5, xy.data(),
                                 heap.n_xy_pairs, &out_xy_n, cs.data(),
                                 heap.cell_start_len, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out_xy_n, heap.n_xy_pairs);
  for (int i = 0; i < heap.n_xy_pairs * 2; ++i) {
    EXPECT_NEAR(heap.xy[i], xy[static_cast<size_t>(i)], 1e-12) << "i=" << i;
  }
  for (int j = 0; j < heap.cell_start_len; ++j) {
    EXPECT_EQ(heap.cell_start[j], cs[static_cast<size_t>(j)]) << "j=" << j;
  }
  scs_voronoi_cells_heap_destroy(&heap);
}

// Cells from the two-step export, one vector of (x, y) pairs per site.
static std::vector<std::vector<std::pair<double, double>>> voronoi_cells_via_c(
    const std::vector<double>& sites, double min_x, double min_y, double max_x,
    double max_y) {
  char err[256] = {};
  const int n_sites = static_cast<int>(sites.size() / 2);
  int total_pairs = 0, n_cells = 0;
  EXPECT_EQ(
      scs_voronoi_cells_2d_size(sites.data(), n_sites, min_x, min_y, max_x,
                                max_y, &total_pairs, &n_cells, err, 256),
      SCS_OK)
      << err;
  std::vector<double> xy(static_cast<std::size_t>(2 * total_pairs), 0.0);
  std::vector<int> cell_start(static_cast<std::size_t>(n_cells + 1), -1);
  int out_xy_n = 0;
  EXPECT_EQ(scs_voronoi_cells_2d(sites.data(), n_sites, min_x, min_y, max_x,
                                 max_y, xy.data(), total_pairs, &out_xy_n,
                                 cell_start.data(), n_cells + 1, err, 256),
            SCS_OK)
      << err;
  std::vector<std::vector<std::pair<double, double>>> cells(
      static_cast<std::size_t>(n_cells));
  for (int c = 0; c < n_cells; ++c) {
    for (int k = cell_start[static_cast<std::size_t>(c)];
         k < cell_start[static_cast<std::size_t>(c) + 1]; ++k) {
      cells[static_cast<std::size_t>(c)].emplace_back(
          xy[static_cast<std::size_t>(2 * k)],
          xy[static_cast<std::size_t>(2 * k + 1)]);
    }
  }
  return cells;
}

// The cell has exactly the expected vertices (any order, any start).
static void expect_voronoi_vertex_set(
    const std::vector<std::pair<double, double>>& cell,
    const std::vector<std::pair<double, double>>& expected, int cell_idx) {
  ASSERT_EQ(cell.size(), expected.size()) << "cell " << cell_idx;
  for (const auto& e : expected) {
    int hits = 0;
    for (const auto& p : cell) {
      if (std::abs(p.first - e.first) <= 1e-12 &&
          std::abs(p.second - e.second) <= 1e-12) {
        ++hits;
      }
    }
    EXPECT_EQ(hits, 1) << "cell " << cell_idx << ": vertex (" << e.first << ", "
                       << e.second << ") should appear exactly once";
  }
}

static double voronoi_cell_area(
    const std::vector<std::pair<double, double>>& cell) {
  double twice = 0.0;
  for (std::size_t i = 0; i < cell.size(); ++i) {
    const auto& a = cell[i];
    const auto& b = cell[(i + 1) % cell.size()];
    twice += a.first * b.second - b.first * a.second;
  }
  return twice / 2.0;
}

TEST(CApi_Voronoi2d, TwoSitesVertexValues) {
  // Sites (0,0) and (2,0): two rectangles split at x = 1.
  auto cells = voronoi_cells_via_c({0.0, 0.0, 2.0, 0.0}, -0.5, -0.5, 2.5, 0.5);
  ASSERT_EQ(cells.size(), 2u);
  expect_voronoi_vertex_set(
      cells[0], {{-0.5, -0.5}, {1.0, -0.5}, {1.0, 0.5}, {-0.5, 0.5}}, 0);
  expect_voronoi_vertex_set(
      cells[1], {{1.0, -0.5}, {2.5, -0.5}, {2.5, 0.5}, {1.0, 0.5}}, 1);
}

TEST(CApi_Voronoi2d, DividingLineThroughTwoBoxCorners) {
  // Sites (0,0) and (1,1) in [-1,2]^2: the dividing line x + y = 1 passes
  // through two box corners. Both cells were empty before the fix of
  // review finding S02b-004.
  auto cells = voronoi_cells_via_c({0.0, 0.0, 1.0, 1.0}, -1.0, -1.0, 2.0, 2.0);
  ASSERT_EQ(cells.size(), 2u);
  expect_voronoi_vertex_set(cells[0], {{-1.0, -1.0}, {2.0, -1.0}, {-1.0, 2.0}},
                            0);
  expect_voronoi_vertex_set(cells[1], {{2.0, -1.0}, {2.0, 2.0}, {-1.0, 2.0}},
                            1);
}

TEST(CApi_Voronoi2d, ThreeSitesEveryCellPresent) {
  // Sites (0,0), (2,0), (0,2) in [-1,3]^2: the line y = x passes through the
  // corner (1,1) made by the other two lines and through two box corners.
  // Only site 0 got a cell before the fix of review finding S02b-004.
  const std::vector<double> sites = {0.0, 0.0, 2.0, 0.0, 0.0, 2.0};
  auto cells = voronoi_cells_via_c(sites, -1.0, -1.0, 3.0, 3.0);
  ASSERT_EQ(cells.size(), 3u);
  expect_voronoi_vertex_set(
      cells[0], {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}}, 0);
  expect_voronoi_vertex_set(
      cells[1], {{1.0, -1.0}, {3.0, -1.0}, {3.0, 3.0}, {1.0, 1.0}}, 1);
  expect_voronoi_vertex_set(
      cells[2], {{-1.0, 1.0}, {1.0, 1.0}, {3.0, 3.0}, {-1.0, 3.0}}, 2);
  double total = 0.0;
  for (const auto& cell : cells) total += voronoi_cell_area(cell);
  EXPECT_NEAR(total, 16.0, 1e-12);

  // The heap export gives the same three cells.
  char err[256] = {};
  SCS_VoronoiCellsHeap heap{};
  ASSERT_EQ(scs_voronoi_cells_2d_heap(sites.data(), 3, -1.0, -1.0, 3.0, 3.0,
                                      &heap, err, 256),
            SCS_OK)
      << err;
  ASSERT_EQ(heap.cell_start_len, 4);
  EXPECT_EQ(heap.n_xy_pairs, 12);
  for (int c = 0; c < 3; ++c) {
    EXPECT_EQ(heap.cell_start[c + 1] - heap.cell_start[c], 4) << "cell " << c;
  }
  scs_voronoi_cells_heap_destroy(&heap);
}

TEST(CApi_Voronoi2d, SitesOnTheBoxCorners) {
  // One site on each corner of [0,2]^2: four unit squares.
  auto cells = voronoi_cells_via_c({0.0, 0.0, 2.0, 0.0, 2.0, 2.0, 0.0, 2.0},
                                   0.0, 0.0, 2.0, 2.0);
  ASSERT_EQ(cells.size(), 4u);
  expect_voronoi_vertex_set(
      cells[0], {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}}, 0);
  expect_voronoi_vertex_set(
      cells[1], {{1.0, 0.0}, {2.0, 0.0}, {2.0, 1.0}, {1.0, 1.0}}, 1);
  expect_voronoi_vertex_set(
      cells[2], {{1.0, 1.0}, {2.0, 1.0}, {2.0, 2.0}, {1.0, 2.0}}, 2);
  expect_voronoi_vertex_set(
      cells[3], {{0.0, 1.0}, {1.0, 1.0}, {1.0, 2.0}, {0.0, 2.0}}, 3);
  double total = 0.0;
  for (const auto& cell : cells) total += voronoi_cell_area(cell);
  EXPECT_NEAR(total, 4.0, 1e-12);
}

TEST(CApi_Voronoi2d, InvalidNSites) {
  char err[256] = {};
  double sites[] = {0.0, 0.0};
  int total_pairs = -1, n_cells = -1;
  int rc = scs_voronoi_cells_2d_size(sites, 0, 0, 0, 1, 1, &total_pairs,
                                     &n_cells, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(err[0], '\0');
}

TEST(CApi_Voronoi2d, InvalidBbox) {
  char err[256] = {};
  double sites[] = {0.0, 0.0};
  int total_pairs = -1, n_cells = -1;
  int rc = scs_voronoi_cells_2d_size(sites, 1, 1.0, 0, 0.5, 1, &total_pairs,
                                     &n_cells, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

// ---------------------------------------------------------------------------
// WinSet interval 1D (C2.9)
// ---------------------------------------------------------------------------

TEST(CApi_WinsetInterval1d, NonEmptyResult) {
  char err[256] = {};
  double voters[] = {-1.0, 0.0, 1.0};
  double lo = 0.0, hi = 0.0;
  int rc = scs_winset_interval_1d(voters, 3, 2.0, &lo, &hi, err, 256);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_FALSE(std::isnan(lo));
  EXPECT_FALSE(std::isnan(hi));
  // voters {-1,0,1}, seat 2: WinSet = (-2, 2)
  EXPECT_NEAR(lo, -2.0, 1e-9);
  EXPECT_NEAR(hi, 2.0, 1e-9);
}

TEST(CApi_WinsetInterval1d, MedianSeatIsEmpty) {
  char err[256] = {};
  double voters[] = {-1.0, 0.0, 1.0};
  double lo = 99.0, hi = 99.0;
  int rc = scs_winset_interval_1d(voters, 3, 0.0, &lo, &hi, err, 256);
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_TRUE(std::isnan(lo));
  EXPECT_TRUE(std::isnan(hi));
}

TEST(CApi_WinsetInterval1d, NullArgError) {
  char err[256] = {};
  double lo, hi;
  int rc = scs_winset_interval_1d(nullptr, 3, 0.0, &lo, &hi, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_WinsetInterval1d, ZeroVotersError) {
  char err[256] = {};
  double voters[] = {0.0};
  double lo, hi;
  int rc = scs_winset_interval_1d(voters, 0, 0.0, &lo, &hi, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_Winset, Clone) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  SCS_Winset* clone = scs_winset_clone(ws, err, 256);
  ASSERT_NE(clone, nullptr) << err;
  int e1 = -1, e2 = -1;
  EXPECT_EQ(scs_winset_is_empty(ws, &e1, err, 256), SCS_OK);
  EXPECT_EQ(scs_winset_is_empty(clone, &e2, err, 256), SCS_OK);
  EXPECT_EQ(e1, e2);
  scs_winset_destroy(ws);
  scs_winset_destroy(clone);
}

TEST(CApi_Winset, BooleanUnion_NonEmpty) {
  double voters[] = {0.0, 0.0, 2.0, 0.0, 1.0, 2.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws1 = scs_winset_2d(0.5, 0.3, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                  SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  SCS_Winset* ws2 = scs_winset_2d(1.5, 0.3, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                  SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  ASSERT_NE(ws1, nullptr) << err;
  ASSERT_NE(ws2, nullptr) << err;
  SCS_Winset* u = scs_winset_union(ws1, ws2, err, 256);
  ASSERT_NE(u, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(u, &is_empty, err, 256), SCS_OK);
  EXPECT_EQ(is_empty, 0);
  scs_winset_destroy(ws1);
  scs_winset_destroy(ws2);
  scs_winset_destroy(u);
}

TEST(CApi_Winset, BooleanIntersection_SelfIsNonEmpty) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  SCS_Winset* inter = scs_winset_intersection(ws, ws, err, 256);
  ASSERT_NE(inter, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(inter, &is_empty, err, 256), SCS_OK);
  EXPECT_EQ(is_empty, 0);
  scs_winset_destroy(ws);
  scs_winset_destroy(inter);
}

TEST(CApi_Winset, BooleanDifference_SelfIsEmpty) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  SCS_Winset* diff = scs_winset_difference(ws, ws, err, 256);
  ASSERT_NE(diff, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(diff, &is_empty, err, 256), SCS_OK);
  EXPECT_EQ(is_empty, 1);
  scs_winset_destroy(ws);
  scs_winset_destroy(diff);
}

TEST(CApi_Winset, Error_NullVoters) {
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws = scs_winset_2d(0.0, 0.0, nullptr, 3, &dc, SCS_MAJORITY_SIMPLE,
                                 SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  EXPECT_EQ(ws, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_Winset, WeightedWinset_NonEmpty) {
  double voters[] = {0.0, 0.0, 2.0, 0.0, 1.0, 2.0};
  double weights[] = {1.0, 1.0, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws =
      scs_weighted_winset_2d(1.0, 0.667, voters, 3, weights, &dc, 0.5,
                             SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(ws, &is_empty, err, 256), SCS_OK);
  EXPECT_EQ(is_empty, 0);
  scs_winset_destroy(ws);
}

TEST(CApi_Winset, VetoWinset_VetoAtSQGivesEmpty) {
  // Veto player at SQ: their preferred region is empty → result is empty.
  double voters[] = {0.0, 0.0, 2.0, 0.0, 1.0, 2.0};
  double veto[] = {1.0, 0.667};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws = scs_winset_with_veto_2d(
      1.0, 0.667, voters, 3, &dc, veto, 1, SCS_MAJORITY_SIMPLE,
      SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  ASSERT_NE(ws, nullptr) << err;
  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(ws, &is_empty, err, 256), SCS_OK);
  EXPECT_EQ(is_empty, 1);
  scs_winset_destroy(ws);
}

// ---------------------------------------------------------------------------
// scs_yolk_2d  (C3)
// ---------------------------------------------------------------------------

TEST(CApi_Yolk, EquilateralTriangle_CenterAndRadius) {
  // 3 voters at equilateral triangle: (0,0), (2,0), (1,√3). The Yolk of
  // three voters is the incircle: centre (1, √3/3), radius √3/3.
  const double sq3 = std::sqrt(3.0);
  double voters[] = {0.0, 0.0, 2.0, 0.0, 1.0, sq3};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  int rc = scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_NEAR(yolk.center_x, 1.0, 1e-9);
  EXPECT_NEAR(yolk.center_y, sq3 / 3.0, 1e-9);
  EXPECT_NEAR(yolk.radius, sq3 / 3.0, 1e-9);
}

// Owner decision Q14's test case: the right triangle (0,0), (4,0), (0,3)
// has the incircle with centre (1,1) and radius 1. The old solver returned
// centre (1.333, 1) and radius 1.333 (S04f-001).
TEST(CApi_Yolk, RightTriangle_Incircle) {
  double voters[] = {0.0, 0.0, 4.0, 0.0, 0.0, 3.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  ASSERT_EQ(scs_yolk_2d(voters, 3, &dc, 2, &yolk, err, 256), SCS_OK) << err;
  EXPECT_NEAR(yolk.center_x, 1.0, 1e-12);
  EXPECT_NEAR(yolk.center_y, 1.0, 1e-12);
  EXPECT_NEAR(yolk.radius, 1.0, 1e-12);
}

// Realistic coordinate scale (S04f-006, S03b-004): the old solver returned
// NaN with SCS_OK here.
TEST(CApi_Yolk, LargeCoordinates_Finite) {
  const double o = 3e7;
  double voters[] = {o, o, o + 4.0, o, o, o + 3.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  ASSERT_EQ(scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
            SCS_OK)
      << err;
  EXPECT_NEAR(yolk.center_x, o + 1.0, 1e-6);
  EXPECT_NEAR(yolk.center_y, o + 1.0, 1e-6);
  EXPECT_NEAR(yolk.radius, 1.0, 1e-6);
}

// Even number of voters: Tovey's (1992, p. 270) rectangle. The centre
// closest to the voter mean is (1, 0.5) (owner decision Q22).
TEST(CApi_Yolk, Rectangle_EvenVoters) {
  double voters[] = {0.0, 0.0, 2.0, 0.0, 0.0, 1.0, 2.0, 1.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  ASSERT_EQ(scs_yolk_2d(voters, 4, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
            SCS_OK)
      << err;
  EXPECT_NEAR(yolk.center_x, 1.0, 1e-8);
  EXPECT_NEAR(yolk.center_y, 0.5, 1e-8);
  EXPECT_NEAR(yolk.radius, 1.0, 1e-9);
}

TEST(CApi_Yolk, CollinearVoters_RadiusZero) {
  // Median voter at (1,0) is Condorcet winner → Yolk radius 0 there.
  double voters[] = {0.0, 0.0, 1.0, 0.0, 2.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  int rc = scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256);
  EXPECT_EQ(rc, SCS_OK) << err;
  EXPECT_NEAR(yolk.radius, 0.0, 1e-12);
  EXPECT_NEAR(yolk.center_x, 1.0, 1e-12);
  EXPECT_NEAR(yolk.center_y, 0.0, 1e-12);
}

// Equal positive weights only rescale distances, so they give the same Yolk.
TEST(CApi_Yolk, EqualWeights_Accepted) {
  double voters[] = {0.0, 0.0, 4.0, 0.0, 0.0, 3.0};
  double w[2] = {2.5, 2.5};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  ASSERT_EQ(scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
            SCS_OK)
      << err;
  EXPECT_NEAR(yolk.radius, 1.0, 1e-12);
}

// The Yolk is Euclidean only (owner decision Q14, S03b-010).
TEST(CApi_Yolk, Error_NonEuclideanOrUnequalWeights) {
  double voters[] = {0.0, 0.0, 4.0, 0.0, 0.0, 3.0};
  SCS_Yolk2d yolk{};
  char err[256] = {};
  double w[2] = {1.0, 1.0};
  for (SCS_DistanceType t :
       {SCS_DIST_MANHATTAN, SCS_DIST_CHEBYSHEV, SCS_DIST_MINKOWSKI}) {
    SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
    dc.distance_type = t;
    dc.order_p = 3.0;
    err[0] = '\0';
    EXPECT_EQ(scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("Euclidean"), std::string::npos) << err;
  }
  for (auto weights :
       {std::array<double, 2>{1.0, 2.0}, std::array<double, 2>{0.0, 0.0},
        std::array<double, 2>{-1.0, -1.0}}) {
    SCS_DistanceConfig dc = make_euclidean_dist(weights.data(), 2);
    err[0] = '\0';
    EXPECT_EQ(scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("equal positive"), std::string::npos)
        << err;
  }
}

// Simple majority only (owner decision Q22).
TEST(CApi_Yolk, Error_Supermajority) {
  double voters[] = {0.0, 0.0, 4.0, 0.0, 0.0, 3.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  for (int k : {0, 1, 3, 4}) {
    err[0] = '\0';
    EXPECT_EQ(scs_yolk_2d(voters, 3, &dc, k, &yolk, err, 256),
              SCS_ERROR_INVALID_ARGUMENT)
        << "k = " << k;
    EXPECT_NE(std::string(err).find("simple majority"), std::string::npos)
        << err;
  }
}

TEST(CApi_Yolk, Error_TooFewVoters) {
  double voters[] = {0.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  int rc = scs_yolk_2d(voters, 1, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_Yolk, Error_NullVoters) {
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  SCS_Yolk2d yolk{};
  char err[256] = {};
  int rc = scs_yolk_2d(nullptr, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_Yolk, Error_NullDistConfigAndNonFinite) {
  double voters[] = {0.0, 0.0, 4.0, 0.0, 0.0, 3.0};
  SCS_Yolk2d yolk{};
  char err[256] = {};
  EXPECT_EQ(
      scs_yolk_2d(voters, 3, nullptr, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
      SCS_ERROR_INVALID_ARGUMENT);
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  voters[3] = std::numeric_limits<double>::quiet_NaN();
  EXPECT_EQ(scs_yolk_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &yolk, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
}

// ==========================================================================
// C4 — Copeland scores and winner
// ==========================================================================

// 3 voters on x-axis; A=(1,0) is the Condorcet winner.
// Scores: A=+2, B=0, C=-2.
static const double kC4Alts[] = {1.0, 0.0,   // idx 0 = A (Condorcet winner)
                                 0.0, 0.0,   // idx 1 = B
                                 3.0, 0.0};  // idx 2 = C
static const double kC4Voters[] = {0.0, 0.0, 1.0, 0.0, 3.0, 0.0};

static SCS_DistanceConfig make_euc2d() {
  static double w[2] = {1.0, 1.0};
  return make_euclidean_dist(w, 2);
}

TEST(CApi_Copeland, Scores_CondorcetWinnerHasMaxScore) {
  SCS_DistanceConfig dc = make_euc2d();
  int scores[3] = {};
  char err[256] = {};
  int rc = scs_copeland_scores_2d(kC4Alts, 3, kC4Voters, 3, &dc,
                                  SCS_MAJORITY_SIMPLE, scores, 3, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(scores[0], 2);
  EXPECT_EQ(scores[1], 0);
  EXPECT_EQ(scores[2], -2);
}

// Review findings S02c-002 and S04b-014. 4 voters at x, 3 at y and 1 at the
// same distance from both: under a simple majority x beats y (4 > 3); with
// k = 5 typed as a whole number the pair is a tie (4 < 5).
TEST(CApi_Copeland, Scores_EquidistantVoterCountsForNeitherSide) {
  SCS_DistanceConfig dc = make_euc2d();
  const double alts[] = {0.0, 0.0, 2.0, 0.0};
  const double voters[] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                           2.0, 0.0, 2.0, 0.0, 2.0, 0.0, 1.0, 5.0};
  int scores[2] = {};
  char err[256] = {};
  ASSERT_EQ(scs_copeland_scores_2d(alts, 2, voters, 8, &dc, SCS_MAJORITY_SIMPLE,
                                   scores, 2, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(scores[0], 1);
  EXPECT_EQ(scores[1], -1);
  ASSERT_EQ(
      scs_copeland_scores_2d(alts, 2, voters, 8, &dc, 5, scores, 2, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(scores[0], 0);
  EXPECT_EQ(scores[1], 0);
  int idx = -1;
  ASSERT_EQ(scs_copeland_winner_2d(alts, 2, voters, 8, &dc, SCS_MAJORITY_SIMPLE,
                                   &idx, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(idx, 0);
}

// The review's 8-voter case: the matrix from scs_pairwise_matrix_2d, ranked
// by scs_pairwise_ranking_from_matrix, gives the order of the scores from
// scs_copeland_scores_2d (2, 4, -2, -4, 0, so 1, 0, 4, 2, 3). A whole-number
// k keeps "at least k voters prefer"; with k = 1 a pair in which both sides
// reach k nets to 0.
TEST(CApi_Copeland, Scores_AgreeWithPairwiseRanking) {
  SCS_DistanceConfig dc = make_euc2d();
  const double voters[] = {0.0,  -2.0, -2.0, 2.0,  -3.0, 1.0, -3.0, -3.0,
                           -3.0, 3.0,  1.0,  -2.0, -2.0, 2.0, -2.0, 0.0};
  const double alts[] = {0.0, 2.0, 0.0, 0.0, 2.0, 2.0, 2.0, 3.0, 1.0, -1.0};
  char err[256] = {};
  int scores[5] = {};
  ASSERT_EQ(scs_copeland_scores_2d(alts, 5, voters, 8, &dc, SCS_MAJORITY_SIMPLE,
                                   scores, 5, err, 256),
            SCS_OK)
      << err;
  const int expected_simple[5] = {2, 4, -2, -4, 0};
  for (int i = 0; i < 5; ++i) EXPECT_EQ(scores[i], expected_simple[i]) << i;

  SCS_PairwiseResult mat[25] = {};
  ASSERT_EQ(scs_pairwise_matrix_2d(alts, 5, voters, 8, &dc, SCS_MAJORITY_SIMPLE,
                                   mat, 25, err, 256),
            SCS_OK)
      << err;
  int ranking[5] = {};
  ASSERT_EQ(
      scs_pairwise_ranking_from_matrix(mat, 5, SCS_TIEBREAK_SMALLEST_INDEX,
                                       nullptr, nullptr, ranking, 5, err, 256),
      SCS_OK)
      << err;
  const int expected_ranking[5] = {1, 0, 4, 2, 3};
  for (int i = 0; i < 5; ++i) EXPECT_EQ(ranking[i], expected_ranking[i]) << i;

  ASSERT_EQ(
      scs_copeland_scores_2d(alts, 5, voters, 8, &dc, 5, scores, 5, err, 256),
      SCS_OK)
      << err;
  const int expected_k5[5] = {3, 3, -2, -4, 0};
  for (int i = 0; i < 5; ++i) EXPECT_EQ(scores[i], expected_k5[i]) << i;
  ASSERT_EQ(
      scs_copeland_scores_2d(alts, 5, voters, 8, &dc, 1, scores, 5, err, 256),
      SCS_OK)
      << err;
  const int expected_k1[5] = {2, 2, -2, -2, 0};
  for (int i = 0; i < 5; ++i) EXPECT_EQ(scores[i], expected_k1[i]) << i;
}

TEST(CApi_Copeland, WinnerIndex_CondorcetWinner) {
  SCS_DistanceConfig dc = make_euc2d();
  int idx = -1;
  char err[256] = {};
  int rc = scs_copeland_winner_2d(kC4Alts, 3, kC4Voters, 3, &dc,
                                  SCS_MAJORITY_SIMPLE, &idx, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(idx, 0);
}

TEST(CApi_Copeland, Error_NullAlts) {
  SCS_DistanceConfig dc = make_euc2d();
  int scores[3] = {};
  char err[256] = {};
  int rc = scs_copeland_scores_2d(nullptr, 3, kC4Voters, 3, &dc,
                                  SCS_MAJORITY_SIMPLE, scores, 3, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

// ==========================================================================
// C4 — Condorcet winner and core
// ==========================================================================

TEST(CApi_Condorcet, HasWinner_CondorcetWinnerExists) {
  SCS_DistanceConfig dc = make_euc2d();
  int found = -1;
  char err[256] = {};
  int rc = scs_has_condorcet_winner_2d(kC4Alts, 3, kC4Voters, 3, &dc,
                                       SCS_MAJORITY_SIMPLE, &found, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(found, 1);
}

TEST(CApi_Condorcet, CondorcetWinner_CorrectIndex) {
  SCS_DistanceConfig dc = make_euc2d();
  int found = -1, idx = -1;
  char err[256] = {};
  int rc = scs_condorcet_winner_2d(kC4Alts, 3, kC4Voters, 3, &dc,
                                   SCS_MAJORITY_SIMPLE, &found, &idx, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(found, 1);
  EXPECT_EQ(idx, 0);
}

TEST(CApi_Condorcet, Error_NullVoters) {
  SCS_DistanceConfig dc = make_euc2d();
  int found = -1;
  char err[256] = {};
  int rc = scs_has_condorcet_winner_2d(kC4Alts, 3, nullptr, 3, &dc,
                                       SCS_MAJORITY_SIMPLE, &found, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_Core, CollinearVoters_CoreFound) {
  SCS_DistanceConfig dc = make_euc2d();
  int found = -1;
  double cx = 0.0, cy = 0.0;
  char err[256] = {};
  // Voters on x-axis; median voter at (1,0) is Condorcet winner.
  int rc = scs_core_2d(kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE, &found, &cx, &cy,
                       err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(found, 1);
  EXPECT_NEAR(cx, 1.0, 0.1);
  EXPECT_NEAR(cy, 0.0, 0.1);
}

TEST(CApi_Core, Error_NullFound) {
  SCS_DistanceConfig dc = make_euc2d();
  double cx = 0.0, cy = 0.0;
  char err[256] = {};
  int rc = scs_core_2d(kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE, nullptr, &cx,
                       &cy, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

// ==========================================================================
// C4 — Uncovered set (discrete)
// ==========================================================================

TEST(CApi_UncoveredSet, CondorcetWinner_SizeQuery) {
  SCS_DistanceConfig dc = make_euc2d();
  int out_n = -1;
  char err[256] = {};
  int rc =
      scs_uncovered_set_2d(kC4Alts, 3, kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                           nullptr, 0, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, 1);
}

TEST(CApi_UncoveredSet, CondorcetWinner_Index) {
  SCS_DistanceConfig dc = make_euc2d();
  int indices[3] = {-1, -1, -1};
  int out_n = -1;
  char err[256] = {};
  int rc =
      scs_uncovered_set_2d(kC4Alts, 3, kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                           indices, 3, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  ASSERT_EQ(out_n, 1);
  EXPECT_EQ(indices[0], 0);
}

TEST(CApi_UncoveredSet, BufferTooSmall) {
  SCS_DistanceConfig dc = make_euc2d();
  int tiny[0] = {};
  int out_n = -1;
  char err[256] = {};
  int rc = scs_uncovered_set_2d(kC4Alts, 3, kC4Voters, 3, &dc,
                                SCS_MAJORITY_SIMPLE, tiny, 0, &out_n, err, 256);
  // size-query with capacity 0 is not an error
  EXPECT_EQ(rc, SCS_OK);
  EXPECT_EQ(out_n, 1);
}

// Each alternative keeps its own index (review findings S03b-003, S04f-003).

TEST(CApi_UncoveredSet, WinnerInLastPlace_ReportsItsIndex) {
  // kC4Alts with the Condorcet winner (1,0) moved from index 0 to index 2.
  const double alts[] = {0.0, 0.0, 3.0, 0.0, 1.0, 0.0};
  SCS_DistanceConfig dc = make_euc2d();
  int indices[3] = {-1, -1, -1};
  int out_n = -1;
  char err[256] = {};
  int rc = scs_uncovered_set_2d(alts, 3, kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                indices, 3, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  ASSERT_EQ(out_n, 1);
  EXPECT_EQ(indices[0], 2);
}

TEST(CApi_UncoveredSet, TwoUncoveredAlternativesAtOnePoint) {
  const double alts[] = {1.0, 1.0, 1.0, 1.0, 3.0, 3.0};
  const double voters[] = {1.0, 1.0, 1.0, 1.1, 1.1, 1.0};
  SCS_DistanceConfig dc = make_euc2d();
  int indices[3] = {-1, -1, -1};
  int out_n = -1;
  char err[256] = {};
  int rc = scs_uncovered_set_2d(alts, 3, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                indices, 3, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  ASSERT_EQ(out_n, 2);
  EXPECT_EQ(indices[0], 0);
  EXPECT_EQ(indices[1], 1);
}

TEST(CApi_UncoveredSet, CycleWithARepeatedAlternative_AllUncovered) {
  // A Condorcet cycle over alternatives 0, 1, 2; alternative 3 repeats
  // alternative 1. Nothing is covered, so all four indices are reported.
  const double alts[] = {0.0, 1.0, 1.0, 0.0, -1.0, 0.0, 1.0, 0.0};
  const double voters[] = {0.3, 1.0, 1.0, -2.0, -1.0, 0.3};
  SCS_DistanceConfig dc = make_euc2d();
  int indices[4] = {-1, -1, -1, -1};
  int out_n = -1;
  char err[256] = {};
  int rc = scs_uncovered_set_2d(alts, 4, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                                indices, 4, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  ASSERT_EQ(out_n, 4);
  for (int i = 0; i < 4; ++i) EXPECT_EQ(indices[i], i);
}

// ==========================================================================
// C4 — Uncovered set boundary (continuous)
// ==========================================================================

TEST(CApi_UncoveredSetBoundary, SizeQuery_NonEmpty) {
  // 5-voter pentagon provides a non-trivial uncovered set region.
  const double pi = 3.14159265358979323846;
  double voters[10];
  for (int i = 0; i < 5; ++i) {
    voters[2 * i] = std::cos(2.0 * pi * i / 5.0);
    voters[2 * i + 1] = std::sin(2.0 * pi * i / 5.0);
  }
  SCS_DistanceConfig dc = make_euc2d();
  int pairs = -1;
  char err[256] = {};
  int rc = scs_uncovered_set_boundary_size_2d(
      voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE, &pairs, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_GT(pairs, 0);
}

TEST(CApi_UncoveredSetBoundary, FillBuffer) {
  const double pi = 3.14159265358979323846;
  double voters[10];
  for (int i = 0; i < 5; ++i) {
    voters[2 * i] = std::cos(2.0 * pi * i / 5.0);
    voters[2 * i + 1] = std::sin(2.0 * pi * i / 5.0);
  }
  SCS_DistanceConfig dc = make_euc2d();
  int pairs = -1;
  char err[256] = {};
  scs_uncovered_set_boundary_size_2d(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE,
                                     &pairs, err, 256);
  std::vector<double> buf(static_cast<size_t>(pairs * 2));
  int out_n = -1;
  int rc = scs_uncovered_set_boundary_2d(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE,
                                         buf.data(), pairs, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, pairs);
}

TEST(CApi_UncoveredSetBoundary, HeapMatchesFill) {
  const double pi = 3.14159265358979323846;
  double voters[10];
  for (int i = 0; i < 5; ++i) {
    voters[2 * i] = std::cos(2.0 * pi * i / 5.0);
    voters[2 * i + 1] = std::sin(2.0 * pi * i / 5.0);
  }
  SCS_DistanceConfig dc = make_euc2d();
  char err[256] = {};
  double* heap_xy = nullptr;
  int n_pairs = 0;
  ASSERT_EQ(
      scs_uncovered_set_boundary_2d_heap(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE,
                                         &heap_xy, &n_pairs, err, 256),
      SCS_OK)
      << err;
  ASSERT_GT(n_pairs, 0);
  std::vector<double> buf(static_cast<size_t>(n_pairs * 2));
  int out_n = -1;
  ASSERT_EQ(
      scs_uncovered_set_boundary_2d(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE,
                                    buf.data(), n_pairs, &out_n, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(out_n, n_pairs);
  for (int i = 0; i < n_pairs * 2; ++i) {
    EXPECT_NEAR(heap_xy[i], buf[static_cast<size_t>(i)], 1e-12) << "i=" << i;
  }
  scs_heap_free(heap_xy);
}

// ==========================================================================
// C4 — Heart (discrete)
// ==========================================================================

TEST(CApi_Heart, CondorcetWinner_SizeQuery) {
  SCS_DistanceConfig dc = make_euc2d();
  int out_n = -1;
  char err[256] = {};
  int rc = scs_heart_2d(kC4Alts, 3, kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                        nullptr, 0, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, 1);
}

TEST(CApi_Heart, CondorcetWinner_Index) {
  SCS_DistanceConfig dc = make_euc2d();
  int indices[3] = {-1, -1, -1};
  int out_n = -1;
  char err[256] = {};
  int rc = scs_heart_2d(kC4Alts, 3, kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                        indices, 3, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  ASSERT_EQ(out_n, 1);
  EXPECT_EQ(indices[0], 0);
}

TEST(CApi_Heart, Error_NullAlts) {
  SCS_DistanceConfig dc = make_euc2d();
  int out_n = -1;
  char err[256] = {};
  int rc = scs_heart_2d(nullptr, 3, kC4Voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                        nullptr, 0, &out_n, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

// ==========================================================================
// C4 — Heart boundary (continuous)
// ==========================================================================

TEST(CApi_HeartBoundary, SizeQuery_NonEmpty) {
  const double pi = 3.14159265358979323846;
  double voters[10];
  for (int i = 0; i < 5; ++i) {
    voters[2 * i] = std::cos(2.0 * pi * i / 5.0);
    voters[2 * i + 1] = std::sin(2.0 * pi * i / 5.0);
  }
  SCS_DistanceConfig dc = make_euc2d();
  int pairs = -1;
  char err[256] = {};
  int rc = scs_heart_boundary_size_2d(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE,
                                      &pairs, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_GT(pairs, 0);
}

TEST(CApi_HeartBoundary, FillBuffer) {
  const double pi = 3.14159265358979323846;
  double voters[10];
  for (int i = 0; i < 5; ++i) {
    voters[2 * i] = std::cos(2.0 * pi * i / 5.0);
    voters[2 * i + 1] = std::sin(2.0 * pi * i / 5.0);
  }
  SCS_DistanceConfig dc = make_euc2d();
  int pairs = -1;
  char err[256] = {};
  scs_heart_boundary_size_2d(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE, &pairs,
                             err, 256);
  std::vector<double> buf(static_cast<size_t>(pairs * 2));
  int out_n = -1;
  int rc = scs_heart_boundary_2d(voters, 5, &dc, 5, SCS_MAJORITY_SIMPLE,
                                 buf.data(), pairs, &out_n, err, 256);
  ASSERT_EQ(rc, SCS_OK) << err;
  EXPECT_EQ(out_n, pairs);
}

// ==========================================================================
// C5 — Profile: build from spatial model
// ==========================================================================

TEST(CApi_Profile, BuildSpatial_CorrectRankings) {
  // Voter 0=(0,0) is closer to Alt 0=(0,1); Voter 1=(2,0) to Alt 1=(2,1).
  double alts[] = {0.0, 1.0, 2.0, 1.0};
  double voters[] = {0.0, 0.0, 2.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* p = scs_profile_build_spatial(alts, 2, voters, 2, &dc, err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n_voters = 0, n_alts = 0;
  ASSERT_EQ(scs_profile_dims(p, &n_voters, &n_alts, err, 256), SCS_OK) << err;
  EXPECT_EQ(n_voters, 2);
  EXPECT_EQ(n_alts, 2);

  int ranking0[2] = {}, ranking1[2] = {};
  ASSERT_EQ(scs_profile_get_ranking(p, 0, ranking0, 2, err, 256), SCS_OK)
      << err;
  ASSERT_EQ(scs_profile_get_ranking(p, 1, ranking1, 2, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(ranking0[0], 0);  // voter 0 top-ranked alt is 0
  EXPECT_EQ(ranking1[0], 1);  // voter 1 top-ranked alt is 1

  scs_profile_destroy(p);
}

TEST(CApi_Profile, BuildSpatial_Error_NullAlts) {
  double voters[] = {0.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* p =
      scs_profile_build_spatial(nullptr, 1, voters, 1, &dc, err, 256);
  EXPECT_EQ(p, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
}

// ==========================================================================
// C5 — Profile: from utility matrix
// ==========================================================================

TEST(CApi_Profile, FromUtilityMatrix_CorrectRankings) {
  // utilities[voter * n_alts + alt]: voter 0 prefers alt 0, voter 1 prefers
  // alt 1.
  double utils[] = {2.0, 1.0, 1.0, 2.0};
  char err[256] = {};
  SCS_Profile* p = scs_profile_from_utility_matrix(utils, 2, 2, err, 256);
  ASSERT_NE(p, nullptr) << err;

  int ranking0[2] = {}, ranking1[2] = {};
  ASSERT_EQ(scs_profile_get_ranking(p, 0, ranking0, 2, err, 256), SCS_OK);
  ASSERT_EQ(scs_profile_get_ranking(p, 1, ranking1, 2, err, 256), SCS_OK);
  EXPECT_EQ(ranking0[0], 0);
  EXPECT_EQ(ranking1[0], 1);

  scs_profile_destroy(p);
}

TEST(CApi_Profile, FromUtilityMatrix_Error_NullPointer) {
  char err[256] = {};
  SCS_Profile* p = scs_profile_from_utility_matrix(nullptr, 2, 2, err, 256);
  EXPECT_EQ(p, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
}

// ==========================================================================
// C5 — Profile: impartial culture generator
// ==========================================================================

TEST(CApi_Profile, ImpartialCulture_CorrectDims) {
  SCS_StreamManager* mgr = scs_stream_manager_create(42u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  char err[256] = {};
  SCS_Profile* p = scs_profile_impartial_culture(5, 4, mgr, "test", err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n_voters = 0, n_alts = 0;
  ASSERT_EQ(scs_profile_dims(p, &n_voters, &n_alts, err, 256), SCS_OK);
  EXPECT_EQ(n_voters, 5);
  EXPECT_EQ(n_alts, 4);

  scs_profile_destroy(p);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_Profile, ImpartialCulture_Error_NullManager) {
  char err[256] = {};
  SCS_Profile* p = scs_profile_impartial_culture(3, 3, nullptr, "x", err, 256);
  EXPECT_EQ(p, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
}

// ==========================================================================
// C5 — Profile: uniform and gaussian spatial generators
// ==========================================================================

TEST(CApi_Profile, UniformSpatial_CorrectDims) {
  SCS_StreamManager* mgr = scs_stream_manager_create(7u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* p = scs_profile_uniform_spatial(10, 3, 2, -1.0, 1.0, &dc, mgr,
                                               "gen", err, 256);
  ASSERT_NE(p, nullptr) << err;

  int nv = 0, na = 0;
  ASSERT_EQ(scs_profile_dims(p, &nv, &na, err, 256), SCS_OK);
  EXPECT_EQ(nv, 10);
  EXPECT_EQ(na, 3);

  scs_profile_destroy(p);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_Profile, UniformSpatial_Error_BadDims) {
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* p =
      scs_profile_uniform_spatial(5, 3, 3, 0.0, 1.0, &dc, mgr, "g", err, 256);
  EXPECT_EQ(p, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_Profile, GaussianSpatial_CorrectDims) {
  SCS_StreamManager* mgr = scs_stream_manager_create(99u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* p = scs_profile_gaussian_spatial(8, 4, 2, 0.0, 1.0, &dc, mgr,
                                                "gauss", err, 256);
  ASSERT_NE(p, nullptr) << err;

  int nv = 0, na = 0;
  ASSERT_EQ(scs_profile_dims(p, &nv, &na, err, 256), SCS_OK);
  EXPECT_EQ(nv, 8);
  EXPECT_EQ(na, 4);

  scs_profile_destroy(p);
  scs_stream_manager_destroy(mgr);
}

// ==========================================================================
// C5.6 — Voter sampling: scs_draw_voters
// ==========================================================================

TEST(CApi_VoterSampler, Uniform_CorrectLength) {
  SCS_StreamManager* mgr = scs_stream_manager_create(42u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
  double out[20] = {};
  char err[256] = {};
  ASSERT_EQ(scs_draw_voters(10, 2, &cfg, mgr, "v", out, 20, err, 256), SCS_OK)
      << err;
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_VoterSampler, Uniform_AllInRange) {
  SCS_StreamManager* mgr = scs_stream_manager_create(7u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
  double out[400] = {};
  char err[256] = {};
  ASSERT_EQ(scs_draw_voters(200, 2, &cfg, mgr, "v", out, 400, err, 256), SCS_OK)
      << err;
  for (int i = 0; i < 400; ++i) {
    EXPECT_GE(out[i], -1.0);
    EXPECT_LE(out[i], 1.0);
  }
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_VoterSampler, Gaussian_AllFinite) {
  SCS_StreamManager* mgr = scs_stream_manager_create(3u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_GAUSSIAN, 0.0, 0.5};
  double out[200] = {};
  char err[256] = {};
  ASSERT_EQ(scs_draw_voters(100, 2, &cfg, mgr, "v", out, 200, err, 256), SCS_OK)
      << err;
  for (int i = 0; i < 200; ++i) EXPECT_TRUE(std::isfinite(out[i]));
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_VoterSampler, Error_NullConfig) {
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  double out[4] = {};
  char err[256] = {};
  int rc = scs_draw_voters(2, 2, nullptr, mgr, "v", out, 4, err, 256);
  EXPECT_NE(rc, SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_VoterSampler, Error_NullManager) {
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
  double out[4] = {};
  char err[256] = {};
  int rc = scs_draw_voters(2, 2, &cfg, nullptr, "v", out, 4, err, 256);
  EXPECT_NE(rc, SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_VoterSampler, Error_UnsupportedNDims) {
  SCS_StreamManager* mgr = scs_stream_manager_create(1u, nullptr, 0);
  ASSERT_NE(mgr, nullptr);
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
  double out[6] = {};
  char err[256] = {};
  int rc = scs_draw_voters(2, 3, &cfg, mgr, "v", out, 6, err, 256);
  EXPECT_NE(rc, SCS_OK);
  EXPECT_GT(std::strlen(err), 0u);
  scs_stream_manager_destroy(mgr);
}

// ==========================================================================
// C5 — Profile: bulk export and clone
// ==========================================================================

TEST(CApi_Profile, ExportRankings_MatchesGetRanking) {
  double alts[] = {0.0, 1.0, 2.0, 1.0, 4.0, 1.0};
  double voters[] = {0.0, 0.0, 2.0, 0.0, 4.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* p = scs_profile_build_spatial(alts, 3, voters, 3, &dc, err, 256);
  ASSERT_NE(p, nullptr) << err;

  int bulk[9] = {};
  ASSERT_EQ(scs_profile_export_rankings(p, bulk, 9, err, 256), SCS_OK) << err;

  for (int v = 0; v < 3; ++v) {
    int row[3] = {};
    ASSERT_EQ(scs_profile_get_ranking(p, v, row, 3, err, 256), SCS_OK);
    for (int r = 0; r < 3; ++r) {
      EXPECT_EQ(bulk[v * 3 + r], row[r]) << "voter " << v << " rank " << r;
    }
  }
  scs_profile_destroy(p);
}

TEST(CApi_Profile, DestroyNull_IsNoOp) {
  scs_profile_destroy(nullptr);  // must not crash
}

TEST(CApi_Profile, Clone_SameDimsAndRankings) {
  double alts[] = {0.0, 1.0, 2.0, 1.0};
  double voters[] = {0.0, 0.0, 2.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Profile* orig =
      scs_profile_build_spatial(alts, 2, voters, 2, &dc, err, 256);
  ASSERT_NE(orig, nullptr) << err;

  SCS_Profile* copy = scs_profile_clone(orig, err, 256);
  ASSERT_NE(copy, nullptr) << err;

  int nv = 0, na = 0;
  ASSERT_EQ(scs_profile_dims(copy, &nv, &na, err, 256), SCS_OK);
  EXPECT_EQ(nv, 2);
  EXPECT_EQ(na, 2);

  int r_orig[2] = {}, r_copy[2] = {};
  for (int v = 0; v < 2; ++v) {
    ASSERT_EQ(scs_profile_get_ranking(orig, v, r_orig, 2, err, 256), SCS_OK);
    ASSERT_EQ(scs_profile_get_ranking(copy, v, r_copy, 2, err, 256), SCS_OK);
    EXPECT_EQ(r_orig[0], r_copy[0]);
    EXPECT_EQ(r_orig[1], r_copy[1]);
  }

  scs_profile_destroy(orig);
  scs_profile_destroy(copy);
}

// ===========================================================================
// Phase C6 — Voting rules
//
// Test fixture profile: 3 voters, 3 alternatives (A=0, B=1, C=2).
//   V0 ranking: [A, B, C]   (prefers A)
//   V1 ranking: [B, A, C]   (prefers B)
//   V2 ranking: [A, B, C]   (prefers A)
//
// Derived facts:
//   Plurality scores:     A=2, B=1, C=0   → winner A
//   Borda scores:         A=5, B=4, C=0   → winner A
//   Antiplurality scores: A=0, B=0, C=3   → C placed last 3×;
//                         both A and B are tied winners
//   Borda ranking: [A, B, C]   (all ties broken by kSmallestIndex below)
//   Scoring rule [2,1,0] == Borda (double output)
//   Top-2 approval:       A=3, B=3, C=0   → tie between A and B
// ===========================================================================

namespace {

// Build the shared 3-voter / 3-alt profile used by C6 tests.
// Caller must destroy the returned handle.
SCS_Profile* make_three_voter_profile(char* err, int err_len) {
  // Utility matrix (row-major, 3 voters × 3 alts):
  //   V0: [3, 2, 1]   V1: [2, 3, 1]   V2: [3, 2, 1]
  double u[] = {3, 2, 1,   // V0
                2, 3, 1,   // V1
                3, 2, 1};  // V2
  return scs_profile_from_utility_matrix(u, 3, 3, err, err_len);
}

}  // namespace

// ---------------------------------------------------------------------------
// C6.1 — Plurality
// ---------------------------------------------------------------------------

TEST(CApi_Plurality, Scores_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int scores[3] = {};
  ASSERT_EQ(scs_plurality_scores(p, scores, 3, err, 256), SCS_OK) << err;
  EXPECT_EQ(scores[0], 2);  // A
  EXPECT_EQ(scores[1], 1);  // B
  EXPECT_EQ(scores[2], 0);  // C

  scs_profile_destroy(p);
}

TEST(CApi_Plurality, AllWinners_SizeQuery) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n = 0;
  ASSERT_EQ(scs_plurality_all_winners(p, nullptr, 0, &n, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(n, 1);

  scs_profile_destroy(p);
}

TEST(CApi_Plurality, AllWinners_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winners[3] = {};
  int n = 0;
  ASSERT_EQ(scs_plurality_all_winners(p, winners, 3, &n, err, 256), SCS_OK)
      << err;
  ASSERT_EQ(n, 1);
  EXPECT_EQ(winners[0], 0);  // A

  scs_profile_destroy(p);
}

TEST(CApi_Plurality, OneWinner_SmallestIndex) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winner = -1;
  ASSERT_EQ(scs_plurality_one_winner(p, SCS_TIEBREAK_SMALLEST_INDEX, nullptr,
                                     nullptr, &winner, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(winner, 0);  // A

  scs_profile_destroy(p);
}

TEST(CApi_Plurality, NullProfile_ReturnsError) {
  char err[256] = {};
  int scores[3] = {};
  EXPECT_NE(scs_plurality_scores(nullptr, scores, 3, err, 256), SCS_OK);
}

TEST(CApi_Plurality, RandomTieBreak_NullMgr_ReturnsError) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winner = -1;
  EXPECT_NE(scs_plurality_one_winner(p, SCS_TIEBREAK_RANDOM, nullptr, nullptr,
                                     &winner, err, 256),
            SCS_OK);
  scs_profile_destroy(p);
}

// ---------------------------------------------------------------------------
// C6.2 — Borda Count
// ---------------------------------------------------------------------------

TEST(CApi_Borda, Scores_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int scores[3] = {};
  ASSERT_EQ(scs_borda_scores(p, scores, 3, err, 256), SCS_OK) << err;
  EXPECT_EQ(scores[0], 5);  // A
  EXPECT_EQ(scores[1], 4);  // B
  EXPECT_EQ(scores[2], 0);  // C

  scs_profile_destroy(p);
}

TEST(CApi_Borda, AllWinners_SizeQuery) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n = 0;
  ASSERT_EQ(scs_borda_all_winners(p, nullptr, 0, &n, err, 256), SCS_OK) << err;
  EXPECT_EQ(n, 1);

  scs_profile_destroy(p);
}

TEST(CApi_Borda, OneWinner_SmallestIndex) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winner = -1;
  ASSERT_EQ(scs_borda_one_winner(p, SCS_TIEBREAK_SMALLEST_INDEX, nullptr,
                                 nullptr, &winner, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(winner, 0);  // A

  scs_profile_destroy(p);
}

TEST(CApi_Borda, Ranking_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int ranking[3] = {};
  ASSERT_EQ(scs_borda_ranking(p, SCS_TIEBREAK_SMALLEST_INDEX, nullptr, nullptr,
                              ranking, 3, err, 256),
            SCS_OK)
      << err;
  // Borda: A(5) > B(4) > C(0)
  EXPECT_EQ(ranking[0], 0);  // A is best
  EXPECT_EQ(ranking[1], 1);  // B is second
  EXPECT_EQ(ranking[2], 2);  // C is worst

  scs_profile_destroy(p);
}

TEST(CApi_Borda, NullProfile_ReturnsError) {
  char err[256] = {};
  int scores[3] = {};
  EXPECT_NE(scs_borda_scores(nullptr, scores, 3, err, 256), SCS_OK);
}

// ---------------------------------------------------------------------------
// C6.3 — Anti-plurality
// ---------------------------------------------------------------------------

TEST(CApi_Antiplurality, Scores_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  // Antiplurality score = number of voters who do NOT rank the alternative
  // last (higher is better). C is ranked last by all 3 voters so gets 0;
  // A and B are never ranked last, so both get 3.
  int scores[3] = {};
  ASSERT_EQ(scs_antiplurality_scores(p, scores, 3, err, 256), SCS_OK) << err;
  EXPECT_EQ(scores[0], 3);  // A: not last for any voter
  EXPECT_EQ(scores[1], 3);  // B: not last for any voter
  EXPECT_EQ(scores[2], 0);  // C: last for all 3 voters

  scs_profile_destroy(p);
}

TEST(CApi_Antiplurality, AllWinners_TiedAAndB) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n = 0;
  ASSERT_EQ(scs_antiplurality_all_winners(p, nullptr, 0, &n, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(n, 2);  // A and B are tied (both have 0 last-place votes)

  int winners[3] = {};
  ASSERT_EQ(scs_antiplurality_all_winners(p, winners, 3, &n, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(winners[0], 0);  // A
  EXPECT_EQ(winners[1], 1);  // B

  scs_profile_destroy(p);
}

TEST(CApi_Antiplurality, OneWinner_SmallestIndex) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winner = -1;
  ASSERT_EQ(scs_antiplurality_one_winner(p, SCS_TIEBREAK_SMALLEST_INDEX,
                                         nullptr, nullptr, &winner, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(winner, 0);  // A has lowest index among tied winners

  scs_profile_destroy(p);
}

TEST(CApi_Antiplurality, NullProfile_ReturnsError) {
  char err[256] = {};
  int scores[3] = {};
  EXPECT_NE(scs_antiplurality_scores(nullptr, scores, 3, err, 256), SCS_OK);
}

// ---------------------------------------------------------------------------
// C6.4 — Generic positional scoring rule
// ---------------------------------------------------------------------------

TEST(CApi_ScoringRule, Scores_BordaEquivalent) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  // Weights [2, 1, 0] reproduce Borda for 3 alternatives.
  double weights[] = {2.0, 1.0, 0.0};
  double scores[3] = {};
  ASSERT_EQ(scs_scoring_rule_scores(p, weights, 3, scores, 3, err, 256), SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(scores[0], 5.0);  // A
  EXPECT_DOUBLE_EQ(scores[1], 4.0);  // B
  EXPECT_DOUBLE_EQ(scores[2], 0.0);  // C

  scs_profile_destroy(p);
}

TEST(CApi_ScoringRule, AllWinners_SizeQuery) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  double weights[] = {2.0, 1.0, 0.0};
  int n = 0;
  ASSERT_EQ(
      scs_scoring_rule_all_winners(p, weights, 3, nullptr, 0, &n, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(n, 1);  // only A

  scs_profile_destroy(p);
}

TEST(CApi_ScoringRule, OneWinner_SmallestIndex) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  double weights[] = {2.0, 1.0, 0.0};
  int winner = -1;
  ASSERT_EQ(
      scs_scoring_rule_one_winner(p, weights, 3, SCS_TIEBREAK_SMALLEST_INDEX,
                                  nullptr, nullptr, &winner, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(winner, 0);  // A

  scs_profile_destroy(p);
}

TEST(CApi_ScoringRule, NonIncreasingWeights_ReturnsError) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  double bad_weights[] = {1.0, 2.0, 0.0};  // not non-increasing
  double scores[3] = {};
  EXPECT_NE(scs_scoring_rule_scores(p, bad_weights, 3, scores, 3, err, 256),
            SCS_OK);
  scs_profile_destroy(p);
}

TEST(CApi_ScoringRule, NullWeights_ReturnsError) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;
  double scores[3] = {};
  EXPECT_NE(scs_scoring_rule_scores(p, nullptr, 3, scores, 3, err, 256),
            SCS_OK);
  scs_profile_destroy(p);
}

// ---------------------------------------------------------------------------
// C6.5 — Approval voting
// ---------------------------------------------------------------------------

TEST(CApi_ApprovalSpatial, Scores_Correct) {
  // Two alternatives: A=(0,0), B=(10,0).
  // Three voters with ideals at: (0,0), (0.5,0), (5,0).
  // Threshold = 1.0 (Euclidean).
  // V0 approves A (dist=0), not B (dist=10).
  // V1 approves A (dist=0.5), not B (dist=9.5).
  // V2 approves neither (dist(A)=5 > 1, dist(B)=5 > 1).
  // Expected scores: A=2, B=0.
  char err[256] = {};
  double alts[] = {0.0, 0.0, 10.0, 0.0};
  double voters[] = {0.0, 0.0, 0.5, 0.0, 5.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);

  int scores[2] = {};
  ASSERT_EQ(scs_approval_scores_spatial(alts, 2, voters, 3, 1.0, &dc, scores, 2,
                                        err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(scores[0], 2);  // A
  EXPECT_EQ(scores[1], 0);  // B
}

TEST(CApi_ApprovalSpatial, AllWinners_SizeQuery) {
  char err[256] = {};
  double alts[] = {0.0, 0.0, 10.0, 0.0};
  double voters[] = {0.0, 0.0, 0.5, 0.0, 5.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);

  int n = 0;
  ASSERT_EQ(scs_approval_all_winners_spatial(alts, 2, voters, 3, 1.0, &dc,
                                             nullptr, 0, &n, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(n, 1);  // only A
}

TEST(CApi_ApprovalSpatial, NegativeThreshold_ReturnsError) {
  char err[256] = {};
  double alts[] = {0.0, 0.0, 1.0, 0.0};
  double voters[] = {0.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int scores[2] = {};
  EXPECT_NE(scs_approval_scores_spatial(alts, 2, voters, 1, -1.0, &dc, scores,
                                        2, err, 256),
            SCS_OK);
}

TEST(CApi_ApprovalTopK, Scores_Top1_EqualToPlurality) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  // Top-1 approval == plurality: each voter approves only their first choice.
  int ap_scores[3] = {};
  ASSERT_EQ(scs_approval_scores_topk(p, 1, ap_scores, 3, err, 256), SCS_OK)
      << err;

  int pl_scores[3] = {};
  ASSERT_EQ(scs_plurality_scores(p, pl_scores, 3, err, 256), SCS_OK) << err;

  EXPECT_EQ(ap_scores[0], pl_scores[0]);
  EXPECT_EQ(ap_scores[1], pl_scores[1]);
  EXPECT_EQ(ap_scores[2], pl_scores[2]);

  scs_profile_destroy(p);
}

TEST(CApi_ApprovalTopK, Scores_Top2_TieAB) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  // Top-2: every voter approves their top 2 alternatives.
  // A is in top-2 for all 3 voters → score=3.
  // B is in top-2 for all 3 voters → score=3.
  // C is never in top-2 → score=0.
  int scores[3] = {};
  ASSERT_EQ(scs_approval_scores_topk(p, 2, scores, 3, err, 256), SCS_OK) << err;
  EXPECT_EQ(scores[0], 3);  // A
  EXPECT_EQ(scores[1], 3);  // B
  EXPECT_EQ(scores[2], 0);  // C

  scs_profile_destroy(p);
}

TEST(CApi_ApprovalTopK, AllWinners_Top2_SizeQuery) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n = 0;
  ASSERT_EQ(scs_approval_all_winners_topk(p, 2, nullptr, 0, &n, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(n, 2);  // A and B tied

  scs_profile_destroy(p);
}

TEST(CApi_ApprovalTopK, InvalidK_ReturnsError) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int scores[3] = {};
  EXPECT_NE(scs_approval_scores_topk(p, 0, scores, 3, err, 256), SCS_OK);
  EXPECT_NE(scs_approval_scores_topk(p, 4, scores, 3, err, 256), SCS_OK);

  scs_profile_destroy(p);
}

// ===========================================================================
// Phase C7 — Social rankings and properties
//
// All tests reuse the 3-voter / 3-alt profile from C6:
//   V0: [A, B, C]    V1: [B, A, C]    V2: [A, B, C]
//
// Derived facts:
//   Pairwise majorities: A>B (2-1), A>C (3-0), B>C (3-0)
//   Condorcet winner:    A (index 0)
//   Pareto set:          {A, B}  (C is dominated by both A and B)
//   Pareto-efficient:    A=yes, B=yes, C=no
//   Condorcet-consistent: A=yes, B=no (CW exists and B≠CW), C=no
//   Majority-consistent:  A=yes only (A is first for 2 of the 3 voters)
//   Borda scores [5,4,0] ranked → [A, B, C] = [0, 1, 2]
// ===========================================================================

// ---------------------------------------------------------------------------
// C7.1 — Rank by scores
// ---------------------------------------------------------------------------

TEST(CApi_RankByScores, CorrectOrder) {
  char err[256] = {};
  double scores[] = {5.0, 4.0, 0.0};  // Borda scores: A=5, B=4, C=0
  int ranking[3] = {};
  ASSERT_EQ(scs_rank_by_scores(scores, 3, SCS_TIEBREAK_SMALLEST_INDEX, nullptr,
                               nullptr, ranking, 3, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(ranking[0], 0);  // A is best
  EXPECT_EQ(ranking[1], 1);  // B is second
  EXPECT_EQ(ranking[2], 2);  // C is worst
}

TEST(CApi_RankByScores, TiedScoresSmallestIndex) {
  char err[256] = {};
  double scores[] = {3.0, 3.0, 1.0};  // A and B tied
  int ranking[3] = {};
  ASSERT_EQ(scs_rank_by_scores(scores, 3, SCS_TIEBREAK_SMALLEST_INDEX, nullptr,
                               nullptr, ranking, 3, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(ranking[0], 0);  // A before B (smaller index)
  EXPECT_EQ(ranking[1], 1);
  EXPECT_EQ(ranking[2], 2);
}

TEST(CApi_RankByScores, NullScores_ReturnsError) {
  char err[256] = {};
  int ranking[3] = {};
  EXPECT_NE(scs_rank_by_scores(nullptr, 3, SCS_TIEBREAK_SMALLEST_INDEX, nullptr,
                               nullptr, ranking, 3, err, 256),
            SCS_OK);
}

TEST(CApi_RankByScores, RandomTieBreak_NullMgr_ReturnsError) {
  char err[256] = {};
  double scores[] = {1.0, 1.0, 0.0};
  int ranking[3] = {};
  EXPECT_NE(scs_rank_by_scores(scores, 3, SCS_TIEBREAK_RANDOM, nullptr, nullptr,
                               ranking, 3, err, 256),
            SCS_OK);
}

// ---------------------------------------------------------------------------
// C7.2 — Pairwise ranking from matrix
// ---------------------------------------------------------------------------

TEST(CApi_PairwiseRanking, CorrectOrder) {
  // Pairwise matrix for our 3-alt example:
  //       A    B    C
  //  A  [ 0,  +1,  +1 ]   (A beats B and C)
  //  B  [-1,   0,  +1 ]   (B loses to A, beats C)
  //  C  [-1,  -1,   0 ]   (C loses to everyone)
  char err[256] = {};
  SCS_PairwiseResult mat[9] = {
    SCS_PAIRWISE_TIE,  SCS_PAIRWISE_WIN,  SCS_PAIRWISE_WIN,  // A
    SCS_PAIRWISE_LOSS, SCS_PAIRWISE_TIE,  SCS_PAIRWISE_WIN,  // B
    SCS_PAIRWISE_LOSS, SCS_PAIRWISE_LOSS, SCS_PAIRWISE_TIE   // C
  };
  int ranking[3] = {};
  ASSERT_EQ(
      scs_pairwise_ranking_from_matrix(mat, 3, SCS_TIEBREAK_SMALLEST_INDEX,
                                       nullptr, nullptr, ranking, 3, err, 256),
      SCS_OK)
      << err;
  // Copeland scores (wins minus losses): A=2, B=0, C=-2
  EXPECT_EQ(ranking[0], 0);  // A first
  EXPECT_EQ(ranking[1], 1);  // B second
  EXPECT_EQ(ranking[2], 2);  // C last
}

// Review finding S02c-002: the score is wins minus losses. b (index 0) beats
// c; a (index 1) beats b; a and c tie. Scores b = 0, a = 1, c = -1, so the
// order is a, b, c. Counting wins only put b first.
TEST(CApi_PairwiseRanking, WinsMinusLosses_WhenAPairTies) {
  char err[256] = {};
  SCS_PairwiseResult mat[9] = {
    SCS_PAIRWISE_TIE,  SCS_PAIRWISE_LOSS, SCS_PAIRWISE_WIN,  // b
    SCS_PAIRWISE_WIN,  SCS_PAIRWISE_TIE,  SCS_PAIRWISE_TIE,  // a
    SCS_PAIRWISE_LOSS, SCS_PAIRWISE_TIE,  SCS_PAIRWISE_TIE   // c
  };
  int ranking[3] = {};
  ASSERT_EQ(
      scs_pairwise_ranking_from_matrix(mat, 3, SCS_TIEBREAK_SMALLEST_INDEX,
                                       nullptr, nullptr, ranking, 3, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(ranking[0], 1);
  EXPECT_EQ(ranking[1], 0);
  EXPECT_EQ(ranking[2], 2);
}

TEST(CApi_PairwiseRanking, NullMatrix_ReturnsError) {
  char err[256] = {};
  int ranking[3] = {};
  EXPECT_NE(
      scs_pairwise_ranking_from_matrix(nullptr, 3, SCS_TIEBREAK_SMALLEST_INDEX,
                                       nullptr, nullptr, ranking, 3, err, 256),
      SCS_OK);
}

// ---------------------------------------------------------------------------
// C7.3 — Pareto efficiency
// ---------------------------------------------------------------------------

TEST(CApi_Pareto, ParetoSet_SizeQuery) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int n = 0;
  ASSERT_EQ(scs_pareto_set(p, nullptr, 0, &n, err, 256), SCS_OK) << err;
  EXPECT_EQ(n, 2);  // A and B (C is dominated)

  scs_profile_destroy(p);
}

TEST(CApi_Pareto, ParetoSet_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int indices[3] = {};
  int n = 0;
  ASSERT_EQ(scs_pareto_set(p, indices, 3, &n, err, 256), SCS_OK) << err;
  ASSERT_EQ(n, 2);
  EXPECT_EQ(indices[0], 0);  // A
  EXPECT_EQ(indices[1], 1);  // B

  scs_profile_destroy(p);
}

TEST(CApi_Pareto, IsParetoEfficient_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int out = -1;
  ASSERT_EQ(scs_is_pareto_efficient(p, 0, &out, err, 256), SCS_OK) << err;
  EXPECT_EQ(out, 1);  // A is efficient

  ASSERT_EQ(scs_is_pareto_efficient(p, 1, &out, err, 256), SCS_OK) << err;
  EXPECT_EQ(out, 1);  // B is efficient

  ASSERT_EQ(scs_is_pareto_efficient(p, 2, &out, err, 256), SCS_OK) << err;
  EXPECT_EQ(out, 0);  // C is dominated

  scs_profile_destroy(p);
}

TEST(CApi_Pareto, OutOfRange_ReturnsError) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;
  int out = -1;
  EXPECT_NE(scs_is_pareto_efficient(p, 3, &out, err, 256), SCS_OK);
  scs_profile_destroy(p);
}

// ---------------------------------------------------------------------------
// C7.4 — Condorcet and majority-selection predicates
// ---------------------------------------------------------------------------

TEST(CApi_CondorcetProfile, HasWinner_True) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int found = 0;
  ASSERT_EQ(scs_has_condorcet_winner_profile(p, &found, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(found, 1);  // A beats B (2-1) and C (3-0)

  scs_profile_destroy(p);
}

TEST(CApi_CondorcetProfile, Winner_Correct) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int found = 0, winner = -1;
  ASSERT_EQ(scs_condorcet_winner_profile(p, &found, &winner, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(found, 1);
  EXPECT_EQ(winner, 0);  // A

  scs_profile_destroy(p);
}

TEST(CApi_CondorcetProfile, NoWinner_OutWinnerUntouched) {
  // Build a Condorcet cycle: V0:A>B>C, V1:B>C>A, V2:C>A>B → no CW.
  // A>B (V0,V2), B>C (V0,V1), C>A (V1,V2) — each 2-1, no Condorcet winner.
  char err[256] = {};
  double u_cycle[] = {3, 2, 1,   // V0: A>B>C  (utils 3,2,1)
                      1, 3, 2,   // V1: B>C>A  (utils 1,3,2)
                      2, 1, 3};  // V2: C>A>B  (utils 2,1,3)
  SCS_Profile* p = scs_profile_from_utility_matrix(u_cycle, 3, 3, err, 256);
  ASSERT_NE(p, nullptr) << err;

  int found = 1;  // set to 1 to ensure it is overwritten
  int winner = 99;
  ASSERT_EQ(scs_condorcet_winner_profile(p, &found, &winner, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(found, 0);
  EXPECT_EQ(winner, 99);  // untouched when no winner found

  scs_profile_destroy(p);
}

TEST(CApi_CondorcetProfile, CondorcetConsistent_OnlyWinnerPasses) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int out = -1;
  ASSERT_EQ(scs_is_selected_by_condorcet_consistent_rules(p, 0, &out, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out, 1);  // A is the CW → consistent

  ASSERT_EQ(scs_is_selected_by_condorcet_consistent_rules(p, 1, &out, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out, 0);  // B is not the CW → inconsistent

  scs_profile_destroy(p);
}

TEST(CApi_CondorcetProfile, MajorityConsistent_OnlyFirstPlaceMajorityPasses) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int out = -1;
  ASSERT_EQ(scs_is_selected_by_majority_consistent_rules(p, 0, &out, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out, 1);  // A is first for 2 of the 3 voters

  ASSERT_EQ(scs_is_selected_by_majority_consistent_rules(p, 1, &out, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out, 0);  // A has a first-place majority and B is not A

  scs_profile_destroy(p);
}

// An index that names no alternative is an error for both predicates (review
// findings S03b-006, S04f-004).
TEST(CApi_CondorcetProfile, Predicates_OutOfRangeIndex_ReturnsError) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  for (int bad : {-1, 3, 999}) {
    int out = -7;
    err[0] = '\0';
    EXPECT_EQ(
        scs_is_selected_by_condorcet_consistent_rules(p, bad, &out, err, 256),
        SCS_ERROR_INVALID_ARGUMENT)
        << "alt_idx = " << bad;
    EXPECT_EQ(out, -7) << "out must be untouched on error";
    EXPECT_NE(std::string(err).find("out of range [0, 3)"), std::string::npos)
        << err;

    out = -7;
    err[0] = '\0';
    EXPECT_EQ(
        scs_is_selected_by_majority_consistent_rules(p, bad, &out, err, 256),
        SCS_ERROR_INVALID_ARGUMENT)
        << "alt_idx = " << bad;
    EXPECT_EQ(out, -7) << "out must be untouched on error";
    EXPECT_NE(std::string(err).find("out of range [0, 3)"), std::string::npos)
        << err;
  }
  // The last valid index is accepted.
  int out = -7;
  EXPECT_EQ(scs_is_selected_by_condorcet_consistent_rules(p, 2, &out, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(out, 0);

  scs_profile_destroy(p);
}

// With no Condorcet winner and no first-place majority, both predicates pass
// every alternative.
TEST(CApi_CondorcetProfile, Predicates_BothPassEveryAlternativeOnACycle) {
  char err[256] = {};
  // V0: A>B>C, V1: B>C>A, V2: C>A>B.
  double u_cycle[] = {3, 2, 1, 1, 3, 2, 2, 1, 3};
  SCS_Profile* p = scs_profile_from_utility_matrix(u_cycle, 3, 3, err, 256);
  ASSERT_NE(p, nullptr) << err;

  for (int alt = 0; alt < 3; ++alt) {
    int out = -1;
    ASSERT_EQ(
        scs_is_selected_by_condorcet_consistent_rules(p, alt, &out, err, 256),
        SCS_OK)
        << err;
    EXPECT_EQ(out, 1) << "no Condorcet winner: every alternative passes";

    out = -1;
    ASSERT_EQ(
        scs_is_selected_by_majority_consistent_rules(p, alt, &out, err, 256),
        SCS_OK)
        << err;
    EXPECT_EQ(out, 1) << "no first-place majority: every alternative passes";
  }

  scs_profile_destroy(p);
}

// The profile that tells the two predicates apart (review finding S02c-003,
// owner decision Q28): A is the Condorcet winner, and no alternative is first
// for more than half of the voters.
TEST(CApi_CondorcetProfile, Predicates_DifferWithoutAFirstPlaceMajority) {
  char err[256] = {};
  // 2 voters: B>A>C, 2 voters: C>A>B, 1 voter: A>B>C (5 voters, 3 alts).
  double u[] = {2, 3, 1, 2, 3, 1, 2, 1, 3, 2, 1, 3, 3, 2, 1};
  SCS_Profile* p = scs_profile_from_utility_matrix(u, 5, 3, err, 256);
  ASSERT_NE(p, nullptr) << err;

  const int expected_condorcet[] = {1, 0, 0};
  for (int alt = 0; alt < 3; ++alt) {
    int out = -1;
    ASSERT_EQ(
        scs_is_selected_by_condorcet_consistent_rules(p, alt, &out, err, 256),
        SCS_OK)
        << err;
    EXPECT_EQ(out, expected_condorcet[alt]) << "alt = " << alt;

    out = -1;
    ASSERT_EQ(
        scs_is_selected_by_majority_consistent_rules(p, alt, &out, err, 256),
        SCS_OK)
        << err;
    EXPECT_EQ(out, 1) << "no first-place majority: every alternative passes";
  }

  scs_profile_destroy(p);
}

TEST(CApi_CondorcetProfile, NullProfile_ReturnsError) {
  char err[256] = {};
  int found = 0;
  EXPECT_NE(scs_has_condorcet_winner_profile(nullptr, &found, err, 256),
            SCS_OK);
}

// ===========================================================================
// Phase C8 — Additional coverage sweep
// ===========================================================================

// ---------------------------------------------------------------------------
// C0 scalar domain sentinel values (SCS_TieBreak + SCS_MAJORITY_SIMPLE)
// ---------------------------------------------------------------------------

TEST(CApi_ScalarDomains, TieBreak_SentinelValues) {
  // These are ABI-stable constants; a binding layer may hard-code them.
  EXPECT_EQ(SCS_TIEBREAK_RANDOM, static_cast<SCS_TieBreak>(0));
  EXPECT_EQ(SCS_TIEBREAK_SMALLEST_INDEX, static_cast<SCS_TieBreak>(1));
  EXPECT_NE(SCS_TIEBREAK_RANDOM, SCS_TIEBREAK_SMALLEST_INDEX);
}

TEST(CApi_ScalarDomains, MajoritySimple_SentinelValue) {
  // SCS_MAJORITY_SIMPLE = -1 by convention; binding layers must not treat it
  // as a valid voter count.
  EXPECT_EQ(SCS_MAJORITY_SIMPLE, -1);
}

// ---------------------------------------------------------------------------
// Error path: null / short err_buf does not crash and preserves error code
// ---------------------------------------------------------------------------

TEST(CApi_ErrorPaths, NullErrBuf_StillReturnsCode) {
  // Pass null err_buf + 0 length.  The function must still return the correct
  // error code; it must not crash trying to write the message.
  int major = -1;
  int rc = scs_api_version(nullptr, nullptr, nullptr, nullptr, 0);
  (void)major;
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
}

TEST(CApi_ErrorPaths, ErrBufLen0_StillReturnsCode) {
  char dummy[4] = {'X', 'X', 'X', '\0'};
  int rc = scs_api_version(nullptr, nullptr, nullptr, dummy, 0);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  // With len=0, set_error skips writing entirely; dummy should be unchanged.
  EXPECT_EQ(dummy[0], 'X');
}

TEST(CApi_ErrorPaths, ErrBufLen1_WritesEmptyString) {
  char tiny[1] = {'X'};
  int rc = scs_api_version(nullptr, nullptr, nullptr, tiny, 1);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  // set_error writes '\0' at tiny[0] (copies 0 chars, then null-terminates).
  EXPECT_EQ(tiny[0], '\0');
}

// ---------------------------------------------------------------------------
// C2 — Winset: X ∪ X = X (self-union is non-empty and same as original)
// ---------------------------------------------------------------------------

TEST(CApi_Winset, UnionSelf_NonEmpty) {
  char err[256] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 256);
  ASSERT_NE(ws, nullptr) << err;

  // Union ws with a clone so the two pointer-level inputs are distinct.
  SCS_Winset* ws2 = scs_winset_clone(ws, err, 256);
  ASSERT_NE(ws2, nullptr) << err;

  SCS_Winset* u = scs_winset_union(ws, ws2, err, 256);
  ASSERT_NE(u, nullptr) << err;

  int is_empty = -1;
  EXPECT_EQ(scs_winset_is_empty(u, &is_empty, err, 256), SCS_OK);
  EXPECT_EQ(is_empty, 0);  // X ∪ X cannot be empty if X is non-empty

  scs_winset_destroy(ws);
  scs_winset_destroy(ws2);
  scs_winset_destroy(u);
}

// ---------------------------------------------------------------------------
// C6 — all_winners respects out_capacity → SCS_ERROR_BUFFER_TOO_SMALL
// ---------------------------------------------------------------------------

TEST(CApi_Antiplurality, AllWinners_BufferTooSmall_ReturnsError) {
  // Antiplurality has 2 tied winners (A and B) in the 3-voter profile.
  // Passing capacity=1 when 2 winners exist must return BUFFER_TOO_SMALL.
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winners[1] = {};
  int n = 0;
  int rc = scs_antiplurality_all_winners(p, winners, 1, &n, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_BUFFER_TOO_SMALL);
  EXPECT_EQ(n, 2);  // out_n still reports the required count

  scs_profile_destroy(p);
}

TEST(CApi_Plurality, AllWinners_ExactCapacity_Succeeds) {
  // Providing capacity == n_winners (= 1) must succeed, not error.
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  int winners[1] = {};
  int n = 0;
  EXPECT_EQ(scs_plurality_all_winners(p, winners, 1, &n, err, 256), SCS_OK)
      << err;
  EXPECT_EQ(n, 1);
  EXPECT_EQ(winners[0], 0);

  scs_profile_destroy(p);
}

// ---------------------------------------------------------------------------
// C6 — scoring rule with fractional weights
// ---------------------------------------------------------------------------

TEST(CApi_ScoringRule, FractionalWeights_Correct) {
  // Weights [1.5, 0.5, 0.0] for 3-voter profile:
  //   A: V0 gives 1.5, V1 gives 0.5, V2 gives 1.5  →  total 3.5
  //   B: V0 gives 0.5, V1 gives 1.5, V2 gives 0.5  →  total 2.5
  //   C: all get 0.0                                →  total 0.0
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;

  double weights[] = {1.5, 0.5, 0.0};
  double scores[3] = {};
  ASSERT_EQ(scs_scoring_rule_scores(p, weights, 3, scores, 3, err, 256), SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(scores[0], 3.5);  // A
  EXPECT_DOUBLE_EQ(scores[1], 2.5);  // B
  EXPECT_DOUBLE_EQ(scores[2], 0.0);  // C

  // Winner must still be A.
  int winner = -1;
  ASSERT_EQ(
      scs_scoring_rule_one_winner(p, weights, 3, SCS_TIEBREAK_SMALLEST_INDEX,
                                  nullptr, nullptr, &winner, err, 256),
      SCS_OK)
      << err;
  EXPECT_EQ(winner, 0);

  scs_profile_destroy(p);
}

// ---------------------------------------------------------------------------
// C8 — Non-finite input rejection (NaN/Inf)
// ---------------------------------------------------------------------------

TEST(CApi_NonFinite, Distance_NaNInIdeal_ReturnsInvalidArgument) {
  double ideal[2] = {std::nan(""), 0.0};
  double alt[2] = {1.0, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  double d = 0.0;
  char err[256] = {};
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_NonFinite, Distance_InfInAlt_ReturnsInvalidArgument) {
  double ideal[2] = {0.0, 0.0};
  double alt[2] = {1.0, std::numeric_limits<double>::infinity()};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  double d = 0.0;
  char err[256] = {};
  int rc = scs_calculate_distance(ideal, alt, 2, &dc, &d, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_NonFinite, Winset2d_NaNInVoterIdeals_ReturnsNull) {
  double voters[] = {0.0, 0.0, std::nan(""), 0.0, 1.0, 2.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  char err[256] = {};
  SCS_Winset* ws =
      scs_winset_2d(1.0, 0.667, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                    SCS_DEFAULT_WINSET_SAMPLES, err, 256);
  EXPECT_EQ(ws, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_NonFinite, ProfileFromUtilityMatrix_NaN_ReturnsNull) {
  double utilities[] = {1.0, 0.0, std::nan(""), 0.5, 1.0, 0.0};
  char err[256] = {};
  SCS_Profile* p = scs_profile_from_utility_matrix(utilities, 2, 3, err, 256);
  EXPECT_EQ(p, nullptr);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_NonFinite, ApprovalSpatial_InfThreshold_ReturnsInvalidArgument) {
  double alts[] = {0.0, 0.0, 1.0, 0.0};
  double voters[] = {0.0, 0.0, 1.0, 0.0, 0.5, 0.0};
  double w[2] = {1.0, 1.0};
  SCS_DistanceConfig dc = make_euclidean_dist(w, 2);
  int scores[2] = {};
  char err[256] = {};
  int rc = scs_approval_scores_spatial(alts, 2, voters, 3,
                                       std::numeric_limits<double>::infinity(),
                                       &dc, scores, 2, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

TEST(CApi_NonFinite, ScoringRule_NaNWeights_ReturnsInvalidArgument) {
  char err[256] = {};
  SCS_Profile* p = make_three_voter_profile(err, 256);
  ASSERT_NE(p, nullptr) << err;
  double weights[] = {1.0, std::nan(""), 0.0};
  double scores[3] = {};
  int rc = scs_scoring_rule_scores(p, weights, 3, scores, 3, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
  scs_profile_destroy(p);
}

TEST(CApi_NonFinite, RankByScores_InfScores_ReturnsInvalidArgument) {
  double scores[] = {1.0, std::numeric_limits<double>::infinity(), 0.0};
  int ranking[3] = {};
  char err[256] = {};
  int rc = scs_rank_by_scores(scores, 3, SCS_TIEBREAK_SMALLEST_INDEX, nullptr,
                              nullptr, ranking, 3, err, 256);
  EXPECT_EQ(rc, SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_GT(std::strlen(err), 0u);
}

// ---------------------------------------------------------------------------
// Salience weights and non-finite input (review findings S02a-001, S02b-001,
// S02b-003): equal non-unit weights give the right size, and inputs that
// would reach CGAL EPEC as Inf/NaN are rejected with an error instead of
// aborting the process.
// ---------------------------------------------------------------------------

TEST(CApi_SalienceWeights, LevelSetEqualNonUnitWeightsRadiusIsROverW) {
  SCS_LossConfig lcfg = make_quadratic(1.0);
  for (double w : {2.0, 0.5}) {
    double weights[2] = {w, w};
    SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
    SCS_LevelSet2d out{};
    char err[512] = {};
    // u = -d^2 = -4 -> weighted distance 2 -> circle of radius 2 / w.
    ASSERT_EQ(scs_level_set_2d(0.0, 0.0, -4.0, &lcfg, &dc, &out, err, 512),
              SCS_OK)
        << err;
    EXPECT_EQ(out.type, SCS_LEVEL_SET_CIRCLE);
    EXPECT_NEAR(out.param0, 2.0 / w, 1e-12) << "w = " << w;
  }
}

TEST(CApi_SalienceWeights, IcPolygonEqualNonUnitWeightsPassesThroughSQ) {
  SCS_LossConfig lc = make_quadratic(1.0);
  for (double w : {2.0, 0.5}) {
    double weights[2] = {w, w};
    SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
    constexpr int N = 64;
    double xy[2 * N] = {};
    int out_n = 0;
    char err[512] = {};
    ASSERT_EQ(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &dc, N, xy, N, &out_n,
                                err, 512),
              SCS_OK)
        << err;
    ASSERT_EQ(out_n, N);
    EXPECT_NEAR(xy[0], 1.0, 1e-12) << "w = " << w;  // vertex 0 is sq
    EXPECT_NEAR(xy[1], 0.0, 1e-12) << "w = " << w;
    for (int i = 0; i < out_n; ++i) {
      EXPECT_NEAR(std::hypot(xy[2 * i], xy[2 * i + 1]), 1.0, 1e-9)
          << "w = " << w << ", vertex " << i;
    }
  }
}

TEST(CApi_SalienceWeights, WinsetEqualNonUnitWeightsOneVoter) {
  // S02b-001 reproduction: one voter at (0,0), sq (1,0), k = 1.
  double voters[] = {0.0, 0.0};
  for (double w : {2.0, 0.5}) {
    double weights[2] = {w, w};
    SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
    char err[512] = {};
    SCS_Winset* ws = scs_winset_2d(1.0, 0.0, voters, 1, &dc, 1,
                                   SCS_DEFAULT_WINSET_SAMPLES, err, 512);
    ASSERT_NE(ws, nullptr) << err;
    int in_far = -1, in_near = -1;
    ASSERT_EQ(scs_winset_contains_point_2d(ws, 1.5, 0.0, &in_far, err, 512),
              SCS_OK);
    ASSERT_EQ(scs_winset_contains_point_2d(ws, 0.9, 0.0, &in_near, err, 512),
              SCS_OK);
    EXPECT_EQ(in_far, 0) << "w = " << w;   // farther from the voter than sq
    EXPECT_EQ(in_near, 1) << "w = " << w;  // closer to the voter than sq
    scs_winset_destroy(ws);
  }
}

TEST(CApi_SalienceWeights, ShapeFunctionsRejectNonPositiveWeights) {
  double voters[] = {0.0, 0.0, 1.0, 0.0, 0.5, 1.0};
  double vote_w[] = {1.0, 1.0, 1.0};
  double veto[] = {0.5, 0.5};
  for (const auto& wv :
       {std::vector<double>{0.0, 1.0}, std::vector<double>{1.0, 0.0},
        std::vector<double>{-1.0, 1.0}}) {
    double weights[2] = {wv[0], wv[1]};
    for (SCS_DistanceType t : {SCS_DIST_EUCLIDEAN, SCS_DIST_MANHATTAN,
                               SCS_DIST_CHEBYSHEV, SCS_DIST_MINKOWSKI}) {
      SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
      dc.distance_type = t;
      dc.order_p = 3.0;
      char err[512] = {};
      EXPECT_EQ(scs_winset_2d(0.3, 0.5, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                              SCS_DEFAULT_WINSET_SAMPLES, err, 512),
                nullptr);
      EXPECT_NE(std::string(err).find("winset_2d: salience_weights["),
                std::string::npos)
          << err;
      EXPECT_NE(std::string(err).find("finite and > 0"), std::string::npos)
          << err;
    }
    SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
    char err[512] = {};
    EXPECT_EQ(scs_weighted_winset_2d(0.3, 0.5, voters, 3, vote_w, &dc, 0.5,
                                     SCS_DEFAULT_WINSET_SAMPLES, err, 512),
              nullptr);
    EXPECT_NE(std::string(err).find("weighted_winset_2d:"), std::string::npos)
        << err;
    EXPECT_EQ(scs_winset_with_veto_2d(0.3, 0.5, voters, 3, &dc, veto, 1,
                                      SCS_MAJORITY_SIMPLE,
                                      SCS_DEFAULT_WINSET_SAMPLES, err, 512),
              nullptr);
    EXPECT_NE(std::string(err).find("winset_with_veto_2d:"), std::string::npos)
        << err;
    int found = -1;
    double cx = 0.0, cy = 0.0;
    EXPECT_EQ(scs_core_2d(voters, 3, &dc, SCS_MAJORITY_SIMPLE, &found, &cx, &cy,
                          err, 512),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("core_2d:"), std::string::npos) << err;
    int n_out = 0;
    EXPECT_EQ(
        scs_uncovered_set_boundary_2d(voters, 3, &dc, 5, SCS_MAJORITY_SIMPLE,
                                      nullptr, 0, &n_out, err, 512),
        SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("uncovered_set_boundary_2d:"),
              std::string::npos)
        << err;
    EXPECT_EQ(scs_heart_boundary_2d(voters, 3, &dc, 5, SCS_MAJORITY_SIMPLE,
                                    nullptr, 0, &n_out, err, 512),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("heart_boundary_2d:"), std::string::npos)
        << err;
  }
}

TEST(CApi_SalienceWeights, WinsetRejectsNonFiniteWeights) {
  double voters[] = {0.0, 0.0, 1.0, 0.0, 0.5, 1.0};
  for (double bad : {std::numeric_limits<double>::quiet_NaN(),
                     std::numeric_limits<double>::infinity()}) {
    double weights[2] = {bad, 1.0};
    SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
    char err[512] = {};
    EXPECT_EQ(scs_winset_2d(0.3, 0.5, voters, 3, &dc, SCS_MAJORITY_SIMPLE,
                            SCS_DEFAULT_WINSET_SAMPLES, err, 512),
              nullptr);
    EXPECT_NE(std::string(err).find("salience_weights"), std::string::npos)
        << err;
  }
}

TEST(CApi_SalienceWeights, ZeroWeightStillAllowedForDistanceOnlyCalls) {
  // Convention B: weight 0 masks a dimension. Only x matters here.
  double voters[] = {0.0, 0.0, 0.0, 5.0, 1.0, -5.0};
  double weights[2] = {1.0, 0.0};
  SCS_DistanceConfig dc = make_euclidean_dist(weights, 2);
  int out = -1;
  char err[512] = {};
  ASSERT_EQ(scs_majority_prefers_2d(0.1, 100.0, 2.0, 0.0, voters, 3, &dc, 3,
                                    &out, err, 512),
            SCS_OK)
      << err;
  EXPECT_EQ(out, 1);
}

TEST(CApi_NonFiniteInput, WinsetContainsRejectsNaNPoint) {
  char err[512] = {};
  SCS_Winset* ws = nullptr;
  make_triangle_winset(&ws, err, 512);
  ASSERT_NE(ws, nullptr) << err;
  int contains = -1;
  EXPECT_EQ(
      scs_winset_contains_point_2d(ws, std::numeric_limits<double>::quiet_NaN(),
                                   0.0, &contains, err, 512),
      SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("winset_contains"), std::string::npos) << err;
  scs_winset_destroy(ws);
}

TEST(CApi_NonFiniteInput, VoronoiRejectsNaNSite) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  double sites[] = {0.0, 0.0, nan, 0.0};
  char err[512] = {};
  int total_pairs = -1, n_cells = -1;
  EXPECT_EQ(scs_voronoi_cells_2d_size(sites, 2, -1.0, -1.0, 3.0, 1.0,
                                      &total_pairs, &n_cells, err, 512),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("sites"), std::string::npos) << err;
  int out_xy_n = 0;
  EXPECT_EQ(scs_voronoi_cells_2d(sites, 2, -1.0, -1.0, 3.0, 1.0, nullptr, 0,
                                 &out_xy_n, nullptr, 0, err, 512),
            SCS_ERROR_INVALID_ARGUMENT);
  SCS_VoronoiCellsHeap heap{};
  EXPECT_EQ(scs_voronoi_cells_2d_heap(sites, 2, -1.0, -1.0, 3.0, 1.0, &heap,
                                      err, 512),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_EQ(heap.xy, nullptr);
}

TEST(CApi_NonFiniteInput, VoronoiRejectsNonFiniteBbox) {
  double sites[] = {0.0, 0.0, 2.0, 0.0};
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const double bboxes[][4] = {{nan, -1.0, 3.0, 1.0},
                              {-1.0, nan, 3.0, 1.0},
                              {-1.0, -1.0, inf, 1.0},
                              {-1.0, -1.0, 3.0, nan}};
  for (const auto& b : bboxes) {
    char err[512] = {};
    int total_pairs = -1, n_cells = -1;
    EXPECT_EQ(scs_voronoi_cells_2d_size(sites, 2, b[0], b[1], b[2], b[3],
                                        &total_pairs, &n_cells, err, 512),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("bounding box"), std::string::npos) << err;
    int out_xy_n = 0;
    EXPECT_EQ(scs_voronoi_cells_2d(sites, 2, b[0], b[1], b[2], b[3], nullptr, 0,
                                   &out_xy_n, nullptr, 0, err, 512),
              SCS_ERROR_INVALID_ARGUMENT);
    SCS_VoronoiCellsHeap heap{};
    EXPECT_EQ(scs_voronoi_cells_2d_heap(sites, 2, b[0], b[1], b[2], b[3], &heap,
                                        err, 512),
              SCS_ERROR_INVALID_ARGUMENT);
  }
}

// ---------------------------------------------------------------------------
// Random tie-break with a real StreamManager (S03b-001, S04f-002)
//
// Every entry point that takes SCS_TIEBREAK_RANDOM is run with a manager
// whose allowlist is {"registered"}. An unregistered name must return
// SCS_ERROR_INVALID_ARGUMENT with a message naming the stream (before the
// fix it aborted the process). A registered name must break a real tie,
// pick one of the tied alternatives, and repeat with the same seed.
// ---------------------------------------------------------------------------

namespace {

// Two voters: V0 ranks A>B>C, V1 ranks B>A>C. A and B tie under plurality,
// Borda, antiplurality and the scoring rule (2, 1, 0); C is last under all.
SCS_Profile* make_ab_tie_profile(char* err, int err_len) {
  double u[] = {3, 2, 1,   // V0
                2, 3, 1};  // V1
  return scs_profile_from_utility_matrix(u, 2, 3, err, err_len);
}

// One random tie-break entry point. `run` fills `out` with one winner, or
// with a full ranking of the three alternatives.
struct RandomTieBreakCase {
  const char* name;
  bool is_ranking;
  int (*run)(const SCS_Profile* p, SCS_StreamManager* mgr, const char* sn,
             std::vector<int>* out, char* err, int err_len);
};

int run_plurality(const SCS_Profile* p, SCS_StreamManager* mgr, const char* sn,
                  std::vector<int>* out, char* err, int err_len) {
  out->assign(1, -1);
  return scs_plurality_one_winner(p, SCS_TIEBREAK_RANDOM, mgr, sn, out->data(),
                                  err, err_len);
}

int run_borda(const SCS_Profile* p, SCS_StreamManager* mgr, const char* sn,
              std::vector<int>* out, char* err, int err_len) {
  out->assign(1, -1);
  return scs_borda_one_winner(p, SCS_TIEBREAK_RANDOM, mgr, sn, out->data(), err,
                              err_len);
}

int run_borda_ranking(const SCS_Profile* p, SCS_StreamManager* mgr,
                      const char* sn, std::vector<int>* out, char* err,
                      int err_len) {
  out->assign(3, -1);
  return scs_borda_ranking(p, SCS_TIEBREAK_RANDOM, mgr, sn, out->data(), 3, err,
                           err_len);
}

int run_antiplurality(const SCS_Profile* p, SCS_StreamManager* mgr,
                      const char* sn, std::vector<int>* out, char* err,
                      int err_len) {
  out->assign(1, -1);
  return scs_antiplurality_one_winner(p, SCS_TIEBREAK_RANDOM, mgr, sn,
                                      out->data(), err, err_len);
}

int run_scoring_rule(const SCS_Profile* p, SCS_StreamManager* mgr,
                     const char* sn, std::vector<int>* out, char* err,
                     int err_len) {
  const double weights[] = {2.0, 1.0, 0.0};
  out->assign(1, -1);
  return scs_scoring_rule_one_winner(p, weights, 3, SCS_TIEBREAK_RANDOM, mgr,
                                     sn, out->data(), err, err_len);
}

int run_rank_by_scores(const SCS_Profile*, SCS_StreamManager* mgr,
                       const char* sn, std::vector<int>* out, char* err,
                       int err_len) {
  const double scores[] = {3.0, 3.0, 0.0};
  out->assign(3, -1);
  return scs_rank_by_scores(scores, 3, SCS_TIEBREAK_RANDOM, mgr, sn,
                            out->data(), 3, err, err_len);
}

int run_pairwise_ranking(const SCS_Profile*, SCS_StreamManager* mgr,
                         const char* sn, std::vector<int>* out, char* err,
                         int err_len) {
  // A ties B; both beat C. Copeland scores: A = B > C.
  const SCS_PairwiseResult m[] = {
    SCS_PAIRWISE_TIE,  SCS_PAIRWISE_TIE,  SCS_PAIRWISE_WIN,
    SCS_PAIRWISE_TIE,  SCS_PAIRWISE_TIE,  SCS_PAIRWISE_WIN,
    SCS_PAIRWISE_LOSS, SCS_PAIRWISE_LOSS, SCS_PAIRWISE_TIE};
  out->assign(3, -1);
  return scs_pairwise_ranking_from_matrix(m, 3, SCS_TIEBREAK_RANDOM, mgr, sn,
                                          out->data(), 3, err, err_len);
}

const RandomTieBreakCase kRandomTieBreakCases[] = {
  {"scs_plurality_one_winner", false, run_plurality},
  {"scs_borda_one_winner", false, run_borda},
  {"scs_borda_ranking", true, run_borda_ranking},
  {"scs_antiplurality_one_winner", false, run_antiplurality},
  {"scs_scoring_rule_one_winner", false, run_scoring_rule},
  {"scs_rank_by_scores", true, run_rank_by_scores},
  {"scs_pairwise_ranking_from_matrix", true, run_pairwise_ranking},
};

SCS_StreamManager* make_manager_with_allowlist(uint64_t seed,
                                               const char* allowed) {
  char err[256] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(seed, err, 256);
  if (!mgr) return nullptr;
  const char* names[] = {allowed};
  if (scs_register_streams(mgr, names, 1, err, 256) != SCS_OK) {
    scs_stream_manager_destroy(mgr);
    return nullptr;
  }
  return mgr;
}

}  // namespace

TEST(CApi_RandomTieBreak, UnregisteredStream_ReturnsInvalidArgument) {
  char err[512] = {};
  SCS_Profile* p = make_ab_tie_profile(err, 512);
  ASSERT_NE(p, nullptr) << err;
  for (const auto& c : kRandomTieBreakCases) {
    SCOPED_TRACE(c.name);
    SCS_StreamManager* mgr = make_manager_with_allowlist(1, "registered");
    ASSERT_NE(mgr, nullptr);
    std::memset(err, 0, sizeof(err));
    std::vector<int> out;
    EXPECT_EQ(c.run(p, mgr, "typo", &out, err, 512),
              SCS_ERROR_INVALID_ARGUMENT);
    const std::string msg(err);
    EXPECT_NE(msg.find("\"typo\""), std::string::npos) << msg;
    EXPECT_NE(msg.find("not registered"), std::string::npos) << msg;
    scs_stream_manager_destroy(mgr);
  }
  scs_profile_destroy(p);
}

TEST(CApi_RandomTieBreak, RegisteredStream_PicksTiedAltAndRepeats) {
  char err[512] = {};
  SCS_Profile* p = make_ab_tie_profile(err, 512);
  ASSERT_NE(p, nullptr) << err;
  for (const auto& c : kRandomTieBreakCases) {
    SCOPED_TRACE(c.name);
    std::vector<int> first;
    std::vector<int> second;
    for (std::vector<int>* out : {&first, &second}) {
      SCS_StreamManager* mgr = make_manager_with_allowlist(42, "registered");
      ASSERT_NE(mgr, nullptr);
      ASSERT_EQ(c.run(p, mgr, "registered", out, err, 512), SCS_OK) << err;
      scs_stream_manager_destroy(mgr);
    }
    // First place is one of the tied alternatives A (0) or B (1).
    EXPECT_TRUE(first[0] == 0 || first[0] == 1) << first[0];
    if (c.is_ranking) {
      // The other tied alternative is second and C (2) is last.
      EXPECT_EQ(first[1], 1 - first[0]);
      EXPECT_EQ(first[2], 2);
    }
    // Same seed and stream name give the same result.
    EXPECT_EQ(first, second);
  }
  scs_profile_destroy(p);
}

// ---------------------------------------------------------------------------
// Unregistered stream name in draws, profile generators and voter sampling:
// the error names the stream and says how to fix it.
// ---------------------------------------------------------------------------

TEST(CApi_UnregisteredStream, DrawsGeneratorsAndSampling_NameStreamAndFix) {
  SCS_StreamManager* mgr = make_manager_with_allowlist(1, "registered");
  ASSERT_NE(mgr, nullptr);
  auto expect_message = [](const char* err) {
    const std::string msg(err);
    EXPECT_NE(msg.find("\"typo\" is not registered"), std::string::npos) << msg;
    EXPECT_NE(msg.find("Register the name"), std::string::npos) << msg;
  };
  char err[512] = {};

  double x = 0.0;
  EXPECT_EQ(scs_uniform_real(mgr, "typo", 0.0, 1.0, &x, err, 512),
            SCS_ERROR_INVALID_ARGUMENT);
  expect_message(err);

  std::memset(err, 0, sizeof(err));
  EXPECT_EQ(scs_reset_stream(mgr, "typo", 7, err, 512),
            SCS_ERROR_INVALID_ARGUMENT);
  expect_message(err);

  std::memset(err, 0, sizeof(err));
  EXPECT_EQ(scs_profile_impartial_culture(3, 3, mgr, "typo", err, 512),
            nullptr);
  expect_message(err);

  std::memset(err, 0, sizeof(err));
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
  double out[6] = {};
  EXPECT_EQ(scs_draw_voters(3, 2, &cfg, mgr, "typo", out, 6, err, 512),
            SCS_ERROR_INVALID_ARGUMENT);
  expect_message(err);

  scs_stream_manager_destroy(mgr);
}

// ---------------------------------------------------------------------------
// Competition: fix package F07 of the October 2026 review
// ---------------------------------------------------------------------------

namespace {

struct F07Run {
  SCS_CompetitionTrace* trace = nullptr;
  std::string error;
};

// One-dimensional run with two competitors and unit salience weights.
F07Run f07_run(const double* positions, const double* headings,
               const int* strategies, const double* voters, int n_voters,
               const SCS_CompetitionEngineConfig& cfg) {
  double weights[1] = {1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 1;
  char err[512] = {};
  F07Run result;
  result.trace = scs_competition_run(positions, headings, strategies, 2, voters,
                                     n_voters, 1, &dc, &cfg, nullptr, err, 512);
  result.error = err;
  return result;
}

SCS_CompetitionEngineConfig f07_config() {
  SCS_CompetitionEngineConfig cfg{};
  cfg.seat_count = 1;
  cfg.seat_rule = SCS_COMPETITION_SEAT_RULE_PLURALITY_TOP_K;
  cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
  cfg.step_config.fixed_step_size = 1.0;
  cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_PROJECT_TO_BOX;
  cfg.objective_kind = SCS_COMPETITION_OBJECTIVE_VOTE_SHARE;
  cfg.max_rounds = 3;
  cfg.termination.signature_resolution = 1e-6;
  return cfg;
}

const double kF07Stickers[2] = {0.0, 3.0};
const double kF07Headings[2] = {0.0, 0.0};
const int kF07Sticker = SCS_COMPETITION_STRATEGY_STICKER;
const int kF07StickerKinds[2] = {kF07Sticker, kF07Sticker};
const double kF07Voters[3] = {0.1, 0.2, 2.9};

}  // namespace

// Review finding S03c-006: a bad signature_resolution used to be replaced by
// 1e-6 without a word. It is now passed through and rejected.
TEST(CApi_Competition, BadSignatureResolutionIsRejected) {
  for (const double bad : {-5.0, 0.0, std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()}) {
    auto cfg = f07_config();
    cfg.termination.stop_on_cycle = 1;
    cfg.termination.cycle_memory = 4;
    cfg.termination.signature_resolution = bad;
    const auto run = f07_run(kF07Stickers, kF07Headings, kF07StickerKinds,
                             kF07Voters, 3, cfg);
    EXPECT_EQ(run.trace, nullptr) << "value " << bad;
    EXPECT_NE(run.error.find("signature_resolution must be a finite number "
                             "greater than zero"),
              std::string::npos)
        << run.error;
    scs_competition_trace_destroy(run.trace);
  }
}

// Review findings S02d-003 and S02d-010: an infinite step with the reflect
// boundary used to hang, and a NaN step failed a round later with a message
// about a position.
TEST(CApi_Competition, NonFiniteStepSizeIsRejected) {
  const int kinds[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                        SCS_COMPETITION_STRATEGY_PREDATOR};
  for (const double bad : {std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()}) {
    auto cfg = f07_config();
    cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_REFLECT;
    cfg.step_config.fixed_step_size = bad;
    const auto run =
        f07_run(kF07Stickers, kF07Headings, kinds, kF07Voters, 3, cfg);
    EXPECT_EQ(run.trace, nullptr) << "value " << bad;
    EXPECT_NE(run.error.find("fixed_step_size must be a finite number"),
              std::string::npos)
        << run.error;
    scs_competition_trace_destroy(run.trace);
  }
}

// A huge finite step with the reflect boundary returns at once, inside the
// box. The C API box is the bounding box of all points widened by 1 on each
// side, here [-1, 4].
TEST(CApi_Competition, HugeStepWithReflectBoundaryFinishes) {
  const int kinds[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                        SCS_COMPETITION_STRATEGY_PREDATOR};
  auto cfg = f07_config();
  cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_REFLECT;
  cfg.step_config.fixed_step_size = 1e17;
  const auto run =
      f07_run(kF07Stickers, kF07Headings, kinds, kF07Voters, 3, cfg);
  ASSERT_NE(run.trace, nullptr) << run.error;
  double final_positions[2] = {};
  char err[256] = {};
  ASSERT_EQ(scs_competition_trace_final_positions(run.trace, final_positions, 2,
                                                  err, 256),
            SCS_OK)
      << err;
  EXPECT_GE(final_positions[1], -1.0);
  EXPECT_LE(final_positions[1], 4.0);
  scs_competition_trace_destroy(run.trace);
}

// Review finding S02d-018.
TEST(CApi_Competition, SeatCountIsCheckedBeforeTheFirstRound) {
  auto too_many = f07_config();
  too_many.seat_count = 3;
  auto run = f07_run(kF07Stickers, kF07Headings, kF07StickerKinds, kF07Voters,
                     3, too_many);
  EXPECT_EQ(run.trace, nullptr);
  EXPECT_NE(run.error.find("seat_count = 3 and 2 active competitor"),
            std::string::npos)
      << run.error;
  scs_competition_trace_destroy(run.trace);

  auto zero = f07_config();
  zero.seat_count = 0;
  run = f07_run(kF07Stickers, kF07Headings, kF07StickerKinds, kF07Voters, 3,
                zero);
  EXPECT_EQ(run.trace, nullptr);
  EXPECT_NE(run.error.find("seat_count must be 1 or greater. Got 0."),
            std::string::npos)
      << run.error;
  scs_competition_trace_destroy(run.trace);
}

// Review findings S02d-001 and S02d-007, through the C API. Competitor 0 is an
// Aggregator supported by the voters at 0.1 and 0.2; it goes to their mean,
// 0.15, in one move although the step size is 1. Competitor 1 is an Aggregator
// with no supporters and keeps its position.
TEST(CApi_Competition, AggregatorGoesToSupporterMeanAndIdleOneStays) {
  const double positions[2] = {0.0, 3.0};
  const int kinds[2] = {SCS_COMPETITION_STRATEGY_AGGREGATOR,
                        SCS_COMPETITION_STRATEGY_AGGREGATOR};
  const double voters[2] = {0.1, 0.2};
  auto cfg = f07_config();
  cfg.max_rounds = 1;
  const auto run = f07_run(positions, kF07Headings, kinds, voters, 2, cfg);
  ASSERT_NE(run.trace, nullptr) << run.error;

  double final_positions[2] = {};
  char err[256] = {};
  ASSERT_EQ(scs_competition_trace_final_positions(run.trace, final_positions, 2,
                                                  err, 256),
            SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(final_positions[0], (0.1 + 0.2) / 2);
  EXPECT_DOUBLE_EQ(final_positions[1], 3.0);
  scs_competition_trace_destroy(run.trace);
}

// Review finding S02d-013: with only the cycle stop on, a run where nobody
// moves stops as converged, not as a cycle.
TEST(CApi_Competition, StationaryRunUnderCycleStopReportsConverged) {
  auto cfg = f07_config();
  cfg.termination.stop_on_cycle = 1;
  cfg.termination.cycle_memory = 4;
  const auto run =
      f07_run(kF07Stickers, kF07Headings, kF07StickerKinds, kF07Voters, 3, cfg);
  ASSERT_NE(run.trace, nullptr) << run.error;

  int terminated_early = 0;
  SCS_CompetitionTerminationReason reason = SCS_COMPETITION_TERM_MAX_ROUNDS;
  char err[256] = {};
  ASSERT_EQ(scs_competition_trace_termination(run.trace, &terminated_early,
                                              &reason, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(terminated_early, 1);
  EXPECT_EQ(reason, SCS_COMPETITION_TERM_CONVERGED);
  scs_competition_trace_destroy(run.trace);
}

// ---------------------------------------------------------------------------
// F12: every entry point checks its counts before it multiplies them
// (review findings SCP-003, S03a-004, S03a-005, S03a-009, S03b-002, S03b-009,
// S03c-004, S03c-008, S04e-001, S04f-005)
// ---------------------------------------------------------------------------

namespace {

// Small real arrays. A count that is refused is never used to read them.
double f12_xy[8] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0};
double f12_w[4] = {1.0, 1.0, 1.0, 1.0};

SCS_DistanceConfig f12_dist() {
  static double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;
  return dc;
}

// One call with one bad count. Returns true when the call was refused: an
// int function returned SCS_ERROR_INVALID_ARGUMENT, a handle function
// returned NULL.
using F12Call = std::function<bool(int n, char* err)>;

struct F12Case {
  const char* function;
  const char* argument;
  int min_value;  // the smallest allowed count
  bool pairs;     // true: the count is of (x, y) pairs, limit INT_MAX / 2
  F12Call call;
};

bool f12_refused(int rc) { return rc == SCS_ERROR_INVALID_ARGUMENT; }

std::vector<F12Case> f12_cases() {
  static SCS_DistanceConfig dc = f12_dist();
  static int iout[16];
  static double dout[32];
  static SCS_PairwiseResult pout[16];
  static const double* xy = f12_xy;
  std::vector<F12Case> c;
  c.push_back({"scs_convex_hull_2d", "n_points", 1, true, [](int n, char* e) {
                 int k = 0;
                 return f12_refused(
                     scs_convex_hull_2d(xy, n, dout, &k, e, 256));
               }});
  c.push_back(
      {"scs_majority_prefers_2d", "n_voters", 1, true, [](int n, char* e) {
         int o = 0;
         return f12_refused(
             scs_majority_prefers_2d(0, 0, 1, 1, xy, n, &dc, -1, &o, e, 256));
       }});
  c.push_back({"scs_pairwise_matrix_2d", "n_alts", 1, true, [](int n, char* e) {
                 return f12_refused(scs_pairwise_matrix_2d(
                     xy, n, xy, 3, &dc, -1, pout, 16, e, 256));
               }});
  c.push_back(
      {"scs_pairwise_matrix_2d", "n_voters", 1, true, [](int n, char* e) {
         return f12_refused(
             scs_pairwise_matrix_2d(xy, 3, xy, n, &dc, -1, pout, 16, e, 256));
       }});
  c.push_back({"scs_weighted_majority_prefers_2d", "n_voters", 1, true,
               [](int n, char* e) {
                 int o = 0;
                 return f12_refused(scs_weighted_majority_prefers_2d(
                     0, 0, 1, 1, xy, n, f12_w, &dc, 0.5, &o, e, 256));
               }});
  c.push_back({"scs_winset_2d", "n_voters", 1, true, [](int n, char* e) {
                 return scs_winset_2d(0, 0, xy, n, &dc, -1, 16, e, 256) ==
                        nullptr;
               }});
  c.push_back(
      {"scs_weighted_winset_2d", "n_voters", 1, true, [](int n, char* e) {
         return scs_weighted_winset_2d(0, 0, xy, n, f12_w, &dc, 0.5, 16, e,
                                       256) == nullptr;
       }});
  c.push_back(
      {"scs_winset_with_veto_2d", "n_voters", 1, true, [](int n, char* e) {
         return scs_winset_with_veto_2d(0, 0, xy, n, &dc, nullptr, 0, -1, 16, e,
                                        256) == nullptr;
       }});
  c.push_back(
      {"scs_winset_with_veto_2d", "n_veto", 0, true, [](int n, char* e) {
         return scs_winset_with_veto_2d(0, 0, xy, 3, &dc, xy, n, -1, 16, e,
                                        256) == nullptr;
       }});
  c.push_back(
      {"scs_winset_interval_1d", "n_voters", 1, false, [](int n, char* e) {
         double lo = 0, hi = 0;
         return f12_refused(
             scs_winset_interval_1d(xy, n, 0.5, &lo, &hi, e, 256));
       }});
  c.push_back({"voronoi_cells_2d", "n_sites", 1, true, [](int n, char* e) {
                 int a = 0, b = 0;
                 return f12_refused(scs_voronoi_cells_2d_size(
                     xy, n, -1, -1, 2, 2, &a, &b, e, 256));
               }});
  c.push_back({"voronoi_cells_2d", "n_sites", 1, true, [](int n, char* e) {
                 int a = 0;
                 return f12_refused(scs_voronoi_cells_2d(
                     xy, n, -1, -1, 2, 2, dout, 16, &a, iout, 16, e, 256));
               }});
  c.push_back({"voronoi_cells_2d", "n_sites", 1, true, [](int n, char* e) {
                 SCS_VoronoiCellsHeap h{};
                 return f12_refused(scs_voronoi_cells_2d_heap(xy, n, -1, -1, 2,
                                                              2, &h, e, 256));
               }});
  c.push_back({"scs_yolk_2d", "n_voters", 2, true, [](int n, char* e) {
                 SCS_Yolk2d y{};
                 return f12_refused(scs_yolk_2d(xy, n, &dc, -1, &y, e, 256));
               }});
  c.push_back({"scs_copeland_scores_2d", "n_alts", 1, true, [](int n, char* e) {
                 return f12_refused(scs_copeland_scores_2d(
                     xy, n, xy, 3, &dc, -1, iout, 16, e, 256));
               }});
  c.push_back(
      {"scs_copeland_scores_2d", "n_voters", 1, true, [](int n, char* e) {
         return f12_refused(
             scs_copeland_scores_2d(xy, 3, xy, n, &dc, -1, iout, 16, e, 256));
       }});
  c.push_back({"scs_copeland_winner_2d", "n_alts", 1, true, [](int n, char* e) {
                 int w = 0;
                 return f12_refused(
                     scs_copeland_winner_2d(xy, n, xy, 3, &dc, -1, &w, e, 256));
               }});
  c.push_back(
      {"scs_copeland_winner_2d", "n_voters", 1, true, [](int n, char* e) {
         int w = 0;
         return f12_refused(
             scs_copeland_winner_2d(xy, 3, xy, n, &dc, -1, &w, e, 256));
       }});
  c.push_back(
      {"scs_has_condorcet_winner_2d", "n_alts", 1, true, [](int n, char* e) {
         int f = 0;
         return f12_refused(
             scs_has_condorcet_winner_2d(xy, n, xy, 3, &dc, -1, &f, e, 256));
       }});
  c.push_back(
      {"scs_has_condorcet_winner_2d", "n_voters", 1, true, [](int n, char* e) {
         int f = 0;
         return f12_refused(
             scs_has_condorcet_winner_2d(xy, 3, xy, n, &dc, -1, &f, e, 256));
       }});
  c.push_back(
      {"scs_condorcet_winner_2d", "n_alts", 1, true, [](int n, char* e) {
         int f = 0, w = 0;
         return f12_refused(
             scs_condorcet_winner_2d(xy, n, xy, 3, &dc, -1, &f, &w, e, 256));
       }});
  c.push_back(
      {"scs_condorcet_winner_2d", "n_voters", 1, true, [](int n, char* e) {
         int f = 0, w = 0;
         return f12_refused(
             scs_condorcet_winner_2d(xy, 3, xy, n, &dc, -1, &f, &w, e, 256));
       }});
  c.push_back({"scs_core_2d", "n_voters", 1, true, [](int n, char* e) {
                 int f = 0;
                 double x = 0, y = 0;
                 return f12_refused(
                     scs_core_2d(xy, n, &dc, -1, &f, &x, &y, e, 256));
               }});
  c.push_back({"scs_uncovered_set_2d", "n_alts", 1, true, [](int n, char* e) {
                 int k = 0;
                 return f12_refused(scs_uncovered_set_2d(xy, n, xy, 3, &dc, -1,
                                                         iout, 16, &k, e, 256));
               }});
  c.push_back({"scs_uncovered_set_2d", "n_voters", 1, true, [](int n, char* e) {
                 int k = 0;
                 return f12_refused(scs_uncovered_set_2d(xy, 3, xy, n, &dc, -1,
                                                         iout, 16, &k, e, 256));
               }});
  c.push_back({"scs_uncovered_set_boundary_2d", "n_voters", 1, true,
               [](int n, char* e) {
                 int k = 0;
                 return f12_refused(scs_uncovered_set_boundary_size_2d(
                     xy, n, &dc, 5, -1, &k, e, 256));
               }});
  c.push_back({"scs_uncovered_set_boundary_2d", "n_voters", 1, true,
               [](int n, char* e) {
                 int k = 0;
                 return f12_refused(scs_uncovered_set_boundary_2d(
                     xy, n, &dc, 5, -1, dout, 16, &k, e, 256));
               }});
  c.push_back({"scs_uncovered_set_boundary_2d_heap", "n_voters", 1, true,
               [](int n, char* e) {
                 double* out = f12_xy;  // must come back as NULL
                 int k = -1;
                 const bool refused =
                     f12_refused(scs_uncovered_set_boundary_2d_heap(
                         xy, n, &dc, 5, -1, &out, &k, e, 256));
                 return refused && out == nullptr && k == 0;
               }});
  c.push_back({"scs_heart_2d", "n_alts", 1, true, [](int n, char* e) {
                 int k = 0;
                 return f12_refused(
                     scs_heart_2d(xy, n, xy, 3, &dc, -1, iout, 16, &k, e, 256));
               }});
  c.push_back({"scs_heart_2d", "n_voters", 1, true, [](int n, char* e) {
                 int k = 0;
                 return f12_refused(
                     scs_heart_2d(xy, 3, xy, n, &dc, -1, iout, 16, &k, e, 256));
               }});
  c.push_back(
      {"scs_heart_boundary_size_2d", "n_voters", 1, true, [](int n, char* e) {
         int k = 0;
         return f12_refused(
             scs_heart_boundary_size_2d(xy, n, &dc, 5, -1, &k, e, 256));
       }});
  c.push_back(
      {"scs_heart_boundary_2d", "n_voters", 1, true, [](int n, char* e) {
         int k = 0;
         return f12_refused(
             scs_heart_boundary_2d(xy, n, &dc, 5, -1, dout, 16, &k, e, 256));
       }});
  c.push_back(
      {"scs_profile_build_spatial", "n_alts", 1, true, [](int n, char* e) {
         return scs_profile_build_spatial(xy, n, xy, 3, &dc, e, 256) == nullptr;
       }});
  c.push_back(
      {"scs_profile_build_spatial", "n_voters", 1, true, [](int n, char* e) {
         return scs_profile_build_spatial(xy, 3, xy, n, &dc, e, 256) == nullptr;
       }});
  c.push_back({"scs_profile_from_utility_matrix", "n_voters", 1, false,
               [](int n, char* e) {
                 return scs_profile_from_utility_matrix(xy, n, 2, e, 256) ==
                        nullptr;
               }});
  c.push_back({"scs_profile_from_utility_matrix", "n_alts", 1, false,
               [](int n, char* e) {
                 return scs_profile_from_utility_matrix(xy, 2, n, e, 256) ==
                        nullptr;
               }});
  c.push_back(
      {"scs_approval_scores_spatial", "n_alts", 1, true, [](int n, char* e) {
         return f12_refused(scs_approval_scores_spatial(xy, n, xy, 3, 1.0, &dc,
                                                        iout, 16, e, 256));
       }});
  c.push_back(
      {"scs_approval_scores_spatial", "n_voters", 1, true, [](int n, char* e) {
         return f12_refused(scs_approval_scores_spatial(xy, 3, xy, n, 1.0, &dc,
                                                        iout, 16, e, 256));
       }});
  c.push_back({"scs_approval_all_winners_spatial", "n_alts", 1, true,
               [](int n, char* e) {
                 int k = 0;
                 return f12_refused(scs_approval_all_winners_spatial(
                     xy, n, xy, 3, 1.0, &dc, iout, 16, &k, e, 256));
               }});
  c.push_back({"scs_approval_all_winners_spatial", "n_voters", 1, true,
               [](int n, char* e) {
                 int k = 0;
                 return f12_refused(scs_approval_all_winners_spatial(
                     xy, 3, xy, n, 1.0, &dc, iout, 16, &k, e, 256));
               }});
  c.push_back({"scs_rank_by_scores", "n_alts", 1, false, [](int n, char* e) {
                 return f12_refused(
                     scs_rank_by_scores(xy, n, SCS_TIEBREAK_SMALLEST_INDEX,
                                        nullptr, nullptr, iout, 16, e, 256));
               }});
  c.push_back({"scs_pairwise_ranking_from_matrix", "n_alts", 1, false,
               [](int n, char* e) {
                 return f12_refused(scs_pairwise_ranking_from_matrix(
                     pout, n, SCS_TIEBREAK_SMALLEST_INDEX, nullptr, nullptr,
                     iout, 16, e, 256));
               }});
  c.push_back(
      {"scs_marginal_median_2d", "n_voters", 1, true, [](int n, char* e) {
         double x = 0, y = 0;
         return f12_refused(scs_marginal_median_2d(xy, n, &x, &y, e, 256));
       }});
  c.push_back({"scs_centroid_2d", "n_voters", 1, true, [](int n, char* e) {
                 double x = 0, y = 0;
                 return f12_refused(scs_centroid_2d(xy, n, &x, &y, e, 256));
               }});
  c.push_back(
      {"scs_geometric_mean_2d", "n_voters", 1, true, [](int n, char* e) {
         double x = 0, y = 0;
         return f12_refused(scs_geometric_mean_2d(xy, n, &x, &y, e, 256));
       }});
  return c;
}

void f12_expect_refused(const F12Case& c, int n) {
  SCOPED_TRACE(std::string(c.function) + " " + c.argument + " = " +
               std::to_string(n));
  char err[256] = {};
  EXPECT_TRUE(c.call(n, err)) << "not refused; message: " << err;
  const std::string msg(err);
  const std::string want = std::string(c.function) + ": " + c.argument +
                           " must be from " + std::to_string(c.min_value) +
                           " to ";
  EXPECT_NE(msg.find(want), std::string::npos) << msg;
  EXPECT_NE(msg.find("but got " + std::to_string(n) + "."), std::string::npos)
      << msg;
}

}  // namespace

TEST(CApi_Counts, NegativeCountsAreRefusedBeforeAnyArithmetic) {
  // -1073741825 * 2 wraps to a large positive int: before F12 the library
  // then read about 2 billion doubles past the array.
  for (const F12Case& c : f12_cases()) {
    f12_expect_refused(c, -1);
    f12_expect_refused(c, -1073741825);
    f12_expect_refused(c, INT_MIN);
  }
}

TEST(CApi_Counts, CountsBelowTheMinimumAreRefused) {
  for (const F12Case& c : f12_cases()) {
    for (int n = 0; n < c.min_value; ++n) f12_expect_refused(c, n);
  }
}

TEST(CApi_Counts, CountsOfPairsAboveHalfIntMaxAreRefused) {
  // INT_MAX / 2 + 1 = 1073741824: times 2 no longer fits in an int.
  for (const F12Case& c : f12_cases()) {
    if (!c.pairs) continue;
    f12_expect_refused(c, INT_MAX / 2 + 1);
    f12_expect_refused(c, INT_MAX);
  }
}

TEST(CApi_Counts, TheSmallestAllowedCountIsStillAccepted) {
  // Guards against an off-by-one in the helper: the functions that take
  // (x, y) pairs must accept their documented minimum.
  SCS_DistanceConfig dc = f12_dist();
  char err[256] = {};
  double out[16];
  int n = 0;
  EXPECT_EQ(scs_convex_hull_2d(f12_xy, 1, out, &n, err, 256), SCS_OK) << err;
  int pref = 0;
  EXPECT_EQ(
      scs_majority_prefers_2d(0, 0, 1, 1, f12_xy, 1, &dc, -1, &pref, err, 256),
      SCS_OK)
      << err;
  int found = 0, winner = -1;
  EXPECT_EQ(scs_condorcet_winner_2d(f12_xy, 1, f12_xy, 1, &dc, -1, &found,
                                    &winner, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(found, 1);
  SCS_Winset* ws = scs_winset_with_veto_2d(0.5, 0.5, f12_xy, 3, &dc, nullptr, 0,
                                           -1, 16, err, 256);
  EXPECT_NE(ws, nullptr) << err;
  scs_winset_destroy(ws);
}

TEST(CApi_Counts, ProductsOfCountsThatOverflowAreRefused) {
  SCS_DistanceConfig dc = f12_dist();
  char err[256] = {};
  // 46341 * 46341 > INT_MAX: before F12 the product wrapped and a buffer of
  // 1 result passed the size check.
  SCS_PairwiseResult one[1];
  EXPECT_EQ(scs_pairwise_matrix_2d(f12_xy, 46341, f12_xy, 3, &dc, -1, one, 1,
                                   err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("n_alts * n_alts must be at most 2147483647"),
            std::string::npos)
      << err;
  // 46340 * 46340 fits; the small buffer is then reported as too small.
  EXPECT_EQ(scs_pairwise_matrix_2d(f12_xy, 46340, f12_xy, 3, &dc, -1, one, 1,
                                   err, 256),
            SCS_ERROR_BUFFER_TOO_SMALL);

  int rank[4];
  err[0] = '\0';
  EXPECT_EQ(
      scs_pairwise_ranking_from_matrix(one, 46341, SCS_TIEBREAK_SMALLEST_INDEX,
                                       nullptr, nullptr, rank, 4, err, 256),
      SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("n_alts * n_alts"), std::string::npos) << err;

  err[0] = '\0';
  EXPECT_EQ(scs_profile_from_utility_matrix(f12_xy, 65536, 65536, err, 256),
            nullptr);
  EXPECT_NE(std::string(err).find("n_voters * n_alts"), std::string::npos)
      << err;
  err[0] = '\0';
  EXPECT_EQ(
      scs_profile_build_spatial(f12_xy, 65536, f12_xy, 65536, &dc, err, 256),
      nullptr);
  EXPECT_NE(std::string(err).find("n_voters * n_alts"), std::string::npos)
      << err;

  // The grid of the boundary functions has grid_resolution squared points.
  int n = 0;
  double out[16];
  err[0] = '\0';
  EXPECT_EQ(scs_uncovered_set_boundary_2d(f12_xy, 3, &dc, 46341, -1, out, 8, &n,
                                          err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("grid_resolution * grid_resolution"),
            std::string::npos)
      << err;
  err[0] = '\0';
  EXPECT_EQ(
      scs_heart_boundary_2d(f12_xy, 3, &dc, 46341, -1, out, 8, &n, err, 256),
      SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("grid_resolution * grid_resolution"),
            std::string::npos)
      << err;
}

TEST(CApi_Counts, GeneratorsAndSamplerRefuseBadCounts) {
  SCS_DistanceConfig dc = f12_dist();
  char err[256] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(7, err, 256);
  ASSERT_NE(mgr, nullptr) << err;
  const char* names[1] = {"s"};
  ASSERT_EQ(scs_register_streams(mgr, names, 1, err, 256), SCS_OK) << err;

  for (int bad : {-1, 0, -1073741825}) {
    SCOPED_TRACE(bad);
    err[0] = '\0';
    EXPECT_EQ(scs_profile_impartial_culture(bad, 3, mgr, "s", err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find("n_voters must be from 1"),
              std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(scs_profile_impartial_culture(3, bad, mgr, "s", err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find("n_alts must be from 1"), std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(scs_profile_uniform_spatial(bad, 3, 2, -1.0, 1.0, &dc, mgr, "s",
                                          err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find("n_voters must be from 1"),
              std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(scs_profile_uniform_spatial(3, bad, 2, -1.0, 1.0, &dc, mgr, "s",
                                          err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find("n_alts must be from 1"), std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(scs_profile_gaussian_spatial(bad, 3, 2, 0.0, 1.0, &dc, mgr, "s",
                                           err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find("n_voters must be from 1"),
              std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(scs_profile_gaussian_spatial(3, bad, 2, 0.0, 1.0, &dc, mgr, "s",
                                           err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find("n_alts must be from 1"), std::string::npos)
        << err;
    SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
    double out[4];
    err[0] = '\0';
    EXPECT_EQ(scs_draw_voters(bad, 2, &cfg, mgr, "s", out, 4, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("n_voters must be from 1"),
              std::string::npos)
        << err;
  }
  // 2^30 voters times 2 wrapped negative before F12, so a buffer of 2 passed.
  SCS_VoterSamplerConfig cfg{SCS_VOTER_SAMPLER_UNIFORM, -1.0, 1.0};
  double out[2];
  err[0] = '\0';
  EXPECT_EQ(scs_draw_voters(1073741824, 2, &cfg, mgr, "s", out, 2, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("n_voters must be from 1 to 1073741823"),
            std::string::npos)
      << err;
  err[0] = '\0';
  EXPECT_EQ(scs_draw_voters(1073741823, 2, &cfg, mgr, "s", out, 2, err, 256),
            SCS_ERROR_BUFFER_TOO_SMALL);

  // Stream names: 0 clears the list, a negative count is refused.
  err[0] = '\0';
  EXPECT_EQ(scs_register_streams(mgr, nullptr, -1, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_NE(std::string(err).find("n_names must be from 0"), std::string::npos)
      << err;
  EXPECT_EQ(scs_register_streams(mgr, names, -1, err, 256),
            SCS_ERROR_INVALID_ARGUMENT);
  EXPECT_EQ(scs_register_streams(mgr, nullptr, 0, err, 256), SCS_OK) << err;
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_Counts, ScoringRulesRefuseBadWeightCounts) {
  const double util[6] = {3.0, 2.0, 1.0, 1.0, 2.0, 3.0};
  char err[256] = {};
  SCS_Profile* p = scs_profile_from_utility_matrix(util, 2, 3, err, 256);
  ASSERT_NE(p, nullptr) << err;
  const double w[3] = {2.0, 1.0, 0.0};
  for (int bad : {-1, 0, INT_MIN}) {
    SCOPED_TRACE(bad);
    double scores[3];
    int winners[3];
    int n = 0, one = -1;
    err[0] = '\0';
    EXPECT_EQ(scs_scoring_rule_scores(p, w, bad, scores, 3, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("n_weights must be from 1"),
              std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(scs_scoring_rule_all_winners(p, w, bad, winners, 3, &n, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("n_weights must be from 1"),
              std::string::npos)
        << err;
    err[0] = '\0';
    EXPECT_EQ(
        scs_scoring_rule_one_winner(p, w, bad, SCS_TIEBREAK_SMALLEST_INDEX,
                                    nullptr, nullptr, &one, err, 256),
        SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("n_weights must be from 1"),
              std::string::npos)
        << err;
  }
  scs_profile_destroy(p);
}

TEST(CApi_Counts, CompetitionRefusesBadCountsAndProducts) {
  SCS_DistanceConfig dc = f12_dist();
  SCS_CompetitionEngineConfig cfg{};
  const int kinds[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                        SCS_COMPETITION_STRATEGY_STICKER};
  char err[256] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(7, err, 256);
  ASSERT_NE(mgr, nullptr) << err;
  struct Bad {
    int n_competitors, n_voters, n_dims, num_runs;
    const char* needle;
  };
  const Bad bad[] = {
    {0, 3, 2, 2, "n_competitors must be from 1"},
    {-1, 3, 2, 2, "n_competitors must be from 1"},
    {-1073741825, 3, 2, 2, "n_competitors must be from 1"},
    {2, 0, 2, 2, "n_voters must be from 1"},
    {2, -1073741825, 2, 2, "n_voters must be from 1"},
    {2, 3, 0, 2, "n_dims must be from 1"},
    {2, 3, -1, 2, "n_dims must be from 1"},
    {65536, 3, 65536, 2, "n_competitors * n_dims must be at most"},
    {2, 65536, 65536, 2, "n_voters * n_dims must be at most"},
    {1073741824, 3, 2, 2, "n_competitors * n_dims must be at most"},
    {2, 1073741824, 2, 2, "n_voters * n_dims must be at most"},
  };
  for (const Bad& b : bad) {
    SCOPED_TRACE(b.needle);
    err[0] = '\0';
    EXPECT_EQ(
        scs_competition_run(f12_xy, nullptr, kinds, b.n_competitors, f12_xy,
                            b.n_voters, b.n_dims, &dc, &cfg, mgr, err, 256),
        nullptr);
    EXPECT_NE(std::string(err).find(b.needle), std::string::npos) << err;
    err[0] = '\0';
    EXPECT_EQ(scs_competition_run_experiment(
                  f12_xy, nullptr, kinds, b.n_competitors, f12_xy, b.n_voters,
                  b.n_dims, &dc, &cfg, 7, b.num_runs, err, 256),
              nullptr);
    EXPECT_NE(std::string(err).find(b.needle), std::string::npos) << err;
  }
  for (int runs : {0, -1, INT_MIN}) {
    err[0] = '\0';
    EXPECT_EQ(
        scs_competition_run_experiment(f12_xy, nullptr, kinds, 2, f12_xy, 3, 2,
                                       &dc, &cfg, 7, runs, err, 256),
        nullptr);
    EXPECT_NE(std::string(err).find("num_runs must be from 1"),
              std::string::npos)
        << err;
  }
  // 2 competitors * 2 dimensions fit, but times 2^30 runs does not.
  err[0] = '\0';
  EXPECT_EQ(
      scs_competition_run_experiment(f12_xy, nullptr, kinds, 2, f12_xy, 3, 2,
                                     &dc, &cfg, 7, 1073741824, err, 256),
      nullptr);
  EXPECT_NE(std::string(err).find("num_runs * n_competitors * n_dims"),
            std::string::npos)
      << err;
  scs_stream_manager_destroy(mgr);
}

// ---------------------------------------------------------------------------
// F13: an option value that names no option is an error, never a default
// (review findings S03a-002, S03b-008, S03c-003, S03h-002, S04e-003, S04f-012)
// ---------------------------------------------------------------------------

namespace {

// The message every unknown option gives: "<fn>: <setting> is <value>, but
// it must be <allowed values>."
void f13_expect_message(const char* err, const std::string& fn,
                        const std::string& setting, int value) {
  const std::string msg(err);
  const std::string want = fn + ": " + setting + " is " +
                           std::to_string(value) + ", but it must be 0 (";
  EXPECT_EQ(msg.rfind(want, 0), 0u) << msg;
}

const int f13_bad[] = {99, -1, INT_MIN, INT_MAX};

}  // namespace

TEST(CApi_Options, UnknownLossTypeIsRefusedEverywhere) {
  double w1[1] = {1.0};
  double w2[2] = {1.0, 1.0};
  SCS_DistanceConfig d1{};
  d1.distance_type = SCS_DIST_EUCLIDEAN;
  d1.order_p = 2.0;
  d1.salience_weights = w1;
  d1.n_weights = 1;
  SCS_DistanceConfig d2 = d1;
  d2.salience_weights = w2;
  d2.n_weights = 2;
  // 3 was threshold loss, which was removed; it must not run as quadratic.
  for (int bad : {99, -1, 3, INT_MIN, INT_MAX}) {
    SCOPED_TRACE(bad);
    SCS_LossConfig lc = make_linear(1.0);
    lc.loss_type = static_cast<SCS_LossType>(bad);
    char err[256] = {};
    double out = 123.0;
    double pts[2];
    int n = 0;
    SCS_LevelSet2d ls{};
    double xy[64];
    const char* setting = "loss_cfg->loss_type";

    EXPECT_EQ(scs_distance_to_utility(2.0, &lc, &out, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_distance_to_utility", setting, bad);
    EXPECT_EQ(out, 123.0);
    EXPECT_EQ(scs_normalize_utility(-1.0, 2.0, &lc, &out, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_normalize_utility", setting, bad);
    EXPECT_EQ(scs_level_set_1d(0.0, 1.0, -1.0, &lc, pts, &n, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_level_set_1d", setting, bad);
    EXPECT_EQ(scs_ic_interval_1d(0.0, 1.0, &lc, &d1, pts, &n, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_ic_interval_1d", setting, bad);
    EXPECT_EQ(scs_level_set_2d(0.0, 0.0, -1.0, &lc, &d2, &ls, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_level_set_2d", setting, bad);
    // The compound function reports the step that refused the value.
    EXPECT_EQ(scs_level_set_polygon_2d(0.0, 0.0, -1.0, &lc, &d2, 8, xy, 32, &n,
                                       err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_level_set_2d", setting, bad);
    EXPECT_EQ(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &d2, 8, xy, 32, &n,
                                err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_ic_polygon_2d", setting, bad);
  }
}

TEST(CApi_Options, UnknownDistanceTypeIsRefusedEverywhere) {
  double w1[1] = {1.0};
  double w2[2] = {1.0, 1.0};
  double a[6] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0};
  const SCS_LossConfig lc = make_linear(1.0);
  const char* setting = "dist_cfg->distance_type";
  for (int bad : f13_bad) {
    SCOPED_TRACE(bad);
    SCS_DistanceConfig d1{};
    d1.distance_type = static_cast<SCS_DistanceType>(bad);
    d1.order_p = 2.0;
    d1.salience_weights = w1;
    d1.n_weights = 1;
    SCS_DistanceConfig d2 = d1;
    d2.salience_weights = w2;
    d2.n_weights = 2;
    char err[256] = {};
    double out = 0.0;
    double pts[2];
    int n = 0;
    int iout[8];
    SCS_LevelSet2d ls{};
    double xy[64];

    EXPECT_EQ(scs_calculate_distance(a, a + 2, 2, &d2, &out, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_calculate_distance", setting, bad);
    EXPECT_EQ(scs_ic_interval_1d(0.0, 1.0, &lc, &d1, pts, &n, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_ic_interval_1d", setting, bad);
    // Before F13 these two ran as Euclidean distance.
    EXPECT_EQ(scs_level_set_2d(0.0, 0.0, -1.0, &lc, &d2, &ls, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_level_set_2d", setting, bad);
    EXPECT_EQ(scs_ic_polygon_2d(0.0, 0.0, 1.0, 0.0, &lc, &d2, 8, xy, 32, &n,
                                err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_ic_polygon_2d", setting, bad);
    // Functions that use the shared 2D distance settings.
    int pref = 0;
    EXPECT_EQ(
        scs_majority_prefers_2d(0, 0, 1, 1, a, 3, &d2, -1, &pref, err, 256),
        SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_majority_prefers_2d", setting, bad);
    EXPECT_EQ(scs_winset_2d(0, 0, a, 3, &d2, -1, 16, err, 256), nullptr);
    f13_expect_message(err, "scs_winset_2d", setting, bad);
    EXPECT_EQ(scs_copeland_scores_2d(a, 3, a, 3, &d2, -1, iout, 8, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_copeland_scores_2d", setting, bad);
    EXPECT_EQ(scs_profile_build_spatial(a, 3, a, 3, &d2, err, 256), nullptr);
    f13_expect_message(err, "scs_profile_build_spatial", setting, bad);
    EXPECT_EQ(
        scs_approval_scores_spatial(a, 3, a, 3, 1.0, &d2, iout, 8, err, 256),
        SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_approval_scores_spatial", setting, bad);
  }
}

TEST(CApi_Options, UnknownLevelSetTypeAndSamplerKindAreRefused) {
  for (int bad : f13_bad) {
    SCOPED_TRACE(bad);
    char err[256] = {};
    SCS_LevelSet2d ls{};
    ls.type = static_cast<SCS_LevelSetType>(bad);
    ls.param0 = 1.0;
    int n = 0;
    EXPECT_EQ(scs_level_set_to_polygon(&ls, 8, nullptr, 0, &n, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_level_set_to_polygon", "level_set->type", bad);

    SCS_StreamManager* mgr = scs_stream_manager_create(7, err, 256);
    ASSERT_NE(mgr, nullptr) << err;
    SCS_VoterSamplerConfig cfg{static_cast<SCS_VoterSamplerKind>(bad), -1.0,
                               1.0};
    double out[4];
    EXPECT_EQ(scs_draw_voters(2, 2, &cfg, mgr, "s", out, 4, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_draw_voters", "config->kind", bad);
    scs_stream_manager_destroy(mgr);
  }
}

TEST(CApi_Options, UnknownTieBreakIsRefusedWhetherOrNotThereIsATie) {
  char err[256] = {};
  // tied: two voters with opposite rankings. clear: both rank 0 first.
  const double tied_u[6] = {3.0, 2.0, 1.0, 1.0, 2.0, 3.0};
  const double clear_u[6] = {3.0, 2.0, 1.0, 3.0, 2.0, 1.0};
  SCS_Profile* profiles[2] = {
    scs_profile_from_utility_matrix(tied_u, 2, 3, err, 256),
    scs_profile_from_utility_matrix(clear_u, 2, 3, err, 256)};
  ASSERT_NE(profiles[0], nullptr) << err;
  ASSERT_NE(profiles[1], nullptr) << err;
  const double w[3] = {2.0, 1.0, 0.0};
  const double scores[3] = {1.0, 1.0, 0.0};
  const SCS_PairwiseResult mat[9] = {0, 1, 1, -1, 0, 1, -1, -1, 0};
  for (int bad : f13_bad) {
    SCOPED_TRACE(bad);
    const SCS_TieBreak tb = static_cast<SCS_TieBreak>(bad);
    for (SCS_Profile* p : profiles) {
      int win = -9;
      int rank[3] = {-9, -9, -9};
      EXPECT_EQ(
          scs_plurality_one_winner(p, tb, nullptr, nullptr, &win, err, 256),
          SCS_ERROR_INVALID_ARGUMENT);
      f13_expect_message(err, "scs_plurality_one_winner", "tie_break", bad);
      EXPECT_EQ(scs_borda_one_winner(p, tb, nullptr, nullptr, &win, err, 256),
                SCS_ERROR_INVALID_ARGUMENT);
      f13_expect_message(err, "scs_borda_one_winner", "tie_break", bad);
      EXPECT_EQ(scs_borda_ranking(p, tb, nullptr, nullptr, rank, 3, err, 256),
                SCS_ERROR_INVALID_ARGUMENT);
      f13_expect_message(err, "scs_borda_ranking", "tie_break", bad);
      EXPECT_EQ(
          scs_antiplurality_one_winner(p, tb, nullptr, nullptr, &win, err, 256),
          SCS_ERROR_INVALID_ARGUMENT);
      f13_expect_message(err, "scs_antiplurality_one_winner", "tie_break", bad);
      EXPECT_EQ(scs_scoring_rule_one_winner(p, w, 3, tb, nullptr, nullptr, &win,
                                            err, 256),
                SCS_ERROR_INVALID_ARGUMENT);
      f13_expect_message(err, "scs_scoring_rule_one_winner", "tie_break", bad);
      EXPECT_EQ(win, -9);
      EXPECT_EQ(rank[0], -9);
    }
    int rank[3];
    EXPECT_EQ(
        scs_rank_by_scores(scores, 3, tb, nullptr, nullptr, rank, 3, err, 256),
        SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_rank_by_scores", "tie_break", bad);
    EXPECT_EQ(scs_pairwise_ranking_from_matrix(mat, 3, tb, nullptr, nullptr,
                                               rank, 3, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    f13_expect_message(err, "scs_pairwise_ranking_from_matrix", "tie_break",
                       bad);
  }
  // Both real values still work.
  int win = -9;
  EXPECT_EQ(scs_plurality_one_winner(profiles[0], SCS_TIEBREAK_SMALLEST_INDEX,
                                     nullptr, nullptr, &win, err, 256),
            SCS_OK)
      << err;
  EXPECT_EQ(win, 0);
  scs_profile_destroy(profiles[0]);
  scs_profile_destroy(profiles[1]);
}

TEST(CApi_Options, UnknownCompetitionOptionsAreRefused) {
  double pos[4] = {0.0, 0.1, 1.9, 1.9};
  double voters[8] = {0.0, 0.0, 1.0, 1.0, 2.0, 0.0, 0.5, 1.5};
  double w2[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = w2;
  dc.n_weights = 2;
  const int stickers[2] = {SCS_COMPETITION_STRATEGY_STICKER,
                           SCS_COMPETITION_STRATEGY_STICKER};
  auto good = [] {
    SCS_CompetitionEngineConfig cfg{};
    cfg.seat_count = 1;
    cfg.seat_rule = SCS_COMPETITION_SEAT_RULE_PLURALITY_TOP_K;
    cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
    cfg.step_config.fixed_step_size = 0.1;
    cfg.step_config.max_step_size = 1.0;
    cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_PROJECT_TO_BOX;
    cfg.objective_kind = SCS_COMPETITION_OBJECTIVE_VOTE_SHARE;
    cfg.max_rounds = 2;
    cfg.termination.position_epsilon = 1e-8;
    cfg.termination.signature_resolution = 1e-6;
    cfg.termination.objective_epsilon = 1e-8;
    return cfg;
  };
  char err[256] = {};
  // The settings are valid as they stand.
  {
    SCS_CompetitionEngineConfig cfg = good();
    SCS_CompetitionTrace* t = scs_competition_run(
        pos, nullptr, stickers, 2, voters, 4, 2, &dc, &cfg, nullptr, err, 256);
    ASSERT_NE(t, nullptr) << err;
    scs_competition_trace_destroy(t);
  }
  struct Field {
    const char* setting;
    std::function<void(SCS_CompetitionEngineConfig&, int)> set;
  };
  const Field fields[] = {
    {"engine_cfg->seat_rule",
     [](SCS_CompetitionEngineConfig& c, int v) {
       c.seat_rule = static_cast<SCS_CompetitionSeatRule>(v);
     }},
    {"engine_cfg->step_config.kind",
     [](SCS_CompetitionEngineConfig& c, int v) {
       c.step_config.kind = static_cast<SCS_CompetitionStepPolicyKind>(v);
     }},
    {"engine_cfg->boundary_policy",
     [](SCS_CompetitionEngineConfig& c, int v) {
       c.boundary_policy = static_cast<SCS_CompetitionBoundaryPolicy>(v);
     }},
    {"engine_cfg->objective_kind",
     [](SCS_CompetitionEngineConfig& c, int v) {
       c.objective_kind = static_cast<SCS_CompetitionObjectiveKind>(v);
     }},
  };
  for (const Field& f : fields) {
    for (int bad : f13_bad) {
      SCOPED_TRACE(std::string(f.setting) + " = " + std::to_string(bad));
      SCS_CompetitionEngineConfig cfg = good();
      f.set(cfg, bad);
      EXPECT_EQ(scs_competition_run(pos, nullptr, stickers, 2, voters, 4, 2,
                                    &dc, &cfg, nullptr, err, 256),
                nullptr);
      f13_expect_message(err, "scs_competition_run", f.setting, bad);
      EXPECT_EQ(
          scs_competition_run_experiment(pos, nullptr, stickers, 2, voters, 4,
                                         2, &dc, &cfg, 7, 2, err, 256),
          nullptr);
      f13_expect_message(err, "scs_competition_run_experiment", f.setting, bad);
    }
  }
  // Step kind 2 was the share-delta step, removed in fix package F31 (owner
  // question Q32). It is refused like any other unknown value, and the message
  // lists the two kinds that remain.
  {
    SCS_CompetitionEngineConfig cfg = good();
    cfg.step_config.kind = static_cast<SCS_CompetitionStepPolicyKind>(2);
    EXPECT_EQ(scs_competition_run(pos, nullptr, stickers, 2, voters, 4, 2, &dc,
                                  &cfg, nullptr, err, 256),
              nullptr);
    EXPECT_STREQ(err,
                 "scs_competition_run: engine_cfg->step_config.kind is 2, but "
                 "it must be 0 (fixed) or 1 (random_uniform).");
  }
  for (int bad : f13_bad) {
    SCOPED_TRACE(bad);
    SCS_CompetitionEngineConfig cfg = good();
    const int kinds[2] = {SCS_COMPETITION_STRATEGY_STICKER, bad};
    EXPECT_EQ(scs_competition_run(pos, nullptr, kinds, 2, voters, 4, 2, &dc,
                                  &cfg, nullptr, err, 256),
              nullptr);
    f13_expect_message(err, "scs_competition_run", "strategy_kinds[1]", bad);
    SCS_DistanceConfig bad_dc = dc;
    bad_dc.distance_type = static_cast<SCS_DistanceType>(bad);
    EXPECT_EQ(scs_competition_run(pos, nullptr, stickers, 2, voters, 4, 2,
                                  &bad_dc, &cfg, nullptr, err, 256),
              nullptr);
    f13_expect_message(err, "scs_competition_run", "dist_cfg->distance_type",
                       bad);
  }
}

// The sizes of the public structures. The Python binding declares the same
// structures by hand (python/src/socialchoicelab/_loader.py) and its test
// python/tests/test_struct_sizes.py checks the same numbers, so a change to
// one side that is not made on the other fails one of the two tests.
TEST(CApi_Options, OptionTypesAre32BitAndStructSizesAreFixed) {
  EXPECT_EQ(sizeof(SCS_LossType), 4u);
  EXPECT_EQ(sizeof(SCS_DistanceType), 4u);
  EXPECT_EQ(sizeof(SCS_LevelSetType), 4u);
  EXPECT_EQ(sizeof(SCS_CompetitionStrategyKind), 4u);
  EXPECT_EQ(sizeof(SCS_CompetitionSeatRule), 4u);
  EXPECT_EQ(sizeof(SCS_CompetitionStepPolicyKind), 4u);
  EXPECT_EQ(sizeof(SCS_CompetitionBoundaryPolicy), 4u);
  EXPECT_EQ(sizeof(SCS_CompetitionObjectiveKind), 4u);
  EXPECT_EQ(sizeof(SCS_CompetitionTerminationReason), 4u);
  EXPECT_EQ(sizeof(SCS_VoterSamplerKind), 4u);
  EXPECT_EQ(sizeof(SCS_TieBreak), 4u);
  EXPECT_EQ(sizeof(SCS_PairwiseResult), 4u);
  EXPECT_EQ(sizeof(SCS_LossConfig), 32u);
  EXPECT_EQ(sizeof(SCS_DistanceConfig), 32u);
  EXPECT_EQ(sizeof(SCS_LevelSet2d), 120u);
  EXPECT_EQ(sizeof(SCS_Yolk2d), 24u);
  EXPECT_EQ(sizeof(SCS_VoronoiCellsHeap), 32u);
  EXPECT_EQ(sizeof(SCS_CompetitionStepConfig), 40u);
  EXPECT_EQ(sizeof(SCS_CompetitionTerminationConfig), 48u);
  EXPECT_EQ(sizeof(SCS_CompetitionEngineConfig), 112u);
  EXPECT_EQ(sizeof(SCS_VoterSamplerConfig), 24u);
}

// ---------------------------------------------------------------------------
// F14: competition entry points and the 1D winset check their inputs
// (review findings S03a-006, S03c-001, S03c-002, S03c-005, S03c-009,
// S04e-004, S04e-005, S04f-013)
// ---------------------------------------------------------------------------

namespace {

const double f14_nan = std::numeric_limits<double>::quiet_NaN();
const double f14_inf = std::numeric_limits<double>::infinity();
const double f14_bad[] = {f14_nan, f14_inf, -f14_inf};

SCS_DistanceConfig f14_dist() {
  static double weights[2] = {1.0, 1.0};
  SCS_DistanceConfig dc{};
  dc.distance_type = SCS_DIST_EUCLIDEAN;
  dc.order_p = 2.0;
  dc.salience_weights = weights;
  dc.n_weights = 2;
  return dc;
}

// Valid settings in which every step and stopping value is in use, so that
// each one is checked: random-uniform steps, and all three stopping rules on.
SCS_CompetitionEngineConfig f14_engine() {
  SCS_CompetitionEngineConfig cfg{};
  cfg.seat_count = 1;
  cfg.seat_rule = SCS_COMPETITION_SEAT_RULE_PLURALITY_TOP_K;
  cfg.step_config.kind = SCS_COMPETITION_STEP_RANDOM_UNIFORM;
  cfg.step_config.fixed_step_size = 0.1;
  cfg.step_config.min_step_size = 0.05;
  cfg.step_config.max_step_size = 0.2;
  cfg.step_config.jitter = 0.0;
  cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_REFLECT;
  cfg.objective_kind = SCS_COMPETITION_OBJECTIVE_VOTE_SHARE;
  cfg.max_rounds = 3;
  cfg.termination.stop_on_convergence = 1;
  cfg.termination.position_epsilon = 1e-8;
  cfg.termination.stop_on_cycle = 1;
  cfg.termination.cycle_memory = 4;
  cfg.termination.signature_resolution = 1e-6;
  cfg.termination.stop_on_no_improvement = 1;
  cfg.termination.no_improvement_window = 2;
  cfg.termination.objective_epsilon = 1e-8;
  return cfg;
}

struct F14Inputs {
  double pos[4] = {0.0, 0.1, 1.9, 1.9};
  double head[4] = {1.0, 0.0, 0.0, 1.0};
  double voters[8] = {0.0, 0.0, 1.0, 1.0, 2.0, 0.0, 0.5, 1.5};
  int kinds[2] = {SCS_COMPETITION_STRATEGY_HUNTER,
                  SCS_COMPETITION_STRATEGY_STICKER};
  SCS_CompetitionEngineConfig cfg = f14_engine();
};

// Runs the single run and the experiment with the same inputs. Both must be
// refused, and both messages must contain `needle`.
void f14_expect_both_refused(const F14Inputs& in, const char* needle) {
  SCS_DistanceConfig dc = f14_dist();
  char err[512] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(11, err, 512);
  ASSERT_NE(mgr, nullptr) << err;
  err[0] = '\0';
  SCS_CompetitionTrace* t =
      scs_competition_run(in.pos, in.head, in.kinds, 2, in.voters, 4, 2, &dc,
                          &in.cfg, mgr, err, 512);
  EXPECT_EQ(t, nullptr);
  EXPECT_NE(std::string(err).find(needle), std::string::npos) << err;
  if (t) scs_competition_trace_destroy(t);
  char err2[512] = {};
  SCS_CompetitionExperiment* e =
      scs_competition_run_experiment(in.pos, in.head, in.kinds, 2, in.voters, 4,
                                     2, &dc, &in.cfg, 11, 2, err2, 512);
  EXPECT_EQ(e, nullptr);
  EXPECT_NE(std::string(err2).find(needle), std::string::npos) << err2;
  if (e) scs_competition_experiment_destroy(e);
  scs_stream_manager_destroy(mgr);
}

}  // namespace

TEST(CApi_CompetitionInputs, TheBaseInputsAreValid) {
  // If this fails, the tests below would pass for the wrong reason.
  F14Inputs in;
  SCS_DistanceConfig dc = f14_dist();
  char err[512] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(11, err, 512);
  ASSERT_NE(mgr, nullptr) << err;
  SCS_CompetitionTrace* t =
      scs_competition_run(in.pos, in.head, in.kinds, 2, in.voters, 4, 2, &dc,
                          &in.cfg, mgr, err, 512);
  ASSERT_NE(t, nullptr) << err;
  scs_competition_trace_destroy(t);
  SCS_CompetitionExperiment* e =
      scs_competition_run_experiment(in.pos, in.head, in.kinds, 2, in.voters, 4,
                                     2, &dc, &in.cfg, 11, 2, err, 512);
  ASSERT_NE(e, nullptr) << err;
  scs_competition_experiment_destroy(e);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_CompetitionInputs, NonFinitePositionsHeadingsAndVotersAreRefused) {
  for (double bad : f14_bad) {
    SCOPED_TRACE(bad);
    for (int i = 0; i < 4; ++i) {
      F14Inputs in;
      in.pos[i] = bad;
      f14_expect_both_refused(in, ("competitor_positions: non-finite value at "
                                   "index " +
                                   std::to_string(i))
                                      .c_str());
      F14Inputs in2;
      in2.head[i] = bad;
      f14_expect_both_refused(in2, ("competitor_headings: non-finite value at "
                                    "index " +
                                    std::to_string(i))
                                       .c_str());
    }
    for (int i = 0; i < 8; ++i) {
      F14Inputs in;
      in.voters[i] = bad;
      f14_expect_both_refused(
          in, ("voter_ideals: non-finite value at index " + std::to_string(i))
                  .c_str());
    }
  }
}

TEST(CApi_CompetitionInputs, NonFiniteInputIsRefusedEvenWithZeroRounds) {
  // Before F14 the experiment returned a handle that held the NaN.
  F14Inputs in;
  in.cfg.max_rounds = 0;
  in.pos[0] = f14_nan;
  f14_expect_both_refused(in, "competitor_positions");
}

TEST(CApi_CompetitionInputs, NonFiniteStepAndStoppingValuesAreRefused) {
  struct Field {
    const char* name;
    std::function<void(SCS_CompetitionEngineConfig&, double)> set;
  };
  const Field fields[] = {
    {"min_step_size", [](SCS_CompetitionEngineConfig& c,
                         double v) { c.step_config.min_step_size = v; }},
    {"max_step_size", [](SCS_CompetitionEngineConfig& c,
                         double v) { c.step_config.max_step_size = v; }},
    {"position_epsilon", [](SCS_CompetitionEngineConfig& c,
                            double v) { c.termination.position_epsilon = v; }},
    {"signature_resolution",
     [](SCS_CompetitionEngineConfig& c, double v) {
       c.termination.signature_resolution = v;
     }},
    {"objective_epsilon",
     [](SCS_CompetitionEngineConfig& c, double v) {
       c.termination.objective_epsilon = v;
     }},
  };
  for (const Field& f : fields) {
    for (double bad : f14_bad) {
      SCOPED_TRACE(std::string(f.name) + " = " + std::to_string(bad));
      F14Inputs in;
      f.set(in.cfg, bad);
      f14_expect_both_refused(in, f.name);
    }
  }
  // The values that only one step rule uses, under that rule. The core
  // checks the step values the selected rule uses (fix package F07); a value
  // the rule does not use is never read.
  for (double bad : f14_bad) {
    SCOPED_TRACE(bad);
    F14Inputs fixed;
    fixed.cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
    fixed.cfg.step_config.fixed_step_size = bad;
    f14_expect_both_refused(fixed, "fixed_step_size");
    F14Inputs jit;
    jit.cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
    jit.cfg.step_config.jitter = bad;
    f14_expect_both_refused(jit, "jitter");
  }
}

TEST(CApi_CompetitionInputs, InfiniteStepWithReflectIsAnErrorNotAHang) {
  // Review finding S03c-002: this ran forever before F07 fixed the core. A
  // regression would hang this test, which the test runner's timeout reports.
  for (double step : {f14_inf, 1e300}) {
    SCOPED_TRACE(step);
    F14Inputs in;
    in.cfg.step_config.kind = SCS_COMPETITION_STEP_FIXED;
    in.cfg.step_config.fixed_step_size = step;
    in.cfg.boundary_policy = SCS_COMPETITION_BOUNDARY_REFLECT;
    SCS_DistanceConfig dc = f14_dist();
    char err[512] = {};
    SCS_StreamManager* mgr = scs_stream_manager_create(11, err, 512);
    ASSERT_NE(mgr, nullptr) << err;
    SCS_CompetitionTrace* t =
        scs_competition_run(in.pos, in.head, in.kinds, 2, in.voters, 4, 2, &dc,
                            &in.cfg, mgr, err, 512);
    if (std::isinf(step)) {
      EXPECT_EQ(t, nullptr);
      EXPECT_NE(std::string(err).find("fixed_step_size"), std::string::npos)
          << err;
    }
    // A huge finite step is allowed; the run must simply end.
    if (t) scs_competition_trace_destroy(t);
    scs_stream_manager_destroy(mgr);
  }
}

TEST(CApi_CompetitionInputs, EveryTraceAccessorChecksItsBuffer) {
  // Review finding S03c-005: strategy_kinds wrote through a null buffer and
  // gave INVALID_ARGUMENT for a short one. All accessors must agree: a null
  // buffer is INVALID_ARGUMENT, a short buffer is BUFFER_TOO_SMALL.
  F14Inputs in;
  SCS_DistanceConfig dc = f14_dist();
  char err[512] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(11, err, 512);
  ASSERT_NE(mgr, nullptr) << err;
  SCS_CompetitionTrace* t =
      scs_competition_run(in.pos, in.head, in.kinds, 2, in.voters, 4, 2, &dc,
                          &in.cfg, mgr, err, 512);
  ASSERT_NE(t, nullptr) << err;

  struct Accessor {
    const char* name;
    int full_len;
    std::function<int(void* buf, int len, char* e)> call;
  };
  const Accessor accessors[] = {
    {"round_positions", 4,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_round_positions(
           t, 0, static_cast<double*>(b), n, e, 512);
     }},
    {"final_positions", 4,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_final_positions(t, static_cast<double*>(b),
                                                    n, e, 512);
     }},
    {"round_vote_shares", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_round_vote_shares(
           t, 0, static_cast<double*>(b), n, e, 512);
     }},
    {"round_seat_shares", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_round_seat_shares(
           t, 0, static_cast<double*>(b), n, e, 512);
     }},
    {"round_vote_totals", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_round_vote_totals(
           t, 0, static_cast<int*>(b), n, e, 512);
     }},
    {"round_seat_totals", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_round_seat_totals(
           t, 0, static_cast<int*>(b), n, e, 512);
     }},
    {"final_vote_shares", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_final_vote_shares(
           t, static_cast<double*>(b), n, e, 512);
     }},
    {"final_seat_shares", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_final_seat_shares(
           t, static_cast<double*>(b), n, e, 512);
     }},
    {"strategy_kinds", 2,
     [t](void* b, int n, char* e) {
       return scs_competition_trace_strategy_kinds(t, static_cast<int*>(b), n,
                                                   e, 512);
     }},
  };
  for (const Accessor& a : accessors) {
    SCOPED_TRACE(a.name);
    double storage[8] = {};
    EXPECT_EQ(a.call(nullptr, a.full_len, err), SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("null"), std::string::npos) << err;
    EXPECT_EQ(a.call(storage, a.full_len - 1, err), SCS_ERROR_BUFFER_TOO_SMALL);
    EXPECT_EQ(a.call(storage, 0, err), SCS_ERROR_BUFFER_TOO_SMALL);
    EXPECT_EQ(a.call(storage, a.full_len, err), SCS_OK) << err;
  }
  int kinds[2] = {-1, -1};
  ASSERT_EQ(scs_competition_trace_strategy_kinds(t, kinds, 2, err, 512), SCS_OK)
      << err;
  EXPECT_EQ(kinds[0], SCS_COMPETITION_STRATEGY_HUNTER);
  EXPECT_EQ(kinds[1], SCS_COMPETITION_STRATEGY_STICKER);
  scs_competition_trace_destroy(t);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_CompetitionInputs, EveryStrategyKindKeepsItsNumber) {
  // The numbers handed out must be the numbers handed in, for all five
  // kinds; the C++ enum order is not part of the C API.
  const int all[5] = {
    SCS_COMPETITION_STRATEGY_STICKER, SCS_COMPETITION_STRATEGY_HUNTER,
    SCS_COMPETITION_STRATEGY_AGGREGATOR, SCS_COMPETITION_STRATEGY_PREDATOR,
    SCS_COMPETITION_STRATEGY_HUNTER_STICKER};
  double pos[10] = {0.0, 0.1, 1.9, 1.9, 0.5, 0.5, 1.0, 0.2, 0.3, 1.2};
  double voters[8] = {0.0, 0.0, 1.0, 1.0, 2.0, 0.0, 0.5, 1.5};
  SCS_CompetitionEngineConfig cfg = f14_engine();
  cfg.max_rounds = 1;
  SCS_DistanceConfig dc = f14_dist();
  char err[512] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(11, err, 512);
  ASSERT_NE(mgr, nullptr) << err;
  SCS_CompetitionTrace* t = scs_competition_run(pos, nullptr, all, 5, voters, 4,
                                                2, &dc, &cfg, mgr, err, 512);
  ASSERT_NE(t, nullptr) << err;
  int kinds[5] = {-1, -1, -1, -1, -1};
  ASSERT_EQ(scs_competition_trace_strategy_kinds(t, kinds, 5, err, 512), SCS_OK)
      << err;
  for (int i = 0; i < 5; ++i) EXPECT_EQ(kinds[i], all[i]) << i;
  scs_competition_trace_destroy(t);
  scs_stream_manager_destroy(mgr);
}

TEST(CApi_WinsetInterval1d, NonFiniteVotersAndSeatAreRefused) {
  // Review finding S03a-006: a NaN voter was ignored and a NaN seat came
  // back as NaN, NaN, which also means "empty winset".
  for (double bad : f14_bad) {
    SCOPED_TRACE(bad);
    for (int i = 0; i < 3; ++i) {
      double voters[3] = {0.0, 2.0, 3.0};
      voters[i] = bad;
      double lo = 7.0, hi = 7.0;
      char err[256] = {};
      EXPECT_EQ(scs_winset_interval_1d(voters, 3, 1.0, &lo, &hi, err, 256),
                SCS_ERROR_INVALID_ARGUMENT);
      EXPECT_NE(std::string(err).find("voter_x: non-finite value at index " +
                                      std::to_string(i)),
                std::string::npos)
          << err;
      EXPECT_EQ(lo, 7.0);
      EXPECT_EQ(hi, 7.0);
    }
    const double voters[3] = {0.0, 2.0, 3.0};
    double lo = 7.0, hi = 7.0;
    char err[256] = {};
    EXPECT_EQ(scs_winset_interval_1d(voters, 3, bad, &lo, &hi, err, 256),
              SCS_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(std::string(err).find("seat_x must be a finite number"),
              std::string::npos)
        << err;
  }
  // Finite input is unchanged, and an empty winset is still NaN, NaN.
  const double voters[3] = {0.0, 2.0, 3.0};
  double lo = 7.0, hi = 7.0;
  char err[256] = {};
  ASSERT_EQ(scs_winset_interval_1d(voters, 3, 1.0, &lo, &hi, err, 256), SCS_OK)
      << err;
  EXPECT_DOUBLE_EQ(lo, 1.0);
  EXPECT_DOUBLE_EQ(hi, 3.0);
  ASSERT_EQ(scs_winset_interval_1d(voters, 3, 2.0, &lo, &hi, err, 256), SCS_OK)
      << err;
  EXPECT_TRUE(std::isnan(lo));
  EXPECT_TRUE(std::isnan(hi));
}

// Review finding S04f-013: these checks already worked but no test guarded
// them. Every coordinate of every listed function is set to NaN, +Inf and
// -Inf in turn.
TEST(CApi_NonFiniteInput, EveryCoordinateOfTheMajorityFunctionsIsChecked) {
  SCS_DistanceConfig dc = f14_dist();
  using Call =
      std::function<bool(const double* alts, const double* voters, char* err)>;
  static int iout[16];
  static double dout[64];
  const auto rc_bad = [](int rc) { return rc == SCS_ERROR_INVALID_ARGUMENT; };
  struct Fn {
    const char* name;
    bool uses_alts;
    Call call;
  };
  const Fn fns[] = {
    {"scs_copeland_scores_2d", true,
     [&](const double* a, const double* v, char* e) {
       return rc_bad(
           scs_copeland_scores_2d(a, 3, v, 3, &dc, -1, iout, 16, e, 256));
     }},
    {"scs_copeland_winner_2d", true,
     [&](const double* a, const double* v, char* e) {
       int w = 0;
       return rc_bad(scs_copeland_winner_2d(a, 3, v, 3, &dc, -1, &w, e, 256));
     }},
    {"scs_has_condorcet_winner_2d", true,
     [&](const double* a, const double* v, char* e) {
       int f = 0;
       return rc_bad(
           scs_has_condorcet_winner_2d(a, 3, v, 3, &dc, -1, &f, e, 256));
     }},
    {"scs_condorcet_winner_2d", true,
     [&](const double* a, const double* v, char* e) {
       int f = 0, w = 0;
       return rc_bad(
           scs_condorcet_winner_2d(a, 3, v, 3, &dc, -1, &f, &w, e, 256));
     }},
    {"scs_uncovered_set_2d", true,
     [&](const double* a, const double* v, char* e) {
       int n = 0;
       return rc_bad(
           scs_uncovered_set_2d(a, 3, v, 3, &dc, -1, iout, 16, &n, e, 256));
     }},
    {"scs_approval_scores_spatial", true,
     [&](const double* a, const double* v, char* e) {
       return rc_bad(
           scs_approval_scores_spatial(a, 3, v, 3, 1.0, &dc, iout, 16, e, 256));
     }},
    {"scs_approval_all_winners_spatial", true,
     [&](const double* a, const double* v, char* e) {
       int n = 0;
       return rc_bad(scs_approval_all_winners_spatial(a, 3, v, 3, 1.0, &dc,
                                                      iout, 16, &n, e, 256));
     }},
    {"scs_profile_build_spatial", true,
     [&](const double* a, const double* v, char* e) {
       SCS_Profile* p = scs_profile_build_spatial(a, 3, v, 3, &dc, e, 256);
       if (p) scs_profile_destroy(p);
       return p == nullptr;
     }},
    {"scs_core_2d", false,
     [&](const double*, const double* v, char* e) {
       int f = 0;
       double x = 0, y = 0;
       return rc_bad(scs_core_2d(v, 3, &dc, -1, &f, &x, &y, e, 256));
     }},
    {"scs_yolk_2d", false,
     [&](const double*, const double* v, char* e) {
       SCS_Yolk2d y{};
       return rc_bad(scs_yolk_2d(v, 3, &dc, -1, &y, e, 256));
     }},
    {"scs_uncovered_set_boundary_2d", false,
     [&](const double*, const double* v, char* e) {
       int n = 0;
       return rc_bad(scs_uncovered_set_boundary_2d(v, 3, &dc, 5, -1, dout, 32,
                                                   &n, e, 256));
     }},
  };
  for (const Fn& fn : fns) {
    for (double bad : f14_bad) {
      for (int i = 0; i < 6; ++i) {
        SCOPED_TRACE(std::string(fn.name) + " value " + std::to_string(bad) +
                     " at " + std::to_string(i));
        double alts[6] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0};
        double voters[6] = {0.2, 0.1, 0.9, 0.3, 0.4, 0.8};
        char err[256] = {};
        voters[i] = bad;
        EXPECT_TRUE(fn.call(alts, voters, err)) << "accepted; " << err;
        EXPECT_NE(std::string(err).find("voter_ideals_xy: non-finite value "
                                        "at index " +
                                        std::to_string(i)),
                  std::string::npos)
            << err;
        if (!fn.uses_alts) continue;
        voters[i] = 0.5;
        alts[i] = bad;
        err[0] = '\0';
        EXPECT_TRUE(fn.call(alts, voters, err)) << "accepted; " << err;
        EXPECT_NE(std::string(err).find("alt_xy: non-finite value at index " +
                                        std::to_string(i)),
                  std::string::npos)
            << err;
      }
    }
  }
}

TEST(CApi_NonFiniteInput, GeneratorRangesAndSamplerValuesAreChecked) {
  SCS_DistanceConfig dc = f14_dist();
  char err[256] = {};
  SCS_StreamManager* mgr = scs_stream_manager_create(7, err, 256);
  ASSERT_NE(mgr, nullptr) << err;
  const char* names[1] = {"s"};
  ASSERT_EQ(scs_register_streams(mgr, names, 1, err, 256), SCS_OK) << err;
  for (double bad : f14_bad) {
    SCOPED_TRACE(bad);
    EXPECT_EQ(
        scs_profile_uniform_spatial(3, 3, 2, bad, 1.0, &dc, mgr, "s", err, 256),
        nullptr);
    EXPECT_EQ(scs_profile_uniform_spatial(3, 3, 2, -1.0, bad, &dc, mgr, "s",
                                          err, 256),
              nullptr);
    EXPECT_EQ(scs_profile_gaussian_spatial(3, 3, 2, bad, 1.0, &dc, mgr, "s",
                                           err, 256),
              nullptr);
    EXPECT_EQ(scs_profile_gaussian_spatial(3, 3, 2, 0.0, bad, &dc, mgr, "s",
                                           err, 256),
              nullptr);
    double out[4];
    SCS_VoterSamplerConfig c1{SCS_VOTER_SAMPLER_UNIFORM, bad, 1.0};
    EXPECT_NE(scs_draw_voters(2, 2, &c1, mgr, "s", out, 4, err, 256), SCS_OK);
    SCS_VoterSamplerConfig c2{SCS_VOTER_SAMPLER_GAUSSIAN, 0.0, bad};
    EXPECT_NE(scs_draw_voters(2, 2, &c2, mgr, "s", out, 4, err, 256), SCS_OK);
  }
  scs_stream_manager_destroy(mgr);
}
