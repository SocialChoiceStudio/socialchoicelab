"""Garbage collection of library objects must never freeze Python.

cffi looks up a C function the first time it is used, while holding a lock
that the same thread cannot take twice. Before the fix, ``__del__`` on
``StreamManager``, ``Profile``, ``Winset``, ``CompetitionTrace`` and
``CompetitionExperiment`` used a ``*_destroy`` function for the first time.
If garbage collection ran that ``__del__`` during another cffi lookup, it
waited on the lock forever. The loader now looks the destroy functions up at
import.

The freeze tests run in a separate Python process with a time limit, so a
regression fails instead of hanging the test run. They hold cffi's lock (as
a lookup in progress does) and then drop the last reference to an object.
"""

from __future__ import annotations

import os
import subprocess
import sys
import textwrap

import pytest

_DESTROY_FUNCTIONS = [
    "scs_stream_manager_destroy",
    "scs_profile_destroy",
    "scs_winset_destroy",
    "scs_competition_trace_destroy",
    "scs_competition_experiment_destroy",
]


def _run(code: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        [sys.executable, "-c", textwrap.dedent(code)], capture_output=True,
        text=True, timeout=30, env=os.environ.copy(),
    )


def test_destroy_functions_are_looked_up_at_import():
    # In a fresh process, so earlier tests cannot have looked them up already.
    # Present in the library's __dict__ means cffi will not take its lock.
    res = _run(f"""
        import socialchoicelab
        from socialchoicelab._loader import _lib
        print([n for n in {_DESTROY_FUNCTIONS!r} if n not in _lib.__dict__])
    """)
    assert res.returncode == 0, res.stderr
    assert res.stdout.strip() == "[]"


_MAKE = {
    "StreamManager": "scl.StreamManager(1, ['s'])",
    "Profile": "scl.profile_from_utility_matrix([3, 2, 1, 2, 3, 1], 2, 3)",
}


@pytest.mark.parametrize("cls", sorted(_MAKE))
def test_dropping_object_during_cffi_lookup_does_not_freeze(cls):
    code = f"""
        import socialchoicelab as scl
        from socialchoicelab._loader import _ffi
        obj = {_MAKE[cls]}
        with _ffi._lock:   # as during another cffi lookup
            del obj        # last reference: __del__ runs now
        print("ok")
    """
    try:
        res = _run(code)
    except subprocess.TimeoutExpired:
        pytest.fail(f"Python froze when a {cls} was cleaned up during a cffi lookup")
    assert res.returncode == 0, res.stderr
    assert res.stdout.strip() == "ok"
