// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <socialchoicelab/competition/engine.h>
#include <socialchoicelab/core/rng/stream_manager.h>

#include <limits>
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
using socialchoicelab::competition::HeadingInitializationMode;
using socialchoicelab::competition::kHunterAdaptationStreamName;
using socialchoicelab::competition::kMotionStepSizesStreamName;
using socialchoicelab::competition::run_competition_round;
using socialchoicelab::competition::run_fixed_round_competition;
using socialchoicelab::competition::SeatRuleKind;
using socialchoicelab::competition::StepPolicyConfig;
using socialchoicelab::competition::StepPolicyKind;
using socialchoicelab::core::rng::StreamManager;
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

CompetitorState competitor(int id, CompetitorStrategyKind kind,
                           PointNd position, PointNd heading = point({0.0})) {
  CompetitorState state;
  state.id = id;
  state.strategy_kind = kind;
  state.position = std::move(position);
  state.heading = std::move(heading);
  return state;
}

CompetitionEngineConfig one_dimensional_engine_config() {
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
  config.max_rounds = 1;
  return config;
}

}  // namespace

TEST(CompetitionEngine, SingleRoundAllStickersKeepPositionsAndGetMetrics) {
  auto config = one_dimensional_engine_config();
  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({3.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({0.2}),
                                       point({2.9})};

  const auto step = run_competition_round(config, competitors, voters, nullptr);

  ASSERT_EQ(step.record.evaluated_competitors.size(), 2u);
  EXPECT_EQ(step.record.feedback.vote_totals, (std::vector<int>{2, 1}));
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], 0.0);
  EXPECT_DOUBLE_EQ(step.next_competitors[1].position[0], 3.0);
  ASSERT_TRUE(
      step.record.evaluated_competitors[0].current_round_metrics.has_value());
  EXPECT_EQ(
      step.record.evaluated_competitors[0].current_round_metrics->vote_total,
      2);
}

TEST(CompetitionEngine, SynchronousAggregatorUsesCurrentRoundSupporters) {
  auto config = one_dimensional_engine_config();
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 0.5};

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kAggregator, point({0.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({4.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({1.0}), point({1.5}),
                                       point({3.9})};

  const auto step = run_competition_round(config, competitors, voters, nullptr);

  // The full election detail belongs to the round being computed; the stored
  // record keeps only the per-competitor results (review finding S02d-009).
  EXPECT_EQ(step.feedback.supporter_indices[0], (std::vector<int>{0, 1, 2}));
  EXPECT_EQ(step.record.feedback.vote_totals, (std::vector<int>{3, 1}));
  EXPECT_EQ(step.record.feedback.seats, (std::vector<int>{1, 0}));
  EXPECT_DOUBLE_EQ(step.record.feedback.vote_shares[0], 0.75);
  EXPECT_DOUBLE_EQ(step.record.feedback.seat_shares[0], 1.0);
  // The Aggregator goes to its supporters' mean, (0.1 + 1.0 + 1.5) / 3, in
  // one move. The step size of 0.5 does not apply to it.
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], (0.1 + 1.0 + 1.5) / 3);
  EXPECT_DOUBLE_EQ(step.next_competitors[1].position[0], 4.0);
}

TEST(CompetitionEngine, FixedRoundTraceCarriesPreviousMetricsForward) {
  auto config = one_dimensional_engine_config();
  config.max_rounds = 2;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({3.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({0.2}),
                                       point({2.9})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);

  ASSERT_EQ(trace.rounds.size(), 2u);
  ASSERT_EQ(trace.final_competitors.size(), 2u);
  ASSERT_TRUE(trace.final_competitors[0].previous_round_metrics.has_value());
  ASSERT_TRUE(trace.final_competitors[0].current_round_metrics.has_value());
  EXPECT_EQ(trace.final_competitors[0].previous_round_metrics->vote_total, 2);
  EXPECT_EQ(trace.final_competitors[0].current_round_metrics->vote_total, 2);
}

TEST(CompetitionEngine, HunterRoundIsReproducibleWithNamedStream) {
  auto config = one_dimensional_engine_config();
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1.0};

  std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kHunter, point({0.0}), point({1.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({3.0}))};
  competitors[0].previous_round_metrics =
      socialchoicelab::competition::CompetitorRoundMetrics{0.6, 0.0, 0, 0};
  competitors[0].current_round_metrics =
      socialchoicelab::competition::CompetitorRoundMetrics{0.2, 0.0, 0, 0};

  const std::vector<PointNd> voters = {point({2.8}), point({2.9}),
                                       point({3.0})};

  StreamManager streams_a(2026);
  StreamManager streams_b(2026);
  streams_a.register_streams(
      {kHunterAdaptationStreamName, kMotionStepSizesStreamName});
  streams_b.register_streams(
      {kHunterAdaptationStreamName, kMotionStepSizesStreamName});

  const auto step_a =
      run_competition_round(config, competitors, voters, &streams_a);
  const auto step_b =
      run_competition_round(config, competitors, voters, &streams_b);

  EXPECT_TRUE(step_a.next_competitors[0].heading.isApprox(
      step_b.next_competitors[0].heading));
  EXPECT_TRUE(step_a.next_competitors[0].position.isApprox(
      step_b.next_competitors[0].position));
}

// --- Inactive competitor tests ---
//
// Inactive competitors are fully excluded from voting and motion. They do not
// appear as alternatives that voters rank, they receive zero metrics, and their
// position is frozen every round. This models a candidate who has dropped out.
// See the design comment on `detail::active_competitor_indices` in engine.h
// for the full rationale.

TEST(CompetitionEngine, InactiveCompetitorIsExcludedFromElectionAndFrozen) {
  auto config = one_dimensional_engine_config();
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1.0};

  // Competitor 0 is inactive. Competitor 1 is an Aggregator at 4.0.
  // Three voters at 0.1, 0.2, 3.9 — all closer to competitor 1 if comp 0
  // is excluded, so comp 1 should get all votes.
  std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kAggregator, point({4.0}))};
  competitors[0].active = false;

  const std::vector<PointNd> voters = {point({0.1}), point({0.2}),
                                       point({3.9})};

  const auto step = run_competition_round(config, competitors, voters, nullptr);

  // Inactive competitor 0: zero metrics in every slot.
  ASSERT_TRUE(
      step.record.evaluated_competitors[0].current_round_metrics.has_value());
  EXPECT_EQ(
      step.record.evaluated_competitors[0].current_round_metrics->vote_total,
      0);
  EXPECT_DOUBLE_EQ(
      step.record.evaluated_competitors[0].current_round_metrics->vote_share,
      0.0);

  // Active competitor 1: all three voters, since comp 0 is excluded.
  ASSERT_TRUE(
      step.record.evaluated_competitors[1].current_round_metrics.has_value());
  EXPECT_EQ(
      step.record.evaluated_competitors[1].current_round_metrics->vote_total,
      3);

  // Inactive competitor 0 must not move.
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], 0.0);

  // The round feedback vote_totals are indexed by total competitor count.
  EXPECT_EQ(step.record.feedback.vote_totals[0], 0);
  EXPECT_EQ(step.record.feedback.vote_totals[1], 3);
}

TEST(CompetitionEngine, AllInactiveCompetitorsIsRejected) {
  auto config = one_dimensional_engine_config();
  std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({3.0}))};
  competitors[0].active = false;
  competitors[1].active = false;

  const std::vector<PointNd> voters = {point({1.0})};

  EXPECT_THROW(
      (void)run_competition_round(config, competitors, voters, nullptr),
      std::invalid_argument);
}

TEST(CompetitionEngine, InactiveCompetitorPositionFrozenAcrossMultipleRounds) {
  auto config = one_dimensional_engine_config();
  config.max_rounds = 5;
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1.0};

  // Competitor 0 inactive at 0.0. Competitor 1 active (Aggregator) at 2.0.
  // Voters near 3.0 — Aggregator will converge toward them.
  std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kAggregator, point({2.0}))};
  competitors[0].active = false;

  const std::vector<PointNd> voters = {point({2.9}), point({3.0}),
                                       point({3.1})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);

  // Inactive competitor must be frozen at 0.0 in every recorded round.
  for (const auto& round : trace.rounds) {
    EXPECT_DOUBLE_EQ(round.evaluated_competitors[0].position[0], 0.0)
        << "Inactive competitor moved in round " << round.round_index;
  }
  EXPECT_DOUBLE_EQ(trace.final_competitors[0].position[0], 0.0);
}

TEST(CompetitionEngine, FixedStepJitterProducesDifferentStepSizesPerRound) {
  auto config = one_dimensional_engine_config();
  config.max_rounds = 10;
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1.0};
  config.step_policy.jitter = 0.2;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kHunter, point({-3.0}),
               point({1.0}))};
  const std::vector<PointNd> voters = {point({0.0}), point({0.5}),
                                       point({1.0})};

  StreamManager sm(42);
  const auto trace =
      run_fixed_round_competition(config, competitors, voters, &sm);

  // With 20% jitter across 10 rounds, the Hunter should NOT land at
  // integer multiples of 1.0.  Collect all distinct positions.
  std::vector<double> positions;
  for (const auto& round : trace.rounds) {
    positions.push_back(round.evaluated_competitors[1].position[0]);
  }
  positions.push_back(trace.final_competitors[1].position[0]);

  // At least two positions should differ by something other than exactly 1.0
  // (a sign that jitter is being applied).
  bool found_non_integer_step = false;
  for (size_t i = 1; i < positions.size(); ++i) {
    double step = std::abs(positions[i] - positions[i - 1]);
    if (std::abs(step - 1.0) > 1e-12 && step > 1e-12) {
      found_non_integer_step = true;
      break;
    }
  }
  EXPECT_TRUE(found_non_integer_step)
      << "Jitter should cause non-integer step sizes.";
}

TEST(CompetitionEngine, FixedStepJitterZeroProducesExactSteps) {
  auto config = one_dimensional_engine_config();
  config.max_rounds = 3;
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 1.0};
  config.step_policy.jitter = 0.0;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kHunter, point({-3.0}),
               point({1.0}))};
  const std::vector<PointNd> voters = {point({0.0}), point({0.5}),
                                       point({1.0})};

  StreamManager sm(42);
  const auto trace =
      run_fixed_round_competition(config, competitors, voters, &sm);

  // Without jitter, every step should be exactly 1.0.
  double prev = -3.0;
  for (const auto& round : trace.rounds) {
    double cur = round.evaluated_competitors[1].position[0];
    double step = std::abs(cur - prev);
    if (step > 1e-12) {
      EXPECT_DOUBLE_EQ(step, 1.0);
    }
    prev = cur;
  }
}

// ---------------------------------------------------------------------------
// Aggregator (review findings S02d-001, S02d-007, S04d-008)
//
// Laver (2005), Fowler & Laver (2008, p. 70) and Laver & Sergenti (2012,
// ch. 3, p. 28) define the Aggregator as setting party policy at the mean of
// its current supporters' ideal points. Laver & Sergenti's Ch5 NetLogo model
// keeps a party with no supporters where it is.
// ---------------------------------------------------------------------------

TEST(CompetitionEngine, AggregatorWithNoSupportersStandsStill) {
  auto config = one_dimensional_engine_config();
  config.bounds = {point({-10.0}), point({10.0})};
  config.max_rounds = 3;

  // Voters 4, 5, 6 are all closer to the Sticker at 5 than to the Aggregator
  // at 8 (distances 1, 0, 1 against 4, 3, 2), so the Aggregator has no votes.
  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({5.0})),
    competitor(1, CompetitorStrategyKind::kAggregator, point({8.0}))};
  const std::vector<PointNd> voters = {point({4.0}), point({5.0}),
                                       point({6.0})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  for (const auto& round : trace.rounds) {
    EXPECT_EQ(round.feedback.vote_totals[1], 0);
    EXPECT_DOUBLE_EQ(round.evaluated_competitors[1].position[0], 8.0);
  }
  EXPECT_DOUBLE_EQ(trace.final_competitors[1].position[0], 8.0);
}

// The same case mirrored through zero: the result must not depend on where
// the coordinate origin is.
TEST(CompetitionEngine, AggregatorWithNoSupportersStandsStillMirrored) {
  auto config = one_dimensional_engine_config();
  config.bounds = {point({-10.0}), point({10.0})};
  config.max_rounds = 3;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({-5.0})),
    competitor(1, CompetitorStrategyKind::kAggregator, point({-8.0}))};
  const std::vector<PointNd> voters = {point({-4.0}), point({-5.0}),
                                       point({-6.0})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  EXPECT_DOUBLE_EQ(trace.final_competitors[1].position[0], -8.0);
}

TEST(CompetitionEngine, AggregatorWithNoSupportersStandsStillInTwoDimensions) {
  auto config = one_dimensional_engine_config();
  config.bounds = {point({-10.0, -10.0}), point({10.0, 10.0})};
  config.election_feedback.distance_config.salience_weights = {1.0, 1.0};
  config.max_rounds = 3;

  // Every voter is within 1 of the Sticker at (5, 5) and at least 3 from the
  // Aggregator at (8, 8).
  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({5.0, 5.0}),
               point({0.0, 0.0})),
    competitor(1, CompetitorStrategyKind::kAggregator, point({8.0, 8.0}),
               point({0.0, 0.0}))};
  const std::vector<PointNd> voters = {point({4.0, 5.0}), point({5.0, 5.0}),
                                       point({5.0, 6.0})};

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  EXPECT_DOUBLE_EQ(trace.final_competitors[1].position[0], 8.0);
  EXPECT_DOUBLE_EQ(trace.final_competitors[1].position[1], 8.0);
}

// Review finding S02d-007: with a step of 1 the old rule went 0, 1, 0, 1, ...
// and never settled. The published rule puts the Aggregator on the mean of
// 0.2, 0.3, 0.4 after one round, and it rests there.
TEST(CompetitionEngine, AggregatorGoesToSupporterMeanAndSettles) {
  auto config = one_dimensional_engine_config();
  config.max_rounds = 20;
  config.termination.stop_on_convergence = true;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kAggregator, point({0.0}))};
  const std::vector<PointNd> voters = {point({0.2}), point({0.3}),
                                       point({0.4})};
  const double mean = (0.2 + 0.3 + 0.4) / 3;

  const auto trace =
      run_fixed_round_competition(config, competitors, voters, nullptr);
  ASSERT_EQ(trace.rounds.size(), 2u);
  EXPECT_DOUBLE_EQ(trace.rounds[1].evaluated_competitors[0].position[0], mean);
  EXPECT_DOUBLE_EQ(trace.final_competitors[0].position[0], mean);
  EXPECT_TRUE(trace.terminated_early);
  EXPECT_EQ(trace.termination_reason,
            socialchoicelab::competition::TerminationReason::kConverged);
}

// The move covers the whole distance however far the mean is, and the step
// size recorded for the Aggregator is the distance it moved.
TEST(CompetitionEngine, AggregatorMoveIgnoresStepSize) {
  auto config = one_dimensional_engine_config();
  config.step_policy = StepPolicyConfig{StepPolicyKind::kFixed, 0.01};

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kAggregator, point({-4.0}))};
  const std::vector<PointNd> voters = {point({2.0}), point({4.0})};

  const auto step = run_competition_round(config, competitors, voters, nullptr);
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], 3.0);
  EXPECT_DOUBLE_EQ(step.next_competitors[0].current_step_size, 7.0);
  EXPECT_DOUBLE_EQ(step.next_competitors[0].heading[0], 1.0);
}

// Voters may lie outside the competition box, so the mean can too. The
// boundary policy still applies to the Aggregator's move.
TEST(CompetitionEngine, AggregatorMoveRespectsBoundaryPolicy) {
  auto config = one_dimensional_engine_config();
  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kAggregator, point({0.0}))};
  const std::vector<PointNd> voters = {point({6.0}), point({8.0})};

  config.boundary_policy = BoundaryPolicyKind::kProjectToBox;
  auto step = run_competition_round(config, competitors, voters, nullptr);
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], 5.0);

  config.boundary_policy = BoundaryPolicyKind::kStayPut;
  step = run_competition_round(config, competitors, voters, nullptr);
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], 0.0);
}

// An Aggregator makes no step-size draw: with a random step policy it runs
// without a StreamManager, which a stepping strategy cannot do.
TEST(CompetitionEngine, AggregatorMakesNoStepSizeDraw) {
  auto config = one_dimensional_engine_config();
  config.step_policy = StepPolicyConfig{StepPolicyKind::kRandomUniform};
  config.step_policy.min_step_size = 0.5;
  config.step_policy.max_step_size = 1.5;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kAggregator, point({0.0}))};
  const std::vector<PointNd> voters = {point({1.0}), point({3.0})};

  const auto step = run_competition_round(config, competitors, voters, nullptr);
  EXPECT_DOUBLE_EQ(step.next_competitors[0].position[0], 2.0);
}

// ---------------------------------------------------------------------------
// Seat count is checked before round 0 (review finding S02d-018)
// ---------------------------------------------------------------------------

namespace {

std::string engine_error(const CompetitionEngineConfig& config,
                         const std::vector<CompetitorState>& competitors,
                         const std::vector<PointNd>& voters) {
  try {
    (void)run_fixed_round_competition(config, competitors, voters, nullptr);
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "";
}

}  // namespace

TEST(CompetitionEngine, TopKSeatCountAboveActiveCompetitorsIsRejectedUpFront) {
  auto config = one_dimensional_engine_config();
  config.election_feedback.seat_count = 2;

  std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({3.0}))};
  competitors[1].active = false;
  const std::vector<PointNd> voters = {point({1.0})};

  const std::string message = engine_error(config, competitors, voters);
  EXPECT_NE(message.find("validate_engine_inputs"), std::string::npos)
      << message;
  EXPECT_NE(message.find("seat_count = 2"), std::string::npos) << message;
  EXPECT_NE(message.find("1 active competitor"), std::string::npos) << message;
}

TEST(CompetitionEngine, HareSeatCountMayExceedActiveCompetitors) {
  auto config = one_dimensional_engine_config();
  config.election_feedback.seat_count = 5;
  config.election_feedback.seat_rule = SeatRuleKind::kHareLargestRemainder;

  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0})),
    competitor(1, CompetitorStrategyKind::kSticker, point({3.0}))};
  const std::vector<PointNd> voters = {point({0.1}), point({2.9})};

  EXPECT_NO_THROW(
      (void)run_fixed_round_competition(config, competitors, voters, nullptr));
}

TEST(CompetitionEngine, SeatCountBelowOneIsRejected) {
  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kSticker, point({0.0}))};
  const std::vector<PointNd> voters = {point({1.0})};

  for (const int bad : {0, -1}) {
    auto config = one_dimensional_engine_config();
    config.election_feedback.seat_count = bad;
    const std::string message = engine_error(config, competitors, voters);
    EXPECT_NE(message.find("seat_count must be 1 or greater"),
              std::string::npos)
        << message;
    EXPECT_NE(message.find("Got " + std::to_string(bad)), std::string::npos)
        << message;
  }
}

// A bad step value stops the run at the start with a message about the step,
// not one round later with a message about a position (review finding
// S02d-010).
TEST(CompetitionEngine, NonFiniteStepIsRejectedBeforeRoundZero) {
  const std::vector<CompetitorState> competitors = {
    competitor(0, CompetitorStrategyKind::kHunter, point({0.0}), point({1.0}))};
  const std::vector<PointNd> voters = {point({1.0})};

  for (const double bad : {std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()}) {
    auto config = one_dimensional_engine_config();
    config.boundary_policy = BoundaryPolicyKind::kReflect;
    config.step_policy.fixed_step_size = bad;
    const std::string message = engine_error(config, competitors, voters);
    EXPECT_NE(message.find("fixed_step_size"), std::string::npos) << message;
  }
}
