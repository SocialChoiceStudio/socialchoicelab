"""Unregistered stream names outside tie-breaks: draws, reset, profile
generators and voter sampling.

Each call uses a manager whose registered names are ``["registered"]`` and
passes ``"typo"``. The error must name the stream and say how to fix it.
The R tests in ``r/tests/testthat/test_stream_name_errors.R`` check the same
things; keep the two files in step.
"""

from __future__ import annotations

import pytest

import socialchoicelab as scl

_CASES = [
    ("uniform_real", lambda sm: sm.uniform_real("typo", 0.0, 1.0)),
    ("reset_stream", lambda sm: sm.reset_stream("typo", 7)),
    ("profile_impartial_culture",
     lambda sm: scl.profile_impartial_culture(3, 3, sm, "typo")),
    ("draw_voters",
     lambda sm: scl.draw_voters(3, scl.make_voter_sampler("uniform", lo=-1.0, hi=1.0), sm, "typo")),
]


@pytest.mark.parametrize("name,call", _CASES, ids=[c[0] for c in _CASES])
def test_unregistered_stream_name_message_says_how_to_fix(name, call):
    # Close the manager explicitly: relying on garbage collection can freeze
    # Python (StreamManager.__del__ during a cffi lookup).
    with scl.StreamManager(1, ["registered"]) as sm:
        with pytest.raises(scl.SCSError) as info:
            call(sm)
    msg = str(info.value)
    assert '"typo" is not registered' in msg
    assert "Register the name" in msg
