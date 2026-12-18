"""Random tie-break with a real StreamManager (review findings S03b-001, S04f-002).

Every function that accepts ``tie_break="random"`` is run with a manager whose
registered names are ``["registered"]``:

- An unregistered name raises ``SCSInvalidArgumentError`` naming the stream.
  Before the fix the error escaped the C library and closed Python.
- A registered name breaks a real tie, picks one of the tied alternatives, and
  gives the same result when run again with the same seed.

The R tests in ``r/tests/testthat/test_tie_break_streams.R`` check the same
things; keep the two files in step.
"""

from __future__ import annotations

import numpy as np
import pytest

import socialchoicelab as scl


def _ab_tie_profile():
    # V0 ranks A>B>C, V1 ranks B>A>C: A and B tie under plurality, Borda,
    # antiplurality and the scoring rule (2, 1, 0); C is last under all.
    return scl.profile_from_utility_matrix([3, 2, 1, 2, 3, 1], 2, 3)


# Each entry: (name, is_ranking, call). ``call(**tb)`` runs the function with
# the tie-break keyword arguments ``tb``.
# The pairwise matrix ties every pair, so all three alternatives tie. An
# all-zero matrix reads the same by rows and by columns.
_CASES = [
    ("plurality_one_winner", False,
     lambda **tb: scl.plurality_one_winner(_ab_tie_profile(), **tb)),
    ("borda_one_winner", False,
     lambda **tb: scl.borda_one_winner(_ab_tie_profile(), **tb)),
    ("borda_ranking", True,
     lambda **tb: scl.borda_ranking(_ab_tie_profile(), **tb)),
    ("antiplurality_one_winner", False,
     lambda **tb: scl.antiplurality_one_winner(_ab_tie_profile(), **tb)),
    ("scoring_rule_one_winner", False,
     lambda **tb: scl.scoring_rule_one_winner(_ab_tie_profile(), [2.0, 1.0, 0.0], **tb)),
    ("rank_by_scores", True,
     lambda **tb: scl.rank_by_scores([3.0, 3.0, 0.0], **tb)),
    ("pairwise_ranking_from_matrix", True,
     lambda **tb: scl.pairwise_ranking_from_matrix(np.zeros((3, 3), dtype=np.int32), **tb)),
]

# 0-based alternatives allowed in first place, per function.
_TIED = {name: ({0, 1, 2} if name == "pairwise_ranking_from_matrix" else {0, 1})
         for name, _, _ in _CASES}


@pytest.mark.parametrize("name,is_ranking,call", _CASES, ids=[c[0] for c in _CASES])
def test_unregistered_stream_name_raises(name, is_ranking, call):
    # Close each manager explicitly: relying on garbage collection can freeze
    # Python (StreamManager.__del__ during a cffi lookup).
    with scl.StreamManager(1, ["registered"]) as sm:
        with pytest.raises(scl.SCSInvalidArgumentError, match=r'"typo" is not registered'):
            call(tie_break="random", stream_manager=sm, stream_name="typo")


@pytest.mark.parametrize("name,is_ranking,call", _CASES, ids=[c[0] for c in _CASES])
def test_registered_stream_breaks_tie_reproducibly(name, is_ranking, call):
    results = []
    for _ in range(2):
        with scl.StreamManager(42, ["registered"]) as sm:
            results.append(call(tie_break="random", stream_manager=sm, stream_name="registered"))
    first, second = results
    if is_ranking:
        first = [int(i) for i in first]
        second = [int(i) for i in second]
        assert sorted(first) == [0, 1, 2]
        assert first[0] in _TIED[name]
        if name != "pairwise_ranking_from_matrix":
            assert first[2] == 2  # C is last
    else:
        assert first in _TIED[name]
    assert first == second
