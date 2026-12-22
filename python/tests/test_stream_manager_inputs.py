"""Seeds, whole numbers and stream names of the StreamManager (review package F15).

The same cases, with the same expected numbers, are in
r/tests/testthat/test_stream_manager_inputs.R.
"""

import numpy as np
import pytest

import socialchoicelab as scl
from socialchoicelab import StreamManager

SEED_MSG = "but a seed must be a single whole number from 0 to 9007199254740991"
WHOLE_MSG = "but it must be a single whole number from"
NAME_MSG = "but a stream name must be a single non-empty string"
NAMES_MSG = "but it must be one or more non-empty strings"

NAN = float("nan")
INF = float("inf")


def _raises(msg):
    return pytest.raises(ValueError, match=msg.replace("(", r"\(").replace(")", r"\)").replace("^", r"\^"))


@pytest.mark.parametrize(
    "seed",
    [-1, NAN, None, INF, -INF, 1.5, 2**53, 2**53 + 1, float(2**53), 2**64,
     2**64 - 1, 1e30, "7", True, [1, 2], np.array([1, 2]), np.float64(1.5)],
)
def test_seed_outside_range_is_refused(seed):
    with _raises(SEED_MSG):
        StreamManager(seed)


def test_seed_message_states_function_argument_and_value():
    with pytest.raises(ValueError, match=r"^StreamManager: master_seed is -1,"):
        StreamManager(-1)
    sm = StreamManager(1)
    with pytest.raises(ValueError, match=r"^reset_all: master_seed is -1,"):
        sm.reset_all(-1)
    with pytest.raises(ValueError, match=r"^reset_stream: seed is 1\.5,"):
        sm.reset_stream("s", 1.5)


def test_valid_seeds_give_the_same_first_draw_as_in_r():
    first = lambda seed: StreamManager(seed).uniform_real("s")  # noqa: E731
    assert first(0) == pytest.approx(0.2673574787, abs=1e-9)
    assert first(1) == pytest.approx(0.8535213525, abs=1e-9)
    assert first(7) == first(7.0) == first(np.int64(7)) == first(np.float64(7.0))
    assert first(2**53 - 1) == pytest.approx(0.0020954870277100327, abs=1e-15)


def test_uniform_choice_large_n_and_bad_n():
    sm = StreamManager(1)
    # No exact value is expected: until the whole-number draw is a
    # project-owned algorithm (owner's answer Q4), its values differ between
    # Linux and macOS.
    x = sm.uniform_choice("c", 3e9)
    assert isinstance(x, int) and 0 <= x < 3e9
    draws = [sm.uniform_choice("c", 3e9) for _ in range(500)]
    assert all(isinstance(d, int) and 0 <= d < 3e9 for d in draws)
    for n in [2.7, 0, -1, None, NAN, 2**53, "3", True, [2, 3]]:
        with _raises(WHOLE_MSG):
            sm.uniform_choice("c", n)
    with pytest.raises(ValueError, match=r"^uniform_choice: n is 2\.7,"):
        sm.uniform_choice("c", 2.7)


def test_uniform_int_refuses_bad_bounds():
    sm = StreamManager(1)
    with pytest.raises(ValueError, match=r"^uniform_int: min is 1\.5,"):
        sm.uniform_int("i", 1.5, 3.5)
    with _raises(WHOLE_MSG):
        sm.uniform_int("i", NAN, 5)
    with pytest.raises(ValueError, match=r"^uniform_int: max is None,"):
        sm.uniform_int("i", 0, None)
    with _raises(WHOLE_MSG):
        sm.uniform_int("i", 2**70, 2**71)
    x = sm.uniform_int("i", -(2**53 - 1), 2**53 - 1)
    assert isinstance(x, int) and abs(x) <= 2**53 - 1
    assert sm.uniform_int("i", 4, 4) == 4


def test_skip_refuses_bad_counts():
    sm = StreamManager(1)
    for n in [-1, NAN, None, 2.5, INF, "2"]:
        with _raises(WHOLE_MSG):
            sm.skip("s", n)
    with pytest.raises(ValueError, match=r"^skip: n is -1,"):
        sm.skip("s", -1)
    c0 = StreamManager(5)
    c0.skip("s", 0)
    assert c0.uniform_real("s") == StreamManager(5).uniform_real("s")


def test_non_ascii_stream_name_matches_r():
    a = StreamManager(7).uniform_real("caf\u00e9")
    assert a == pytest.approx(0.024791229338997384, abs=1e-15)
    assert StreamManager(7, "caf\u00e9").uniform_real("caf\u00e9") == a


@pytest.mark.parametrize("name", [None, "", 5, ["a", "b"], b"s", "a\0b"])
def test_bad_stream_name_is_refused(name):
    sm = StreamManager(7)
    with _raises(NAME_MSG):
        sm.uniform_real(name)
    with _raises(NAME_MSG):
        sm.normal(name)
    with _raises(NAME_MSG):
        sm.bernoulli(name, 0.5)
    with _raises(NAME_MSG):
        sm.uniform_int(name, 0, 1)
    with _raises(NAME_MSG):
        sm.uniform_choice(name, 3)
    with _raises(NAME_MSG):
        sm.skip(name, 1)
    with _raises(NAME_MSG):
        sm.reset_stream(name, 1)


def test_the_text_NA_is_an_ordinary_name():
    assert isinstance(StreamManager(7).uniform_real("NA"), float)


def test_functions_that_take_a_stream_name_apply_the_same_rule():
    sm = StreamManager(3)
    with _raises(NAME_MSG):
        scl.profile_impartial_culture(5, 3, sm, None)
    with _raises(NAME_MSG):
        scl.profile_uniform_spatial(5, 3, sm, 5)
    with _raises(NAME_MSG):
        scl.profile_gaussian_spatial(5, 3, sm, "")
    sampler = scl.make_voter_sampler("uniform", lo=-1, hi=1)
    with _raises(NAME_MSG):
        scl.draw_voters(5, sampler, sm, ["a", "b"])
    with _raises(NAME_MSG):
        scl.rank_by_scores([1, 1, 2], tie_break="random", stream_manager=sm, stream_name="")
    prof = scl.profile_impartial_culture(5, 3, sm, "p")
    with _raises(NAME_MSG):
        scl.plurality_one_winner(prof, tie_break="random", stream_manager=sm, stream_name=5)


def test_a_single_string_registers_one_name():
    sm = StreamManager(1, "voters")
    assert isinstance(sm.uniform_real("voters"), float)
    with pytest.raises(scl.SCSError, match="is not registered"):
        sm.uniform_real("v")
    sm.register("ab")
    assert isinstance(sm.uniform_real("ab"), float)


def test_register_refuses_empty_missing_or_non_text_names():
    sm = StreamManager(1, ["a"])
    with _raises(NAMES_MSG):
        sm.register([])
    # The registered names are still in force after the refused call.
    with pytest.raises(scl.SCSError, match="is not registered"):
        sm.uniform_real("anything")
    for bad in [None, [None], [1, 2], [""], "", ["a", None], ("a", 1), 5]:
        with _raises(NAMES_MSG):
            sm.register(bad)
    with _raises(NAMES_MSG):
        StreamManager(1, [])
    sm.register(("x", "y"))
    assert isinstance(sm.uniform_real("x"), float)
    with pytest.raises(scl.SCSError, match="is not registered"):
        sm.uniform_real("a")


def test_competition_run_experiment_applies_the_seed_rule():
    def run(seed):
        return scl.competition_run_experiment(
            competitor_positions=np.array([[-0.5], [0.5]]),
            strategy_kinds=["sticker", "sticker"],
            voter_ideals=np.array([[-1.0], [0.0], [1.0]]),
            dist_config=scl.DistanceConfig(salience_weights=[1.0]),
            master_seed=seed,
            num_runs=2,
        )

    for s in [-1, NAN, 1.5, 2**53, "7", True]:
        with _raises(SEED_MSG):
            run(s)
    with pytest.raises(ValueError, match=r"^competition_run_experiment: master_seed is -1,"):
        run(-1)
    with run(2**53 - 1) as exp:
        assert exp is not None
