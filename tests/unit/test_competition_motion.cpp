// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <socialchoicelab/competition/adaptation.h>
#include <socialchoicelab/competition/boundary_policy.h>
#include <socialchoicelab/competition/competition_types.h>
#include <socialchoicelab/competition/motion.h>
#include <socialchoicelab/competition/step_policy.h>
#include <socialchoicelab/core/rng/stream_manager.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using socialchoicelab::competition::advance_competitor;
using socialchoicelab::competition::advance_competitor_state;
using socialchoicelab::competition::apply_boundary_policy;
using socialchoicelab::competition::BoundaryPolicyKind;
using socialchoicelab::competition::CompetitionBounds;
using socialchoicelab::competition::CompetitionObjectiveKind;
using socialchoicelab::competition::CompetitorRoundMetrics;
using socialchoicelab::competition::CompetitorState;
using socialchoicelab::competition::CompetitorStrategyKind;
using socialchoicelab::competition::kMotionStepSizesStreamName;
using socialchoicelab::competition::resolve_step_size;
using socialchoicelab::competition::StepPolicyConfig;
using socialchoicelab::competition::StepPolicyKind;
using socialchoicelab::competition::StrategyDecision;
using socialchoicelab::competition::validate_step_policy;
using socialchoicelab::core::rng::StreamManager;
using socialchoicelab::core::types::PointNd;

namespace {

PointNd point(std::initializer_list<double> values) {
  PointNd p(static_cast<int>(values.size()));
  int i = 0;
  for (double value : values) {
    p[i++] = value;
  }
  return p;
}

CompetitorState competitor(PointNd position, PointNd heading = point({0.0})) {
  CompetitorState state;
  state.id = 0;
  state.strategy_kind = CompetitorStrategyKind::kHunter;
  state.position = std::move(position);
  state.heading = std::move(heading);
  return state;
}

CompetitorRoundMetrics metrics(double vote_share) {
  CompetitorRoundMetrics result;
  result.vote_share = vote_share;
  return result;
}

}  // namespace

TEST(CompetitionMotion, FixedStepMovesAlongHeadingInOneDimension) {
  const CompetitionBounds bounds{point({-5.0}), point({5.0})};
  const CompetitorState state = competitor(point({0.0}), point({1.0}));
  const StrategyDecision decision{point({1.0})};
  const StepPolicyConfig policy{StepPolicyKind::kFixed, 1.5};

  const auto motion = advance_competitor(
      state, decision, bounds, policy, BoundaryPolicyKind::kProjectToBox,
      CompetitionObjectiveKind::kVoteShare, nullptr);

  EXPECT_DOUBLE_EQ(motion.next_position[0], 1.5);
  EXPECT_DOUBLE_EQ(motion.applied_step_size, 1.5);
}

TEST(CompetitionMotion, RandomUniformStepIsSeededAndReproducible) {
  CompetitorState state = competitor(point({0.0, 0.0}), point({1.0, 0.0}));
  const StepPolicyConfig policy{StepPolicyKind::kRandomUniform, 0.0, 0.25,
                                0.75};
  StreamManager streams_a(2026);
  StreamManager streams_b(2026);
  streams_a.register_streams({kMotionStepSizesStreamName});
  streams_b.register_streams({kMotionStepSizesStreamName});

  const double step_a = resolve_step_size(
      state, policy, CompetitionObjectiveKind::kVoteShare, &streams_a);
  const double step_b = resolve_step_size(
      state, policy, CompetitionObjectiveKind::kVoteShare, &streams_b);

  EXPECT_DOUBLE_EQ(step_a, step_b);
  EXPECT_GE(step_a, 0.25);
  EXPECT_LE(step_a, 0.75);
}

TEST(CompetitionMotion, ProportionalStepUsesObjectiveDelta) {
  CompetitorState state = competitor(point({0.0}), point({1.0}));
  state.previous_round_metrics = metrics(0.2);
  state.current_round_metrics = metrics(0.5);
  const StepPolicyConfig policy{StepPolicyKind::kShareDeltaProportional, 0.0,
                                0.0, 0.0, 2.0};

  const double step = resolve_step_size(
      state, policy, CompetitionObjectiveKind::kVoteShare, nullptr);
  EXPECT_DOUBLE_EQ(step, 0.6);
}

// On round 1, a competitor has no previous_round_metrics, so the objective
// delta is undefined (treated as zero). kShareDeltaProportional must return
// step size 0, leaving the competitor stationary. This prevents a spurious
// large first step if the implementation were to subtract from an uninitialised
// value or treat the absence of history as a large improvement.
TEST(CompetitionMotion, ProportionalStepIsZeroOnFirstRound) {
  // No previous_round_metrics set — simulates the state at round 1.
  CompetitorState state = competitor(point({0.0}), point({1.0}));
  state.current_round_metrics = metrics(0.5);
  const StepPolicyConfig policy{StepPolicyKind::kShareDeltaProportional, 0.0,
                                0.0, 0.0, 2.0};

  const double step = resolve_step_size(
      state, policy, CompetitionObjectiveKind::kVoteShare, nullptr);
  EXPECT_DOUBLE_EQ(step, 0.0);
}

TEST(CompetitionMotion, ProjectToBoxClampsOutOfBoundsMove) {
  const CompetitionBounds bounds{point({-1.0}), point({1.0})};
  const auto bounded = apply_boundary_policy(point({0.5}), point({2.5}), bounds,
                                             BoundaryPolicyKind::kProjectToBox);
  EXPECT_DOUBLE_EQ(bounded[0], 1.0);
}

TEST(CompetitionMotion, StayPutRejectsOutOfBoundsMove) {
  const CompetitionBounds bounds{point({-1.0}), point({1.0})};
  const auto bounded = apply_boundary_policy(point({0.5}), point({2.5}), bounds,
                                             BoundaryPolicyKind::kStayPut);
  EXPECT_DOUBLE_EQ(bounded[0], 0.5);
}

TEST(CompetitionMotion, ReflectBouncesBackIntoBounds) {
  const CompetitionBounds bounds{point({-1.0}), point({1.0})};
  const auto bounded = apply_boundary_policy(point({0.5}), point({2.5}), bounds,
                                             BoundaryPolicyKind::kReflect);
  EXPECT_DOUBLE_EQ(bounded[0], -0.5);
}

TEST(CompetitionMotion, AdvanceCompetitorStateNormalizesHeading) {
  const CompetitionBounds bounds{point({-5.0, -5.0}), point({5.0, 5.0})};
  const CompetitorState state =
      competitor(point({0.0, 0.0}), point({0.0, 0.0}));
  const StrategyDecision decision{point({3.0, 4.0})};
  const StepPolicyConfig policy{StepPolicyKind::kFixed, 2.0};

  const auto updated = advance_competitor_state(
      state, decision, bounds, policy, BoundaryPolicyKind::kProjectToBox,
      CompetitionObjectiveKind::kVoteShare, nullptr);

  EXPECT_NEAR(updated.heading[0], 0.6, 1e-12);
  EXPECT_NEAR(updated.heading[1], 0.8, 1e-12);
  EXPECT_NEAR(updated.position[0], 1.2, 1e-12);
  EXPECT_NEAR(updated.position[1], 1.6, 1e-12);
  EXPECT_DOUBLE_EQ(updated.current_step_size, 2.0);
}

// ---------------------------------------------------------------------------
// Reflect boundary (review findings S02d-003, S04d-010)
//
// Expected values are worked out by following the bounces by hand in the box
// [-1, 1] (width 2, so the path repeats every 4 units of travel).
// ---------------------------------------------------------------------------

namespace {

double reflect_1d(double current, double proposed) {
  const CompetitionBounds bounds{point({-1.0}), point({1.0})};
  return apply_boundary_policy(point({current}), point({proposed}), bounds,
                               BoundaryPolicyKind::kReflect)[0];
}

// The plain one-bounce-at-a-time rule, usable only for small moves. It is the
// definition the closed form must agree with.
double reflect_by_bouncing(double value, double lower, double upper) {
  while (value < lower || value > upper) {
    if (value < lower) value = lower + (lower - value);
    if (value > upper) value = upper - (value - upper);
  }
  return value;
}

}  // namespace

TEST(CompetitionMotion, ReflectLeavesInsideMoveUnchanged) {
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, 0.25), 0.25);
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, 1.0), 1.0);
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, -1.0), -1.0);
}

TEST(CompetitionMotion, ReflectBouncesOffLowerBound) {
  // -2.5 is 1.5 past the lower wall at -1, so it comes back to -1 + 1.5.
  EXPECT_DOUBLE_EQ(reflect_1d(-0.5, -2.5), 0.5);
}

TEST(CompetitionMotion, ReflectHandlesSeveralBounces) {
  // From 0.5 to 4.5: bounce at 1 gives -2.5, bounce at -1 gives 0.5. A move
  // of exactly twice the width returns to the start.
  EXPECT_DOUBLE_EQ(reflect_1d(0.5, 4.5), 0.5);
  // 3.5 -> bounce at 1 -> -1.5 -> bounce at -1 -> -0.5.
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, 3.5), -0.5);
  // -7.25 -> 5.25 -> -3.25 -> 1.25 -> 0.75.
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, -7.25), 0.75);
}

TEST(CompetitionMotion, ReflectClosedFormAgreesWithBouncing) {
  const double lower = -0.3;
  const double upper = 1.9;
  const CompetitionBounds bounds{point({lower}), point({upper})};
  for (int i = -400; i <= 400; ++i) {
    const double proposed = 0.137 * i;
    const double got =
        apply_boundary_policy(point({0.0}), point({proposed}), bounds,
                              BoundaryPolicyKind::kReflect)[0];
    EXPECT_NEAR(got, reflect_by_bouncing(proposed, lower, upper), 1e-9)
        << "proposed = " << proposed;
    EXPECT_GE(got, lower);
    EXPECT_LE(got, upper);
  }
}

// These moves took 3 ms, 1.6 s and for ever with the one-bounce-at-a-time
// loop. A move of 1e6 or 1e9 from 0 is a whole number of periods (4), so the
// competitor ends where it started.
TEST(CompetitionMotion, ReflectHugeMovesReturnAtOnceInsideTheBox) {
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, 1e6), 0.0);
  EXPECT_DOUBLE_EQ(reflect_1d(0.0, 1e9), 0.0);
  for (const double proposed :
       {1e17, -1e17, 1e300, -1e300, std::numeric_limits<double>::max()}) {
    const double got = reflect_1d(0.0, proposed);
    EXPECT_GE(got, -1.0) << proposed;
    EXPECT_LE(got, 1.0) << proposed;
  }
}

TEST(CompetitionMotion, ReflectRejectsNonFinitePosition) {
  for (const double bad : {std::numeric_limits<double>::infinity(),
                           -std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
    EXPECT_THROW((void)reflect_1d(0.0, bad), std::invalid_argument);
  }
}

TEST(CompetitionMotion, ReflectWorksPerDimension) {
  const CompetitionBounds bounds{point({-1.0, 0.0}), point({1.0, 10.0})};
  const auto bounded =
      apply_boundary_policy(point({0.0, 5.0}), point({1.5, -2.0}), bounds,
                            BoundaryPolicyKind::kReflect);
  EXPECT_DOUBLE_EQ(bounded[0], 0.5);
  EXPECT_DOUBLE_EQ(bounded[1], 2.0);
}

// ---------------------------------------------------------------------------
// Direct move to a target (used by the Aggregator)
// ---------------------------------------------------------------------------

TEST(CompetitionMotion, TargetPositionMovesTheWholeWayAndIgnoresStepPolicy) {
  const CompetitionBounds bounds{point({-5.0, -5.0}), point({5.0, 5.0})};
  const CompetitorState state =
      competitor(point({0.0, 0.0}), point({0.0, 0.0}));
  const StrategyDecision decision{point({0.6, 0.8}), point({3.0, 4.0})};
  const StepPolicyConfig policy{StepPolicyKind::kFixed, 0.1};

  const auto updated = advance_competitor_state(
      state, decision, bounds, policy, BoundaryPolicyKind::kProjectToBox,
      CompetitionObjectiveKind::kVoteShare, nullptr);

  EXPECT_DOUBLE_EQ(updated.position[0], 3.0);
  EXPECT_DOUBLE_EQ(updated.position[1], 4.0);
  EXPECT_NEAR(updated.heading[0], 0.6, 1e-12);
  EXPECT_NEAR(updated.heading[1], 0.8, 1e-12);
  EXPECT_DOUBLE_EQ(updated.current_step_size, 5.0);
}

TEST(CompetitionMotion, TargetAtCurrentPositionDoesNotMove) {
  const CompetitionBounds bounds{point({-5.0}), point({5.0})};
  const CompetitorState state = competitor(point({2.0}));
  const StrategyDecision decision{point({0.0}), point({2.0})};
  const StepPolicyConfig policy{StepPolicyKind::kFixed, 1.0};

  const auto updated = advance_competitor_state(
      state, decision, bounds, policy, BoundaryPolicyKind::kProjectToBox,
      CompetitionObjectiveKind::kVoteShare, nullptr);
  EXPECT_DOUBLE_EQ(updated.position[0], 2.0);
  EXPECT_DOUBLE_EQ(updated.current_step_size, 0.0);
}

// ---------------------------------------------------------------------------
// Step policy checks (review findings S02d-010, S04d-017)
// ---------------------------------------------------------------------------

namespace {

std::string step_policy_error(const StepPolicyConfig& config) {
  try {
    validate_step_policy(config);
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "";
}

const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();

}  // namespace

TEST(CompetitionMotion, StepPolicyAcceptsValidSettings) {
  StepPolicyConfig fixed{StepPolicyKind::kFixed, 0.0};
  fixed.jitter = 1.0;
  EXPECT_EQ(step_policy_error(fixed), "");

  StepPolicyConfig uniform{StepPolicyKind::kRandomUniform};
  uniform.min_step_size = 0.5;
  uniform.max_step_size = 0.5;
  EXPECT_EQ(step_policy_error(uniform), "");

  StepPolicyConfig proportional{StepPolicyKind::kShareDeltaProportional};
  proportional.proportionality_constant = 2.0;
  EXPECT_EQ(step_policy_error(proportional), "");
}

TEST(CompetitionMotion, StepPolicyRejectsBadFixedStepSize) {
  for (const double bad : {kNaN, kInf, -kInf, -1.0}) {
    StepPolicyConfig config{StepPolicyKind::kFixed, bad};
    const std::string message = step_policy_error(config);
    EXPECT_NE(message.find("fixed_step_size must be a finite number"),
              std::string::npos)
        << "value " << bad << ": " << message;
    EXPECT_NE(message.find("Got "), std::string::npos) << message;
  }
  StepPolicyConfig negative{StepPolicyKind::kFixed, -1.0};
  EXPECT_NE(step_policy_error(negative).find("Got -1."), std::string::npos);
}

TEST(CompetitionMotion, StepPolicyRejectsBadJitter) {
  for (const double bad : {kNaN, kInf, -kInf, -0.1, 1.5}) {
    StepPolicyConfig config{StepPolicyKind::kFixed, 1.0};
    config.jitter = bad;
    const std::string message = step_policy_error(config);
    EXPECT_NE(message.find("jitter must be a number from 0 to 1"),
              std::string::npos)
        << "value " << bad << ": " << message;
  }
  StepPolicyConfig config{StepPolicyKind::kFixed, 1.0};
  config.jitter = 1.5;
  EXPECT_NE(step_policy_error(config).find("Got 1.5."), std::string::npos);
}

TEST(CompetitionMotion, StepPolicyRejectsBadRandomUniformBounds) {
  for (const double bad : {kNaN, kInf, -kInf, -1.0}) {
    StepPolicyConfig low{StepPolicyKind::kRandomUniform};
    low.min_step_size = bad;
    low.max_step_size = 1.0;
    EXPECT_NE(step_policy_error(low).find("min_step_size must be a finite"),
              std::string::npos)
        << "value " << bad << ": " << step_policy_error(low);

    StepPolicyConfig high{StepPolicyKind::kRandomUniform};
    high.min_step_size = 0.0;
    high.max_step_size = bad;
    EXPECT_NE(step_policy_error(high).find("max_step_size must be a finite"),
              std::string::npos)
        << "value " << bad << ": " << step_policy_error(high);
  }

  StepPolicyConfig swapped{StepPolicyKind::kRandomUniform};
  swapped.min_step_size = 2.0;
  swapped.max_step_size = 1.0;
  const std::string message = step_policy_error(swapped);
  EXPECT_NE(message.find("min_step_size = 2"), std::string::npos) << message;
  EXPECT_NE(message.find("max_step_size = 1"), std::string::npos) << message;
}

TEST(CompetitionMotion, StepPolicyRejectsBadProportionalityConstant) {
  for (const double bad : {kNaN, kInf, -kInf, -1.0}) {
    StepPolicyConfig config{StepPolicyKind::kShareDeltaProportional};
    config.proportionality_constant = bad;
    EXPECT_NE(step_policy_error(config).find(
                  "proportionality_constant must be a finite number"),
              std::string::npos)
        << "value " << bad << ": " << step_policy_error(config);
  }
}
