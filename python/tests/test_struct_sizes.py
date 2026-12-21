"""The sizes of the C API's public structures, as Python declares them.

Python declares the structures by hand in ``socialchoicelab/_loader.py``.
The C API test ``CApi_Options.OptionTypesAre32BitAndStructSizesAreFixed``
(``tests/unit/test_c_api.cpp``) checks the same numbers against the real
header.  If a structure changes on one side only, one of the two tests fails
(fix package F13, review finding S03h-002).
"""

import pytest

from socialchoicelab._loader import _ffi

_SIZES = {
    "SCS_LossType": 4,
    "SCS_DistanceType": 4,
    "SCS_LevelSetType": 4,
    "SCS_CompetitionStrategyKind": 4,
    "SCS_CompetitionSeatRule": 4,
    "SCS_CompetitionStepPolicyKind": 4,
    "SCS_CompetitionBoundaryPolicy": 4,
    "SCS_CompetitionObjectiveKind": 4,
    "SCS_CompetitionTerminationReason": 4,
    "SCS_VoterSamplerKind": 4,
    "SCS_TieBreak": 4,
    "SCS_PairwiseResult": 4,
    "SCS_LossConfig": 32,
    "SCS_DistanceConfig": 32,
    "SCS_LevelSet2d": 120,
    "SCS_Yolk2d": 24,
    "SCS_VoronoiCellsHeap": 32,
    "SCS_CompetitionStepConfig": 48,
    "SCS_CompetitionTerminationConfig": 48,
    "SCS_CompetitionEngineConfig": 120,
    "SCS_VoterSamplerConfig": 24,
}


@pytest.mark.parametrize("name,size", sorted(_SIZES.items()))
def test_struct_size_matches_the_c_header(name, size):
    assert _ffi.sizeof(name) == size
