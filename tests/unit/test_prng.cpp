// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "socialchoicelab/core/rng/prng.h"
#include "socialchoicelab/core/rng/stream_manager.h"

using socialchoicelab::core::rng::candidates_rng;
using socialchoicelab::core::rng::k_default_master_seed;
using socialchoicelab::core::rng::PRNG;
using socialchoicelab::core::rng::set_global_stream_manager_seed;
using socialchoicelab::core::rng::StreamManager;
using socialchoicelab::core::rng::voters_rng;

class PRNGTest : public ::testing::Test {
 protected:
  // No per-test setup needed
};

TEST_F(PRNGTest, Construction) {
  PRNG rng1(k_default_master_seed);
  PRNG rng2(k_default_master_seed);
  PRNG rng3(54321);

  // Same seed should produce same sequence
  int val1 = rng1.uniform_int(0, 100);
  int val2 = rng2.uniform_int(0, 100);
  EXPECT_EQ(val1, val2);

  int val3 = rng1.uniform_int(0, 100);
  int val4 = rng2.uniform_int(0, 100);
  EXPECT_EQ(val3, val4);

  // Different seed should produce different sequence
  EXPECT_NE(rng1.uniform_int(0, 100), rng3.uniform_int(0, 100));
}

// Item 15: state_string() reflects draw count
TEST_F(PRNGTest, StateStringReflectsDrawCount) {
  PRNG rng(99999);
  std::string s0 = rng.state_string();
  EXPECT_NE(s0.find("draws=0"), std::string::npos) << s0;
  (void)rng.uniform_int(0, 1);
  (void)rng.uniform_int(0, 1);
  (void)rng.uniform_real(0.0, 1.0);
  std::string s3 = rng.state_string();
  EXPECT_NE(s3.find("draws=3"), std::string::npos) << s3;
  rng.reset(99999);
  std::string s0_again = rng.state_string();
  EXPECT_NE(s0_again.find("draws=0"), std::string::npos) << s0_again;
}

TEST_F(PRNGTest, UniformInt) {
  PRNG rng(k_default_master_seed);

  // Test range
  for (int i = 0; i < 1000; ++i) {
    int val = rng.uniform_int(10, 20);
    EXPECT_GE(val, 10);
    EXPECT_LE(val, 20);
  }

  // Test single value
  int val = rng.uniform_int(5, 5);
  EXPECT_EQ(val, 5);
}

TEST_F(PRNGTest, UniformReal) {
  PRNG rng(k_default_master_seed);

  // Test range
  for (int i = 0; i < 1000; ++i) {
    double val = rng.uniform_real(1.0, 2.0);
    EXPECT_GE(val, 1.0);
    EXPECT_LT(val, 2.0);
  }
}

TEST_F(PRNGTest, Normal) {
  PRNG rng(k_default_master_seed);

  // Test normal distribution
  double sum = 0.0;
  int count = 10000;

  for (int i = 0; i < count; ++i) {
    double val = rng.normal(0.0, 1.0);
    sum += val;
  }

  double mean = sum / count;
  EXPECT_NEAR(mean, 0.0, 0.1);  // Should be close to 0
}

TEST_F(PRNGTest, Exponential) {
  PRNG rng(k_default_master_seed);

  // Test exponential distribution
  for (int i = 0; i < 1000; ++i) {
    double val = rng.exponential(1.0);
    EXPECT_GE(val, 0.0);
  }
}

// Item 24: exponential mean = 1/lambda (statistical)
TEST_F(PRNGTest, ExponentialMean) {
  PRNG rng(k_default_master_seed);
  const double lambda = 2.0;
  double sum = 0.0;
  const int n = 50000;
  for (int i = 0; i < n; ++i) {
    sum += rng.exponential(lambda);
  }
  double mean = sum / n;
  EXPECT_NEAR(mean, 1.0 / lambda, 0.05);
}

TEST_F(PRNGTest, Bernoulli) {
  PRNG rng(k_default_master_seed);

  // Test bernoulli distribution
  int true_count = 0;
  int total = 10000;

  for (int i = 0; i < total; ++i) {
    if (rng.bernoulli(0.3)) {
      true_count++;
    }
  }

  double proportion = static_cast<double>(true_count) / total;
  EXPECT_NEAR(proportion, 0.3, 0.02);  // Should be close to 0.3
}

TEST_F(PRNGTest, DiscreteChoice) {
  PRNG rng(k_default_master_seed);

  std::vector<double> weights{1.0, 2.0, 3.0, 4.0};

  // Test discrete choice
  for (int i = 0; i < 1000; ++i) {
    size_t choice = rng.discrete_choice(weights);
    EXPECT_LT(choice, weights.size());
  }
}

TEST_F(PRNGTest, UniformChoice) {
  PRNG rng(k_default_master_seed);

  // Test uniform choice
  for (int i = 0; i < 1000; ++i) {
    size_t choice = rng.uniform_choice(5);
    EXPECT_LT(choice, 5);
  }
}

TEST_F(PRNGTest, UniformChoiceZeroSizeThrows) {
  PRNG rng(k_default_master_seed);
  EXPECT_THROW(rng.uniform_choice(0), std::invalid_argument);
}

TEST_F(PRNGTest, DiscreteChoiceEmptyWeightsThrows) {
  PRNG rng(k_default_master_seed);
  std::vector<double> empty_weights;
  EXPECT_THROW(rng.discrete_choice(empty_weights), std::invalid_argument);
}

TEST_F(PRNGTest, BetaInvalidParametersThrow) {
  PRNG rng(k_default_master_seed);
  EXPECT_THROW(rng.beta(0.0, 1.0), std::invalid_argument);
  EXPECT_THROW(rng.beta(1.0, 0.0), std::invalid_argument);
  EXPECT_THROW(rng.beta(-0.1, 1.0), std::invalid_argument);
  EXPECT_THROW(rng.beta(1.0, -0.1), std::invalid_argument);
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  EXPECT_THROW(rng.beta(nan, 1.0), std::invalid_argument);
  EXPECT_THROW(rng.beta(1.0, nan), std::invalid_argument);
  EXPECT_THROW(rng.beta(inf, 1.0), std::invalid_argument);
  EXPECT_THROW(rng.beta(1.0, inf), std::invalid_argument);
}

// Item 24: beta(alpha, beta) happy path — values in (0,1), mean ≈
// alpha/(alpha+beta)
TEST_F(PRNGTest, BetaHappyPath) {
  PRNG rng(k_default_master_seed);
  const double alpha = 2.0, beta_param = 5.0;
  double sum = 0.0;
  const int n = 20000;
  for (int i = 0; i < n; ++i) {
    double v = rng.beta(alpha, beta_param);
    EXPECT_GT(v, 0.0);
    EXPECT_LT(v, 1.0);
    sum += v;
  }
  double mean = sum / n;
  double expected_mean = alpha / (alpha + beta_param);
  EXPECT_NEAR(mean, expected_mean, 0.03);
}

// Item 24: gamma(alpha, beta) happy path — positive, mean = alpha * beta (shape
// * scale per std::gamma_distribution)
TEST_F(PRNGTest, GammaHappyPath) {
  PRNG rng(k_default_master_seed);
  const double alpha = 2.0, beta = 1.5;
  double sum = 0.0;
  const int n = 30000;
  for (int i = 0; i < n; ++i) {
    double v = rng.gamma(alpha, beta);
    EXPECT_GT(v, 0.0);
    sum += v;
  }
  double mean = sum / n;
  double expected_mean = alpha * beta;
  EXPECT_NEAR(mean, expected_mean, 0.2);
}

TEST_F(PRNGTest, InvalidDistributionParametersThrow) {
  PRNG rng(k_default_master_seed);
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();

  EXPECT_THROW(rng.uniform_int(10, 5), std::invalid_argument);
  EXPECT_THROW(rng.uniform_real(1.0, 0.0), std::invalid_argument);
  EXPECT_THROW(rng.uniform_real(0.0, 0.0), std::invalid_argument);
  EXPECT_THROW(rng.uniform_real(nan, 1.0), std::invalid_argument);

  EXPECT_THROW(rng.normal(0.0, 0.0), std::invalid_argument);
  EXPECT_THROW(rng.normal(0.0, -1.0), std::invalid_argument);
  EXPECT_THROW(rng.normal(0.0, nan), std::invalid_argument);

  EXPECT_THROW(rng.exponential(0.0), std::invalid_argument);
  EXPECT_THROW(rng.exponential(-0.1), std::invalid_argument);
  EXPECT_THROW(rng.exponential(inf), std::invalid_argument);

  EXPECT_THROW(rng.gamma(0.0, 1.0), std::invalid_argument);
  EXPECT_THROW(rng.gamma(1.0, -0.1), std::invalid_argument);

  EXPECT_THROW(rng.bernoulli(-0.1), std::invalid_argument);
  EXPECT_THROW(rng.bernoulli(1.5), std::invalid_argument);
  EXPECT_THROW(rng.bernoulli(nan), std::invalid_argument);
}

TEST_F(PRNGTest, Reset) {
  PRNG rng(k_default_master_seed);

  // Generate some numbers
  int first = rng.uniform_int(0, 100);
  int second = rng.uniform_int(0, 100);

  // Reset with same seed
  rng.reset(k_default_master_seed);

  // Should get same sequence
  EXPECT_EQ(rng.uniform_int(0, 100), first);
  EXPECT_EQ(rng.uniform_int(0, 100), second);
}

// Item 15: Copy produces independent object with same state (same sequence from
// copy point)
TEST_F(PRNGTest, CopyProducesIdenticalSequenceFromCopyPoint) {
  PRNG original(k_default_master_seed);
  (void)original.uniform_int(0, 100);
  (void)original.uniform_int(0, 100);

  PRNG copy = original;

  for (int i = 0; i < 20; ++i) {
    EXPECT_EQ(original.uniform_int(0, 1000000), copy.uniform_int(0, 1000000))
        << "Copy should produce same sequence as original from copy point";
  }
}

TEST_F(PRNGTest, Skip) {
  PRNG rng1(k_default_master_seed);
  PRNG rng2(k_default_master_seed);

  // Item 25: Test engine position directly — draw 10 from rng1.engine(),
  // discard 10 on rng2.engine()
  for (int i = 0; i < 10; ++i) {
    (void)rng1.engine()();
  }
  rng2.engine().discard(10);

  // Next raw engine output should be equal
  EXPECT_EQ(rng1.engine()(), rng2.engine()());
}

// Consensus plan 4 test gap: PRNG::skip(N) — use public API, then compare next
// draw
TEST_F(PRNGTest, SkipViaPublicAPI) {
  PRNG rng1(k_default_master_seed);
  PRNG rng2(k_default_master_seed);
  rng1.skip(10);
  rng2.skip(10);
  // Next draw from each should be equal (same seed, same position)
  EXPECT_EQ(rng1.uniform_int(0, 100), rng2.uniform_int(0, 100));
}

class StreamManagerTest : public ::testing::Test {
 protected:
  // No per-test setup needed
};

TEST_F(StreamManagerTest, BasicOperations) {
  StreamManager manager(k_default_master_seed);

  // Get streams
  PRNG& voters = manager.get_stream("voters");
  PRNG& candidates = manager.get_stream("candidates");

  // Should be different streams
  EXPECT_NE(voters.uniform_int(0, 100), candidates.uniform_int(0, 100));

  // Same name should return same stream (they're the same object)
  PRNG& voters2 = manager.get_stream("voters");
  // Since they're the same object, calling one affects the other
  // Let's test that they're actually the same object by checking state
  EXPECT_EQ(&voters, &voters2);  // Same memory address
}

TEST_F(StreamManagerTest, ResetAll) {
  StreamManager manager(k_default_master_seed);

  PRNG& voters = manager.get_stream("voters");
  int first = voters.uniform_int(0, 100);

  // Reset all
  manager.reset_all(54321);

  PRNG& voters_new = manager.get_stream("voters");
  int second = voters_new.uniform_int(0, 100);

  // Should be different due to new seed
  EXPECT_NE(first, second);
}

TEST_F(StreamManagerTest, StreamNames) {
  StreamManager manager(k_default_master_seed);

  // Initially empty
  EXPECT_EQ(manager.size(), 0);

  // Create some streams
  manager.get_stream("voters");
  manager.get_stream("candidates");

  EXPECT_EQ(manager.size(), 2);

  auto names = manager.stream_names();
  EXPECT_EQ(names.size(), 2);

  // Should contain both names
  EXPECT_TRUE(std::find(names.begin(), names.end(), "voters") != names.end());
  EXPECT_TRUE(std::find(names.begin(), names.end(), "candidates") !=
              names.end());
}

// Item 23: StreamManager reset_stream, has_stream, remove_stream, clear,
// debug_info
TEST_F(StreamManagerTest, HasStream) {
  StreamManager manager(k_default_master_seed);
  EXPECT_FALSE(manager.has_stream("voters"));
  manager.get_stream("voters");
  EXPECT_TRUE(manager.has_stream("voters"));
  EXPECT_FALSE(manager.has_stream("candidates"));
}

TEST_F(StreamManagerTest, ResetStream) {
  StreamManager manager(k_default_master_seed);
  PRNG& v = manager.get_stream("voters");
  int a = v.uniform_int(0, 1000);
  manager.reset_stream("voters", 99999);
  int b = manager.get_stream("voters").uniform_int(0, 1000);
  // New seed should give different sequence (with overwhelming probability)
  EXPECT_NE(a, b);
  // reset_stream on non-existent stream creates it
  EXPECT_FALSE(manager.has_stream("newstream"));
  manager.reset_stream("newstream", 11111);
  EXPECT_TRUE(manager.has_stream("newstream"));
}

TEST_F(StreamManagerTest, RemoveStream) {
  StreamManager manager(k_default_master_seed);
  manager.get_stream("voters");
  EXPECT_TRUE(manager.has_stream("voters"));
  manager.remove_stream("voters");
  EXPECT_FALSE(manager.has_stream("voters"));
  EXPECT_EQ(manager.size(), 0);
  // Removing non-existent is no-op
  manager.remove_stream("nonexistent");
}

TEST_F(StreamManagerTest, Clear) {
  StreamManager manager(k_default_master_seed);
  manager.get_stream("voters");
  manager.get_stream("candidates");
  EXPECT_EQ(manager.size(), 2);
  manager.clear();
  EXPECT_EQ(manager.size(), 0);
  EXPECT_FALSE(manager.has_stream("voters"));
  EXPECT_FALSE(manager.has_stream("candidates"));
}

TEST_F(StreamManagerTest, DebugInfo) {
  StreamManager manager(k_default_master_seed);
  manager.get_stream("voters");
  std::string info = manager.debug_info();
  EXPECT_TRUE(info.find("StreamManager") != std::string::npos);
  EXPECT_TRUE(info.find("voters") != std::string::npos);
  EXPECT_TRUE(info.find("master_seed") != std::string::npos);
}

// Item 23: reset_for_run — same (master_seed, run_index) => same sequences;
// different index => different
TEST_F(StreamManagerTest, ResetForRunReproducibility) {
  const uint64_t master = 42;
  const uint64_t run0 = 0;

  StreamManager m1(k_default_master_seed);
  m1.reset_for_run(master, run0);
  int a1 = m1.get_stream("voters").uniform_int(0, 1000000);
  int b1 = m1.get_stream("voters").uniform_int(0, 1000000);

  StreamManager m2(k_default_master_seed);
  m2.reset_for_run(master, run0);
  int a2 = m2.get_stream("voters").uniform_int(0, 1000000);
  int b2 = m2.get_stream("voters").uniform_int(0, 1000000);

  EXPECT_EQ(a1, a2)
      << "Same (master_seed, run_index) should give same first draw";
  EXPECT_EQ(b1, b2)
      << "Same (master_seed, run_index) should give same second draw";
}

TEST_F(StreamManagerTest, ResetForRunDifferentIndicesDifferentSequences) {
  const uint64_t master = 42;

  StreamManager m0(k_default_master_seed);
  m0.reset_for_run(master, 0);
  int v0 = m0.get_stream("voters").uniform_int(0, 1000000);

  StreamManager m1(k_default_master_seed);
  m1.reset_for_run(master, 1);
  int v1 = m1.get_stream("voters").uniform_int(0, 1000000);

  StreamManager m2(k_default_master_seed);
  m2.reset_for_run(master, 2);
  int v2 = m2.get_stream("voters").uniform_int(0, 1000000);

  EXPECT_NE(v0, v1);
  EXPECT_NE(v1, v2);
  EXPECT_NE(v0, v2);
}

// ---------------------------------------------------------------------------
// Run seeds (review package F06; findings S02a-002, S04a-002)
// ---------------------------------------------------------------------------

namespace {

// The run seed for (master, run_index), read back through master_seed().
uint64_t run_seed_of(uint64_t master, uint64_t run_index) {
  StreamManager manager(0);
  manager.reset_for_run(master, run_index);
  return manager.master_seed();
}

std::unordered_set<uint64_t> run_seeds_of(uint64_t master, uint64_t runs) {
  std::unordered_set<uint64_t> seeds;
  for (uint64_t run = 0; run < runs; ++run) {
    seeds.insert(run_seed_of(master, run));
  }
  return seeds;
}

std::size_t shared_run_seeds(uint64_t master_a, uint64_t master_b,
                             uint64_t runs) {
  const auto seeds_a = run_seeds_of(master_a, runs);
  const auto seeds_b = run_seeds_of(master_b, runs);
  std::size_t shared = 0;
  for (uint64_t seed : seeds_a) shared += seeds_b.count(seed);
  return shared;
}

}  // namespace

TEST_F(StreamManagerTest, ResetForRunSetsMasterSeedToTheRunSeed) {
  StreamManager manager(k_default_master_seed);
  manager.get_stream("voters");
  manager.reset_for_run(42, 0);
  EXPECT_EQ(manager.master_seed(), 10996452266160306281ULL);
  EXPECT_EQ(manager.size(), 0u) << "reset_for_run clears existing streams";
}

// Expected values computed outside the library, with a short Python version
// of the formula in the combine_seed comment:
//   run_seed = F(F(master) + (run_index + 1) * 0x9E3779B97F4A7C15)
// The first row is the well-known first SplitMix64 output for seed 0
// (0xE220A8397B1DCDAF).
TEST_F(StreamManagerTest, RunSeedsMatchValuesComputedIndependently) {
  struct Case {
    uint64_t master;
    uint64_t run_index;
    uint64_t expected;
  };
  const uint64_t kMax = std::numeric_limits<uint64_t>::max();
  const std::vector<Case> cases = {
    {0ULL, 0ULL, 16294208416658607535ULL},
    {0ULL, 1ULL, 7960286522194355700ULL},
    {1ULL, 0ULL, 13830413928045401970ULL},
    {1ULL, 1ULL, 6869446166584666695ULL},
    {42ULL, 0ULL, 10996452266160306281ULL},
    {42ULL, 99ULL, 11183215854859576128ULL},
    {2026ULL, 7ULL, 15976909891486089235ULL},
    {12345ULL, 0ULL, 9202820341700851064ULL},
    {kMax, 0ULL, 11923130667873509210ULL},
    {kMax, kMax, 5476333178966447588ULL},
  };
  EXPECT_EQ(cases[0].expected, 0xE220A8397B1DCDAFULL);
  for (const Case& c : cases) {
    EXPECT_EQ(run_seed_of(c.master, c.run_index), c.expected)
        << "master " << c.master << ", run " << c.run_index;
  }
}

// With the earlier formula, run_seed(0, 1) equalled run_seed(1, 0), and
// masters 1 and 2 shared all of their first 100 run seeds.
TEST_F(StreamManagerTest, NearbyMasterSeedsShareNoRunSeeds) {
  EXPECT_NE(run_seed_of(0, 1), run_seed_of(1, 0));

  const std::vector<std::pair<uint64_t, uint64_t>> pairs = {
    {0, 1},       {1, 2},         {42, 43},
    {2026, 2027}, {100, 200},     {12345, 54321},
    {7, 7 ^ 1},   {7, 7 ^ 0x100}, {7, 7 ^ (uint64_t{1} << 40)},
  };
  for (const auto& [master_a, master_b] : pairs) {
    for (uint64_t runs : {uint64_t{100}, uint64_t{1000}}) {
      EXPECT_EQ(shared_run_seeds(master_a, master_b, runs), 0u)
          << "masters " << master_a << " and " << master_b << ", " << runs
          << " runs";
    }
  }
}

TEST_F(StreamManagerTest, ManyMasterSeedsAndRunsGiveDistinctRunSeeds) {
  std::unordered_set<uint64_t> seeds;
  for (uint64_t master = 0; master < 50; ++master) {
    for (uint64_t run = 0; run < 1000; ++run) {
      seeds.insert(run_seed_of(master, run));
    }
  }
  EXPECT_EQ(seeds.size(), 50u * 1000u);
}

TEST_F(StreamManagerTest, RunIndicesUnderOneMasterGiveDistinctRunSeeds) {
  EXPECT_EQ(run_seeds_of(42, 20000).size(), 20000u);
}

// ---------------------------------------------------------------------------
// StreamManager promises that had no test (finding S04a-012)
// ---------------------------------------------------------------------------

TEST_F(StreamManagerTest, StreamSeedDoesNotDependOnCreationOrder) {
  StreamManager first(k_default_master_seed);
  const uint64_t voters_a = first.get_stream("voters").master_seed();
  const uint64_t candidates_a = first.get_stream("candidates").master_seed();

  StreamManager second(k_default_master_seed);
  const uint64_t candidates_b = second.get_stream("candidates").master_seed();
  second.get_stream("tiebreak");
  const uint64_t voters_b = second.get_stream("voters").master_seed();

  EXPECT_EQ(voters_a, voters_b);
  EXPECT_EQ(candidates_a, candidates_b);
  EXPECT_NE(voters_a, candidates_a);

  // The draws agree as well, whatever was drawn from other streams first.
  (void)second.get_stream("candidates").uniform_int(0, 1000000);
  EXPECT_EQ(first.get_stream("voters").uniform_int(0, 1000000),
            second.get_stream("voters").uniform_int(0, 1000000));
}

// Expected values computed outside the library with a short Python version
// of the rule: FNV-1a (64-bit) over the name, combined with the master seed,
// then the SplitMix64 finalizer.
TEST_F(StreamManagerTest, StreamSeedsMatchValuesComputedIndependently) {
  struct Case {
    uint64_t master;
    const char* name;
    uint64_t expected;
  };
  const std::vector<Case> cases = {
    {12345ULL, "voters", 3881449688172554474ULL},
    {12345ULL, "candidates", 8354302383114038252ULL},
    {12345ULL, "tiebreak", 4754060703855037852ULL},
    {2026ULL, "voters", 8704852140197220785ULL},
    {2026ULL, "candidates", 15934842888118417796ULL},
    {2026ULL, "tiebreak", 12535445985347467256ULL},
  };
  for (const Case& c : cases) {
    StreamManager manager(c.master);
    EXPECT_EQ(manager.get_stream(c.name).master_seed(), c.expected)
        << "master " << c.master << ", stream " << c.name;
  }
}

TEST_F(StreamManagerTest, ResetAllAndResetForRunKeepTheRegisteredNames) {
  StreamManager manager(k_default_master_seed);
  manager.register_streams({"voters"});

  manager.reset_all(54321);
  EXPECT_NO_THROW(manager.get_stream("voters"));
  EXPECT_THROW(manager.get_stream("votres"), std::invalid_argument);

  manager.reset_for_run(54321, 3);
  EXPECT_NO_THROW(manager.get_stream("voters"));
  EXPECT_THROW(manager.get_stream("votres"), std::invalid_argument);
}

// has_stream, remove_stream and stream_names report on the streams that
// exist. They do not consult the list of registered names and never throw
// for a name outside it.
TEST_F(StreamManagerTest, HasRemoveAndNamesIgnoreTheRegisteredNames) {
  StreamManager manager(k_default_master_seed);
  manager.get_stream("early");  // created before any names are registered
  manager.register_streams({"voters", "candidates"});

  // Registered but not yet created: not a stream yet.
  EXPECT_FALSE(manager.has_stream("voters"));
  // Outside the registered names: no throw, in either direction.
  EXPECT_NO_THROW(EXPECT_FALSE(manager.has_stream("votres")));
  EXPECT_TRUE(manager.has_stream("early"));
  EXPECT_EQ(manager.stream_names(), (std::vector<std::string>{"early"}));

  manager.get_stream("voters");
  auto names = manager.stream_names();
  std::sort(names.begin(), names.end());
  EXPECT_EQ(names, (std::vector<std::string>{"early", "voters"}));

  EXPECT_NO_THROW(manager.remove_stream("votres"));
  EXPECT_EQ(manager.size(), 2u);
  EXPECT_NO_THROW(manager.remove_stream("early"));
  EXPECT_FALSE(manager.has_stream("early"));
  EXPECT_EQ(manager.size(), 1u);
}

TEST_F(StreamManagerTest, GlobalStreamManager) {
  // Test global convenience functions
  set_global_stream_manager_seed(k_default_master_seed);

  PRNG& voters = voters_rng();
  PRNG& candidates = candidates_rng();

  // Should be different streams
  EXPECT_NE(voters.uniform_int(0, 100), candidates.uniform_int(0, 100));
}

// Item 27: set_global_stream_manager_seed second-call branch (reset existing)
TEST_F(StreamManagerTest,
       SetGlobalStreamManagerSeedSecondCallProducesDifferentSequences) {
  set_global_stream_manager_seed(11111);
  int a1 = voters_rng().uniform_int(0, 1000000);
  int b1 = voters_rng().uniform_int(0, 1000000);

  set_global_stream_manager_seed(22222);
  int a2 = voters_rng().uniform_int(0, 1000000);
  int b2 = voters_rng().uniform_int(0, 1000000);

  EXPECT_NE(a1, a2) << "Second seed should produce different sequence";
  EXPECT_NE(b1, b2);
}

// Item 30: register_streams — allowlist enforcement
TEST_F(StreamManagerTest, RegisterStreamsThenGetUnknownThrows) {
  StreamManager mgr(12345);
  mgr.register_streams({"voters", "candidates", "tiebreak"});
  EXPECT_THROW(mgr.get_stream("voter"), std::invalid_argument);  // typo
  EXPECT_THROW(mgr.get_stream("unknown"), std::invalid_argument);
}

TEST_F(StreamManagerTest, RegisterStreamsThenGetAllowedWorks) {
  StreamManager mgr(12345);
  mgr.register_streams({"voters", "candidates"});
  PRNG& v = mgr.get_stream("voters");
  PRNG& c = mgr.get_stream("candidates");
  (void)v.uniform_int(0, 1);
  (void)c.uniform_int(0, 1);
  EXPECT_TRUE(mgr.has_stream("voters"));
  EXPECT_TRUE(mgr.has_stream("candidates"));
}

TEST_F(StreamManagerTest, RegisterStreamsEmptyClearsAllowlist) {
  StreamManager mgr(12345);
  mgr.register_streams({"voters"});
  EXPECT_THROW(mgr.get_stream("other"), std::invalid_argument);
  mgr.register_streams({});
  EXPECT_NO_THROW(mgr.get_stream("other"));
  EXPECT_TRUE(mgr.has_stream("other"));
}

// Item 14: register_streams rejects empty string as stream name
TEST_F(StreamManagerTest, RegisterStreamsEmptyNameThrows) {
  StreamManager mgr(12345);
  EXPECT_THROW(mgr.register_streams({"", "voters"}), std::invalid_argument);
  EXPECT_THROW(mgr.register_streams({"voters", ""}), std::invalid_argument);
  EXPECT_THROW(mgr.register_streams({""}), std::invalid_argument);
}

// Consensus plan 4 test gap: reset_stream("typo", seed) throws when allowlist
// is set
TEST_F(StreamManagerTest, ResetStreamUnknownNameThrowsWhenAllowlistSet) {
  StreamManager mgr(12345);
  mgr.register_streams({"voters", "candidates"});
  EXPECT_THROW(mgr.reset_stream("typo", 99999), std::invalid_argument);
  EXPECT_THROW(mgr.reset_stream("voter", 99999), std::invalid_argument);
  EXPECT_NO_THROW(mgr.reset_stream("voters", 99999));
}

// Item 2: discrete_choice weight validation
TEST_F(PRNGTest, DiscreteChoiceAllZeroWeightsThrows) {
  PRNG rng(k_default_master_seed);
  std::vector<double> all_zero = {0.0, 0.0, 0.0};
  EXPECT_THROW(rng.discrete_choice(all_zero), std::invalid_argument);
}

TEST_F(PRNGTest, DiscreteChoiceNegativeWeightThrows) {
  PRNG rng(k_default_master_seed);
  std::vector<double> neg = {1.0, -0.1, 1.0};
  EXPECT_THROW(rng.discrete_choice(neg), std::invalid_argument);
}

TEST_F(PRNGTest, DiscreteChoiceNaNWeightThrows) {
  PRNG rng(k_default_master_seed);
  std::vector<double> nan_w = {1.0, std::numeric_limits<double>::quiet_NaN()};
  EXPECT_THROW(rng.discrete_choice(nan_w), std::invalid_argument);
}

TEST_F(PRNGTest, DiscreteChoiceInfWeightThrows) {
  PRNG rng(k_default_master_seed);
  std::vector<double> inf_w = {1.0, std::numeric_limits<double>::infinity()};
  EXPECT_THROW(rng.discrete_choice(inf_w), std::invalid_argument);
}

TEST_F(PRNGTest, DiscreteChoiceSinglePositiveAmongZerosReturnsItsIndex) {
  PRNG rng(k_default_master_seed);
  // Only index 2 has positive weight — must always return 2
  std::vector<double> w = {0.0, 0.0, 5.0, 0.0};
  for (int i = 0; i < 20; ++i) {
    EXPECT_EQ(rng.discrete_choice(w), size_t{2});
  }
}

TEST_F(PRNGTest, DiscreteChoiceValidWeightsWorks) {
  PRNG rng(k_default_master_seed);
  std::vector<double> w = {1.0, 2.0, 3.0};
  for (int i = 0; i < 30; ++i) {
    size_t idx = rng.discrete_choice(w);
    EXPECT_LT(idx, w.size());
  }
}

// An unregistered name gives an end-user message: the name and how to fix it.
TEST(StreamManagerAllowlist, UnregisteredName_MessageNamesStreamAndFix) {
  StreamManager mgr(1);
  mgr.register_streams({"registered"});
  for (int which = 0; which < 2; ++which) {
    SCOPED_TRACE(which == 0 ? "get_stream" : "reset_stream");
    try {
      if (which == 0) {
        mgr.get_stream("typo");
      } else {
        mgr.reset_stream("typo", 7);
      }
      FAIL() << "expected std::invalid_argument";
    } catch (const std::invalid_argument& e) {
      const std::string msg(e.what());
      EXPECT_NE(msg.find("\"typo\" is not registered"), std::string::npos)
          << msg;
      EXPECT_NE(msg.find("Register the name"), std::string::npos) << msg;
    }
  }
}
