// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <socialchoicelab/competition/engine.h>
#include <socialchoicelab/competition/termination.h>

#include <limits>
#include <locale>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using socialchoicelab::competition::BoundaryPolicyKind;
using socialchoicelab::competition::CompetitionBounds;
using socialchoicelab::competition::CompetitionEngineConfig;
using socialchoicelab::competition::CompetitionObjectiveKind;
using socialchoicelab::competition::CompetitorState;
using socialchoicelab::competition::CompetitorStrategyKind;
using socialchoicelab::competition::ElectionFeedbackConfig;
using socialchoicelab::competition::has_converged_by_position;
using socialchoicelab::competition::max_position_delta;
using socialchoicelab::competition::round_has_any_improvement;
using socialchoicelab::competition::run_fixed_round_competition;
using socialchoicelab::competition::SeatRuleKind;
using socialchoicelab::competition::state_signature;
using socialchoicelab::competition::StepPolicyConfig;
using socialchoicelab::competition::StepPolicyKind;
using socialchoicelab::competition::TerminationConfig;
using socialchoicelab::competition::TerminationReason;
using socialchoicelab::competition::validate_termination_config;
using socialchoicelab::core::types::PointNd;
using socialchoicelab::geometry::DistConfig;

namespace {

PointNd point(std::initializer_list<double> values) {
  PointNd p(static_cast<int>(values.size()));
  int i = 0;
  for (double value : values) {
    p[i++] = value;
  }
  return p;
}

CompetitorState competitor(int id, PointNd position) {
  CompetitorState state;
  state.id = id;
  state.strategy_kind = CompetitorStrategyKind::kSticker;
  state.position = std::move(position);
  state.heading = PointNd::Zero(state.position.size());
  return state;
}

CompetitionEngineConfig base_config() {
  CompetitionEngineConfig config;
  config.bounds = {point({-5.0}), point({5.0})};
  config.election_feedback = ElectionFeedbackConfig{
    DistConfig{socialchoicelab::preference::distance::DistanceType::EUCLIDEAN,
               2.0,
               {1.0}},
    1, SeatRuleKind::kPluralityTopK};
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1.0};
  config.boundary_policy = BoundaryPolicyKind::kProjectToBox;
  config.objective_kind = CompetitionObjectiveKind::kVoteShare;
  config.max_rounds = 5;
  return config;
}

}  // namespace

TEST(CompetitionTermination, PositionConvergenceDetectsZeroMovement) {
  const std::vector<CompetitorState> before = {competitor(0, point({0.0}))};
  const std::vector<CompetitorState> after = {competitor(0, point({0.0}))};
  EXPECT_DOUBLE_EQ(max_position_delta(before, after), 0.0);
  EXPECT_TRUE(has_converged_by_position(before, after, 1e-9));
}

TEST(CompetitionTermination, StateSignatureRoundsDeterministically) {
  const std::vector<CompetitorState> competitors = {
    competitor(0, point({0.0000001})), competitor(1, point({1.4999999}))};
  // Each coordinate is written as a whole number of resolution units:
  // 0.0000001 / 0.001 rounds to 0, and 1.4999999 / 0.001 rounds to 1500.
  const auto signature = state_signature(competitors, 1e-3);
  EXPECT_EQ(signature, "0:0,|1:1500,|");
}

namespace {

std::string signature_of(double x, double resolution) {
  return state_signature({competitor(0, point({x}))}, resolution);
}

}  // namespace

// Review finding S02d-004: the old fingerprint kept 6 significant digits, so
// these pairs collided although they differ by far more than the resolution.
TEST(CompetitionTermination, StateSignatureKeepsResolutionAtLargeMagnitude) {
  EXPECT_NE(signature_of(500.0001, 1e-6), signature_of(500.0004, 1e-6));
  EXPECT_NE(signature_of(10.000000, 1e-6), signature_of(10.000040, 1e-6));
  EXPECT_NE(signature_of(1234.5671, 1e-9), signature_of(1234.5674, 1e-9));
  EXPECT_NE(signature_of(899.9999, 1e-6), signature_of(900.0, 1e-6));
  // 500.0001 is 500000100 units of 1e-6.
  EXPECT_EQ(signature_of(500.0001, 1e-6), "0:500000100,|");
}

TEST(CompetitionTermination, StateSignatureMergesPositionsWithinResolution) {
  EXPECT_EQ(signature_of(500.0001, 1e-3), signature_of(500.0004, 1e-3));
  EXPECT_EQ(signature_of(2.00000001, 1e-6), signature_of(2.0, 1e-6));
}

// A position that rounds to minus zero and one that rounds to plus zero are
// the same state.
TEST(CompetitionTermination, StateSignatureTreatsMinusZeroAsZero) {
  EXPECT_EQ(signature_of(-1e-9, 1e-6), signature_of(1e-9, 1e-6));
  EXPECT_EQ(signature_of(-0.0, 1e-6), signature_of(0.0, 1e-6));
  EXPECT_EQ(signature_of(-1e-9, 1e-6), "0:0,|");
}

TEST(CompetitionTermination, StateSignatureRejectsBadResolution) {
  for (const double bad : {0.0, -1.0, std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()}) {
    EXPECT_THROW((void)signature_of(1.0, bad), std::invalid_argument) << bad;
  }
}

// state_signature must produce locale-independent output regardless of what
// the global locale is set to. Some European locales (e.g. de_DE) use ',' as
// the decimal separator, which would corrupt the signature format and break
// cycle detection. We inject a comma-decimal locale portably via a custom
// numpunct facet — this does not require any system locale to be installed.
TEST(CompetitionTermination, StateSignatureIsLocaleIndependent) {
  struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
  };

  const std::locale comma_locale(std::locale::classic(), new CommaDecimal);
  const std::locale old_locale = std::locale::global(comma_locale);

  const std::vector<CompetitorState> competitors = {
    competitor(0, point({1.5}))};
  const auto signature = state_signature(competitors, 1e-6);

  std::locale::global(old_locale);

  // 1.5 is 1500000 units of 1e-6. The injected locale must not add digit
  // grouping or change any character.
  EXPECT_EQ(signature, "0:1500000,|");
}

TEST(CompetitionTermination, NoImprovementDetectionReadsRoundMetrics) {
  CompetitorState state = competitor(0, point({0.0}));
  state.previous_round_metrics =
      socialchoicelab::competition::CompetitorRoundMetrics{0.5, 0.0, 0, 0};
  state.current_round_metrics =
      socialchoicelab::competition::CompetitorRoundMetrics{0.5, 0.0, 0, 0};

  EXPECT_FALSE(round_has_any_improvement(
      {state}, CompetitionObjectiveKind::kVoteShare, 1e-12));
}

TEST(CompetitionTermination, EngineStopsEarlyOnConvergence) {
  auto config = base_config();
  config.termination.stop_on_convergence = true;
  config.termination.position_epsilon = 1e-12;

  const std::vector<CompetitorState> competitors = {
    competitor(0, point({0.0})), competitor(1, point({3.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({2.9})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  EXPECT_TRUE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason, TerminationReason::kConverged);
  EXPECT_EQ(trace.rounds.size(), 1u);
}

TEST(CompetitionTermination, EngineStopsEarlyOnCycleSignature) {
  auto config = base_config();
  config.termination.stop_on_cycle = true;
  config.termination.cycle_memory = 4;
  config.termination.signature_resolution = 1e-9;

  const std::vector<CompetitorState> competitors = {
    competitor(0, point({0.0})), competitor(1, point({3.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({2.9})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  // Nobody moved: the new state repeats the state one round earlier. That is
  // a resting state, reported as converged, not a cycle (review finding
  // S02d-013).
  EXPECT_TRUE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason, TerminationReason::kConverged);
  EXPECT_EQ(trace.rounds.size(), 1u);
}

namespace {

CompetitorState mover(int id, CompetitorStrategyKind kind, PointNd position,
                      PointNd heading) {
  CompetitorState state = competitor(id, std::move(position));
  state.strategy_kind = kind;
  state.heading = std::move(heading);
  return state;
}

// A lone 1D Hunter always has every vote, so its share never rises and it
// reverses every round after the first: 0, 1, 0, 1, ... A true period-2 cycle.
std::vector<CompetitorState> oscillating_hunter() {
  return {
    mover(0, CompetitorStrategyKind::kHunter, point({0.0}), point({1.0}))};
}

}  // namespace

TEST(CompetitionTermination, EngineDetectsPeriodTwoCycle) {
  auto config = base_config();
  config.max_rounds = 10;
  config.termination.stop_on_cycle = true;
  config.termination.cycle_memory = 4;

  const std::vector<PointNd> voters = {point({0.5})};
  const auto trace = run_fixed_round_competition(config, oscillating_hunter(),
                                                 voters, nullptr);
  // Round 0 moves 0 -> 1, round 1 moves 1 -> 0, which repeats the start.
  EXPECT_TRUE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason, TerminationReason::kCycleDetected);
  EXPECT_EQ(trace.rounds.size(), 2u);
  EXPECT_DOUBLE_EQ(trace.final_competitors[0].position[0], 0.0);
}

// With a memory of one state the engine remembers only the previous round, so
// a period-2 cycle is never seen and the run goes to max_rounds.
TEST(CompetitionTermination, CycleMemoryWindowForgetsOlderStates) {
  auto config = base_config();
  config.max_rounds = 10;
  config.termination.stop_on_cycle = true;
  config.termination.cycle_memory = 1;

  const std::vector<PointNd> voters = {point({0.5})};
  const auto trace = run_fixed_round_competition(config, oscillating_hunter(),
                                                 voters, nullptr);
  EXPECT_FALSE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason, TerminationReason::kMaxRounds);
  EXPECT_EQ(trace.rounds.size(), 10u);
}

// Review finding S02d-004, engine case: a Predator at 900 chases a larger
// Sticker at 400 in steps of 1e-4. Every round is a new state, but the old
// fingerprint could not tell 900 from 899.9999 and stopped after round 0.
TEST(CompetitionTermination, EngineDoesNotStopOnFalseCycleAtLargeMagnitude) {
  auto config = base_config();
  config.bounds = {point({0.0}), point({1000.0})};
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1e-4};
  config.max_rounds = 5;
  config.termination.stop_on_cycle = true;
  config.termination.cycle_memory = 8;
  config.termination.signature_resolution = 1e-6;

  const std::vector<CompetitorState> competitors = {
    mover(0, CompetitorStrategyKind::kSticker, point({400.0}), point({0.0})),
    mover(1, CompetitorStrategyKind::kPredator, point({900.0}), point({0.0}))};
  const std::vector<PointNd> voters = {point({390.0}), point({400.0}),
                                       point({410.0}), point({900.0})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  EXPECT_FALSE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason, TerminationReason::kMaxRounds);
  EXPECT_EQ(trace.rounds.size(), 5u);
  EXPECT_NEAR(trace.final_competitors[1].position[0], 900.0 - 5e-4, 1e-9);
}

// ---------------------------------------------------------------------------
// Stopping-rule checks (review findings S02d-010, S04d-017)
// ---------------------------------------------------------------------------

namespace {

std::string termination_error(const TerminationConfig& config) {
  try {
    validate_termination_config(config);
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "";
}

const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();

}  // namespace

TEST(CompetitionTermination, DefaultTerminationConfigIsValid) {
  EXPECT_EQ(termination_error(TerminationConfig{}), "");
}

TEST(CompetitionTermination, RejectsBadEpsilons) {
  for (const double bad : {kNaN, kInf, -kInf, -1e-9}) {
    TerminationConfig position;
    position.position_epsilon = bad;
    EXPECT_NE(termination_error(position).find(
                  "position_epsilon must be a finite number that is zero or "
                  "greater. Got "),
              std::string::npos)
        << "value " << bad << ": " << termination_error(position);

    TerminationConfig objective;
    objective.objective_epsilon = bad;
    EXPECT_NE(termination_error(objective).find(
                  "objective_epsilon must be a finite number that is zero or "
                  "greater. Got "),
              std::string::npos)
        << "value " << bad << ": " << termination_error(objective);
  }
}

TEST(CompetitionTermination, RejectsBadSignatureResolution) {
  for (const double bad : {kNaN, kInf, -kInf, 0.0, -5.0}) {
    TerminationConfig config;
    config.signature_resolution = bad;
    EXPECT_NE(termination_error(config).find(
                  "signature_resolution must be a finite number greater than "
                  "zero. Got "),
              std::string::npos)
        << "value " << bad << ": " << termination_error(config);
  }
  TerminationConfig config;
  config.signature_resolution = -5.0;
  EXPECT_NE(termination_error(config).find("Got -5."), std::string::npos);
}

TEST(CompetitionTermination, RejectsNegativeWindowAndMemory) {
  TerminationConfig memory;
  memory.cycle_memory = -1;
  EXPECT_NE(termination_error(memory).find(
                "cycle_memory must be zero or greater. Got -1."),
            std::string::npos)
      << termination_error(memory);

  TerminationConfig window;
  window.no_improvement_window = -2;
  EXPECT_NE(termination_error(window).find(
                "no_improvement_window must be zero or greater. Got -2."),
            std::string::npos)
      << termination_error(window);
}

TEST(CompetitionTermination, EngineStopsAfterNoImprovementWindow) {
  auto config = base_config();
  config.termination.stop_on_no_improvement = true;
  config.termination.no_improvement_window = 1;
  config.termination.objective_epsilon = 1e-12;

  const std::vector<CompetitorState> competitors = {
    competitor(0, point({0.0})), competitor(1, point({3.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({2.9})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  EXPECT_TRUE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason, TerminationReason::kNoImprovementWindow);
  EXPECT_EQ(trace.rounds.size(), 2u);
}
