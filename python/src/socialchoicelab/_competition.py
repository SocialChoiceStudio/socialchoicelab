"""Competition engine and experiment bindings."""

from __future__ import annotations

from dataclasses import dataclass, field

import numpy as np

from socialchoicelab._checks import (
    INT_MAX,
    check_choice,
    check_count,
    check_flag,
    check_seed,
    check_stream_manager,
    check_whole,
)
from socialchoicelab._error import SCSError, _check, _ffi_string, new_err_buf
from socialchoicelab._loader import _ffi, _lib
from socialchoicelab._types import (
    DistanceConfig,
    _c_double_array,
    _c_int_array,
    _number,
    _to_cffi_dist,
)

__all__ = [
    "CompetitionStepConfig",
    "CompetitionTerminationConfig",
    "CompetitionEngineConfig",
    "make_competition_step_config",
    "make_competition_termination_config",
    "make_competition_engine_config",
    "CompetitionTrace",
    "CompetitionExperiment",
    "competition_run",
    "competition_run_experiment",
]

_ERR = 512

# Strategy names in the order of the library's numbers 0, 1, 2, ...
# competition_run_experiment does not take "hunter_sticker" (as in R).
_RUN_STRATEGIES = ("sticker", "hunter", "aggregator", "predator", "hunter_sticker")
_EXPERIMENT_STRATEGIES = _RUN_STRATEGIES[:4]

_STEP_POLICY_INT = {
    "fixed": 0,
    "random_uniform": 1,
    "share_delta_proportional": 2,
}

_SEAT_RULE_INT = {
    "plurality_top_k": 0,
    "hare_largest_remainder": 1,
}

_BOUNDARY_POLICY_INT = {
    "project_to_box": 0,
    "stay_put": 1,
    "reflect": 2,
}

_OBJECTIVE_INT = {
    "vote_share": 0,
    "seat_share": 1,
}

_TERM_REASON_STR = {
    0: "max_rounds",
    1: "converged",
    2: "cycle_detected",
    3: "no_improvement_window",
}

# Mirrors socialchoicelab._types._DIST_TYPE_INT; kept local (rather than
# importing a private name) since this is the only place CompetitionTrace
# needs to translate SCS_DistanceType back to a DistanceConfig.distance_type
# string.
_DIST_TYPE_STR = {0: "euclidean", 1: "manhattan", 2: "chebyshev", 3: "minkowski"}


@dataclass
class CompetitionStepConfig:
    """How far a competitor moves each round.

    Applies to strategies that move by a step (``"hunter"``, ``"predator"``,
    ``"hunter_sticker"``).  It does not apply to ``"aggregator"``, which moves
    straight to the average position of its supporters.

    The numbers used by the chosen ``kind`` must be finite and zero or
    greater, and ``jitter`` must be from 0 to 1.  Other values are an error
    when the run starts.
    """

    kind: str = "fixed"
    fixed_step_size: float = 1.0
    min_step_size: float = 0.0
    max_step_size: float = 1.0
    proportionality_constant: float = 1.0
    jitter: float = 0.0


@dataclass
class CompetitionTerminationConfig:
    """When a run stops early.

    A run that stops because no competitor moved reports the reason
    ``"converged"``, whether the convergence stop or the cycle stop noticed
    it.  The reason ``"cycle_detected"`` means the competitors returned to
    positions they held two or more rounds earlier.

    ``position_epsilon`` and ``objective_epsilon`` must be finite and zero or
    greater.  ``signature_resolution`` (positions closer than this count as
    the same position when looking for a repeat) must be finite and greater
    than zero, even when ``stop_on_cycle`` is ``False``.  Other values are an
    error when the run starts.
    """

    stop_on_convergence: bool = False
    position_epsilon: float = 1e-8
    stop_on_cycle: bool = False
    cycle_memory: int = 50
    signature_resolution: float = 1e-6
    stop_on_no_improvement: bool = False
    no_improvement_window: int = 10
    objective_epsilon: float = 1e-8


@dataclass
class CompetitionEngineConfig:
    """Settings for a competition run.

    ``seat_count`` must be 1 or greater.  With
    ``seat_rule="plurality_top_k"`` it must not exceed the number of
    competitors; a larger value is an error when the run starts.
    """

    seat_count: int = 1
    seat_rule: str = "plurality_top_k"
    step_config: CompetitionStepConfig = field(default_factory=CompetitionStepConfig)
    boundary_policy: str = "project_to_box"
    objective_kind: str = "vote_share"
    max_rounds: int = 10
    termination: CompetitionTerminationConfig = field(default_factory=CompetitionTerminationConfig)


def make_competition_step_config(
    kind: str = "fixed",
    fixed_step_size: float = 1.0,
    min_step_size: float = 0.0,
    max_step_size: float = 1.0,
    proportionality_constant: float = 1.0,
    jitter: float = 0.0,
) -> CompetitionStepConfig:
    """Create a :class:`CompetitionStepConfig`, checking it at once.

    Same name, arguments, defaults and error sentences as the R function.
    """
    fn = "make_competition_step_config"
    kind = check_choice(kind, fn, "kind", list(_STEP_POLICY_INT))
    return CompetitionStepConfig(
        kind=kind,
        fixed_step_size=_number(fixed_step_size, "fixed_step_size", fn),
        min_step_size=_number(min_step_size, "min_step_size", fn),
        max_step_size=_number(max_step_size, "max_step_size", fn),
        proportionality_constant=_number(
            proportionality_constant, "proportionality_constant", fn
        ),
        jitter=_number(jitter, "jitter", fn),
    )


def make_competition_termination_config(
    stop_on_convergence: bool = False,
    position_epsilon: float = 1e-8,
    stop_on_cycle: bool = False,
    cycle_memory: int = 50,
    signature_resolution: float = 1e-6,
    stop_on_no_improvement: bool = False,
    no_improvement_window: int = 10,
    objective_epsilon: float = 1e-8,
) -> CompetitionTerminationConfig:
    """Create a :class:`CompetitionTerminationConfig`, checking it at once.

    Same name, arguments, defaults and error sentences as the R function.
    """
    fn = "make_competition_termination_config"
    return CompetitionTerminationConfig(
        stop_on_convergence=check_flag(stop_on_convergence, fn, "stop_on_convergence"),
        position_epsilon=_number(position_epsilon, "position_epsilon", fn),
        stop_on_cycle=check_flag(stop_on_cycle, fn, "stop_on_cycle"),
        cycle_memory=check_count(cycle_memory, fn, "cycle_memory"),
        signature_resolution=_number(signature_resolution, "signature_resolution", fn),
        stop_on_no_improvement=check_flag(
            stop_on_no_improvement, fn, "stop_on_no_improvement"
        ),
        no_improvement_window=check_count(no_improvement_window, fn, "no_improvement_window"),
        objective_epsilon=_number(objective_epsilon, "objective_epsilon", fn),
    )


def make_competition_engine_config(
    seat_count: int = 1,
    seat_rule: str = "plurality_top_k",
    step_config: CompetitionStepConfig | None = None,
    boundary_policy: str = "project_to_box",
    objective_kind: str = "vote_share",
    max_rounds: int = 10,
    termination: CompetitionTerminationConfig | None = None,
) -> CompetitionEngineConfig:
    """Create a :class:`CompetitionEngineConfig`, checking it at once.

    Same name, arguments, defaults and error sentences as the R function.
    ``step_config`` and ``termination`` default to
    :func:`make_competition_step_config` and
    :func:`make_competition_termination_config` with no arguments.
    """
    fn = "make_competition_engine_config"
    seat_rule = check_choice(seat_rule, fn, "seat_rule", list(_SEAT_RULE_INT))
    boundary_policy = check_choice(
        boundary_policy, fn, "boundary_policy", list(_BOUNDARY_POLICY_INT)
    )
    objective_kind = check_choice(objective_kind, fn, "objective_kind", list(_OBJECTIVE_INT))
    return CompetitionEngineConfig(
        seat_count=check_count(seat_count, fn, "seat_count"),
        seat_rule=seat_rule,
        step_config=make_competition_step_config() if step_config is None else step_config,
        boundary_policy=boundary_policy,
        objective_kind=objective_kind,
        max_rounds=check_count(max_rounds, fn, "max_rounds"),
        termination=(
            make_competition_termination_config() if termination is None else termination
        ),
    )


def _to_cffi_step_config(cfg: CompetitionStepConfig):
    kind = check_choice(cfg.kind, "CompetitionStepConfig", "kind", list(_STEP_POLICY_INT))
    out = _ffi.new("SCS_CompetitionStepConfig *")
    out.kind = _STEP_POLICY_INT[kind]
    where = "CompetitionStepConfig"
    out.fixed_step_size = _number(cfg.fixed_step_size, "fixed_step_size", where)
    out.min_step_size = _number(cfg.min_step_size, "min_step_size", where)
    out.max_step_size = _number(cfg.max_step_size, "max_step_size", where)
    out.proportionality_constant = _number(
        cfg.proportionality_constant, "proportionality_constant", where
    )
    out.jitter = _number(cfg.jitter, "jitter", where)
    return out


def _to_cffi_term_config(cfg: CompetitionTerminationConfig):
    out = _ffi.new("SCS_CompetitionTerminationConfig *")
    where = "CompetitionTerminationConfig"
    out.stop_on_convergence = int(check_flag(cfg.stop_on_convergence, where, "stop_on_convergence"))
    out.position_epsilon = _number(cfg.position_epsilon, "position_epsilon", where)
    out.stop_on_cycle = int(check_flag(cfg.stop_on_cycle, where, "stop_on_cycle"))
    out.cycle_memory = check_count(cfg.cycle_memory, where, "cycle_memory")
    out.signature_resolution = _number(cfg.signature_resolution, "signature_resolution", where)
    out.stop_on_no_improvement = int(
        check_flag(cfg.stop_on_no_improvement, where, "stop_on_no_improvement")
    )
    out.no_improvement_window = check_count(
        cfg.no_improvement_window, where, "no_improvement_window"
    )
    out.objective_epsilon = _number(cfg.objective_epsilon, "objective_epsilon", where)
    return out


def _to_cffi_engine_config(cfg: CompetitionEngineConfig):
    where = "CompetitionEngineConfig"
    seat_rule = check_choice(cfg.seat_rule, where, "seat_rule", list(_SEAT_RULE_INT))
    boundary_policy = check_choice(
        cfg.boundary_policy, where, "boundary_policy", list(_BOUNDARY_POLICY_INT)
    )
    objective_kind = check_choice(
        cfg.objective_kind, where, "objective_kind", list(_OBJECTIVE_INT)
    )
    out = _ffi.new("SCS_CompetitionEngineConfig *")
    step = _to_cffi_step_config(cfg.step_config)
    term = _to_cffi_term_config(cfg.termination)
    out.seat_count = check_count(cfg.seat_count, "CompetitionEngineConfig", "seat_count")
    out.seat_rule = _SEAT_RULE_INT[seat_rule]
    out.step_config = step[0]
    out.boundary_policy = _BOUNDARY_POLICY_INT[boundary_policy]
    out.objective_kind = _OBJECTIVE_INT[objective_kind]
    out.max_rounds = check_count(cfg.max_rounds, "CompetitionEngineConfig", "max_rounds")
    out.termination = term[0]
    return out, [step, term]


def _points(values, arg: str, fn: str) -> np.ndarray:
    arr = np.asarray(values, dtype=np.float64)
    if arr.ndim not in (1, 2):
        raise ValueError(
            f"{fn}: {arg} must be a flat vector or a 2D array with one row per "
            f"point, but got an array with {arr.ndim} dimensions. Supply a flat "
            "vector or a 2D array."
        )
    return arr


def _prepare_competition_args(
    fn: str,
    strategies: tuple,
    competitor_positions,
    strategy_kinds,
    voter_ideals,
    competitor_headings,
    dist_config,
    engine_config,
) -> dict:
    """Check the inputs shared by the two run functions and build the C buffers.

    The shape rule (review package F16): the number of competitors is
    ``len(strategy_kinds)``.  The number of dimensions follows the data: it is
    the number of position values per competitor (or the number of columns of
    a 2D array), and must be 1 or 2.  Every other input must fit it.
    ``dist_config=None`` means a weight of 1 on every dimension; a
    configuration that carries weights must carry one per dimension.  The
    sentences are the same in the R binding (``.check_competition_shapes``),
    which also reads a matrix by rows (review package F17).
    """
    kinds = [strategy_kinds] if isinstance(strategy_kinds, str) else list(strategy_kinds)
    n_competitors = len(kinds)
    if n_competitors < 1:
        raise ValueError(
            f"{fn}: strategy_kinds is empty, so there are no competitors. Supply "
            'one strategy kind per competitor, for example ["sticker", "hunter"].'
        )
    ints = []
    for kind in kinds:
        # Spelled exactly, in lower case, as in R (review finding S06b-007).
        key = kind if isinstance(kind, str) else None
        if key not in strategies:
            raise ValueError(
                f"{fn}: unknown strategy kind '{kind}'. "
                f"Choose from: {', '.join(strategies)}."
            )
        ints.append(strategies.index(key))

    pos = _points(competitor_positions, "competitor_positions", fn)
    if pos.ndim == 2 and pos.shape[0] != n_competitors:
        raise ValueError(
            f"{fn}: competitor_positions has {pos.shape[0]} rows, but "
            f"strategy_kinds names {n_competitors} competitors. Supply one row "
            "per competitor."
        )
    n_values = pos.size
    n_dims = n_values // n_competitors
    if n_values % n_competitors != 0 or n_dims not in (1, 2):
        raise ValueError(
            f"{fn}: competitor_positions has {n_values} values for "
            f"{n_competitors} competitors (the length of strategy_kinds), which "
            "is not 1 or 2 coordinates per competitor. Supply 1 coordinate per "
            "competitor for one dimension or 2 for two dimensions."
        )

    if dist_config is None:
        dist_config = DistanceConfig()
    if dist_config.salience_weights is not None:
        n_weights = len(dist_config.salience_weights)
        if n_weights != n_dims:
            raise ValueError(
                f"{fn}: dist_config has {n_weights} weights, but the positions "
                f"have {n_dims} dimensions ({n_values} values for "
                f"{n_competitors} competitors). Supply one weight per dimension, "
                "or leave dist_config out to use a weight of 1 on every dimension."
            )

    heading_ptr, heading_ka = _ffi.NULL, None
    if competitor_headings is not None:
        head = _points(competitor_headings, "competitor_headings", fn)
        if head.size != n_values:
            raise ValueError(
                f"{fn}: competitor_headings has {head.size} values, but "
                f"{n_competitors} competitors in {n_dims} dimensions need "
                f"{n_values}. Supply {n_dims} heading coordinates per competitor, "
                "or leave competitor_headings out."
            )
        if head.ndim == 2 and head.shape != (n_competitors, n_dims):
            raise ValueError(
                f"{fn}: competitor_headings has {head.shape[0]} rows and "
                f"{head.shape[1]} columns, but {n_competitors} competitors in "
                f"{n_dims} dimensions need {n_competitors} rows and {n_dims} "
                "columns. Supply one row per competitor."
            )
        heading_ptr, heading_ka = _c_double_array(head)

    voters = _points(voter_ideals, "voter_ideals", fn)
    if voters.ndim == 2 and voters.shape[0] >= 1 and voters.shape[1] != n_dims:
        raise ValueError(
            f"{fn}: voter_ideals has {voters.shape[1]} columns, but the "
            f"positions have {n_dims} dimensions. Supply {n_dims} coordinates "
            "per voter."
        )
    if voters.size < n_dims or voters.size % n_dims != 0:
        raise ValueError(
            f"{fn}: voter_ideals has {voters.size} values, which is not a whole "
            f"number of voters (at least one) in {n_dims} dimensions. Supply "
            f"{n_dims} coordinates per voter."
        )

    if engine_config is None:
        engine_config = CompetitionEngineConfig()
    pos_buf, pos_ka = _c_double_array(pos)
    strat_buf, strat_ka = _c_int_array(ints)
    voter_buf, voter_ka = _c_double_array(voters)
    dist_cfg, dist_ka = _to_cffi_dist(dist_config, n_dims=n_dims)
    engine_cfg, engine_ka = _to_cffi_engine_config(engine_config)
    return {
        "positions": pos_buf,
        "headings": heading_ptr,
        "strategies": strat_buf,
        "n_competitors": n_competitors,
        "voters": voter_buf,
        "n_voters": voters.size // n_dims,
        "n_dims": n_dims,
        "dist_cfg": dist_cfg,
        "engine_cfg": engine_cfg,
        # Everything the C buffers point into; must outlive the C call.
        "keepalive": [pos_ka, heading_ka, strat_ka, voter_ka, dist_ka, engine_ka],
    }


def _round_index(round_index, n_rounds: int, fn: str) -> int:
    """The 0-based round index of a trace with ``n_rounds`` rounds.

    The sentence is the one ``check_whole`` gives; the error stays an
    ``IndexError``, as before.
    """
    try:
        return check_whole(round_index, fn, "round_index", 0, n_rounds - 1)
    except ValueError as exc:
        raise IndexError(str(exc)) from None


class CompetitionTrace:
    def __init__(self, ptr) -> None:
        if ptr == _ffi.NULL:
            raise SCSError("Received a null SCS_CompetitionTrace pointer.")
        self._ptr = ptr
        self._destroyed = False

    def __del__(self) -> None:
        self._destroy()

    def __enter__(self) -> "CompetitionTrace":
        return self

    def __exit__(self, *_) -> None:
        self._destroy()

    def _destroy(self) -> None:
        if not self._destroyed and self._ptr != _ffi.NULL:
            _lib.scs_competition_trace_destroy(self._ptr)
            self._ptr = _ffi.NULL
            self._destroyed = True

    def dims(self) -> tuple[int, int, int]:
        out_rounds = _ffi.new("int *")
        out_competitors = _ffi.new("int *")
        out_dims = _ffi.new("int *")
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_dims(
                self._ptr, out_rounds, out_competitors, out_dims, err, _ERR
            ),
            err,
        )
        return int(out_rounds[0]), int(out_competitors[0]), int(out_dims[0])

    def termination(self) -> dict:
        out_early = _ffi.new("int *")
        out_reason = _ffi.new("SCS_CompetitionTerminationReason *")
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_termination(
                self._ptr, out_early, out_reason, err, _ERR
            ),
            err,
        )
        reason = int(_ffi.cast("int", out_reason[0]))
        return {
            "terminated_early": bool(out_early[0]),
            "reason": _TERM_REASON_STR.get(reason, f"unknown({reason})"),
        }

    def dist_config(self) -> DistanceConfig:
        """Return the :class:`DistanceConfig` this trace was actually run under.

        Use this (rather than assuming Euclidean) before requesting overlays
        in :func:`socialchoicelab.plots.animate_competition_canvas` that are
        only valid for a specific metric, e.g. Voronoi candidate regions
        (Euclidean only). See ``docs/status/ROADMAP.md`` § Non-Euclidean
        geometry.
        """
        out_type = _ffi.new("SCS_DistanceType *")
        out_order_p = _ffi.new("double *")
        out_n_weights = _ffi.new("int *")
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_dist_config(
                self._ptr, out_type, out_order_p, out_n_weights, _ffi.NULL, 0,
                err, _ERR,
            ),
            err,
        )
        n_weights = int(out_n_weights[0])
        weights_buf = _ffi.new("double[]", n_weights)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_dist_config(
                self._ptr, out_type, out_order_p, out_n_weights, weights_buf,
                n_weights, err, _ERR,
            ),
            err,
        )
        weights = [float(weights_buf[i]) for i in range(n_weights)]
        dist_type_int = int(_ffi.cast("int", out_type[0]))
        if dist_type_int not in _DIST_TYPE_STR:
            raise SCSError(
                f"CompetitionTrace.dist_config: the library reported distance type "
                f"number {dist_type_int}, which this version of the Python package "
                "does not know. Install matching versions of the library and the "
                "package."
            )
        dist_type_str = _DIST_TYPE_STR[dist_type_int]
        return DistanceConfig(
            distance_type=dist_type_str,
            salience_weights=weights,
            order_p=float(out_order_p[0]),
        )

    def round_positions(self, round_index: int) -> np.ndarray:
        n_rounds, n_competitors, n_dims = self.dims()
        round_index = _round_index(round_index, n_rounds, "round_positions")
        buf = _ffi.new("double[]", n_competitors * n_dims)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_round_positions(
                self._ptr, round_index, buf, n_competitors * n_dims, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, (n_competitors * n_dims) * 8), dtype=np.float64).reshape(
            n_competitors, n_dims
        ).copy()

    def final_positions(self) -> np.ndarray:
        _, n_competitors, n_dims = self.dims()
        buf = _ffi.new("double[]", n_competitors * n_dims)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_final_positions(
                self._ptr, buf, n_competitors * n_dims, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, (n_competitors * n_dims) * 8), dtype=np.float64).reshape(
            n_competitors, n_dims
        ).copy()

    def round_vote_shares(self, round_index: int) -> np.ndarray:
        n_rounds, n_competitors, _ = self.dims()
        round_index = _round_index(round_index, n_rounds, "round_vote_shares")
        buf = _ffi.new("double[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_round_vote_shares(
                self._ptr, round_index, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 8), dtype=np.float64).copy()

    def round_seat_shares(self, round_index: int) -> np.ndarray:
        n_rounds, n_competitors, _ = self.dims()
        round_index = _round_index(round_index, n_rounds, "round_seat_shares")
        buf = _ffi.new("double[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_round_seat_shares(
                self._ptr, round_index, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 8), dtype=np.float64).copy()

    def round_vote_totals(self, round_index: int) -> np.ndarray:
        n_rounds, n_competitors, _ = self.dims()
        round_index = _round_index(round_index, n_rounds, "round_vote_totals")
        buf = _ffi.new("int[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_round_vote_totals(
                self._ptr, round_index, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 4), dtype=np.int32).copy()

    def round_seat_totals(self, round_index: int) -> np.ndarray:
        n_rounds, n_competitors, _ = self.dims()
        round_index = _round_index(round_index, n_rounds, "round_seat_totals")
        buf = _ffi.new("int[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_round_seat_totals(
                self._ptr, round_index, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 4), dtype=np.int32).copy()

    def final_vote_shares(self) -> np.ndarray:
        _, n_competitors, _ = self.dims()
        buf = _ffi.new("double[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_final_vote_shares(
                self._ptr, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 8), dtype=np.float64).copy()

    def final_seat_shares(self) -> np.ndarray:
        _, n_competitors, _ = self.dims()
        buf = _ffi.new("double[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_final_seat_shares(
                self._ptr, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 8), dtype=np.float64).copy()

    def strategy_kinds(self) -> list[str]:
        """Return the strategy kind for each competitor as a list of strings."""
        _, n_competitors, _ = self.dims()
        buf = _ffi.new("int[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_trace_strategy_kinds(
                self._ptr, buf, n_competitors, err, _ERR
            ),
            err,
        )
        kinds = []
        for i in range(n_competitors):
            code = int(buf[i])
            if not 0 <= code < len(_RUN_STRATEGIES):
                raise SCSError(
                    f"CompetitionTrace.strategy_kinds: the library reported strategy "
                    f"number {code}, which this version of the Python package does "
                    "not know. Install matching versions of the library and the "
                    "package."
                )
            kinds.append(_RUN_STRATEGIES[code])
        return kinds


class CompetitionExperiment:
    def __init__(self, ptr) -> None:
        if ptr == _ffi.NULL:
            raise SCSError("Received a null SCS_CompetitionExperiment pointer.")
        self._ptr = ptr
        self._destroyed = False

    def __del__(self) -> None:
        self._destroy()

    def __enter__(self) -> "CompetitionExperiment":
        return self

    def __exit__(self, *_) -> None:
        self._destroy()

    def _destroy(self) -> None:
        if not self._destroyed and self._ptr != _ffi.NULL:
            _lib.scs_competition_experiment_destroy(self._ptr)
            self._ptr = _ffi.NULL
            self._destroyed = True

    def dims(self) -> tuple[int, int, int]:
        out_runs = _ffi.new("int *")
        out_competitors = _ffi.new("int *")
        out_dims = _ffi.new("int *")
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_dims(
                self._ptr, out_runs, out_competitors, out_dims, err, _ERR
            ),
            err,
        )
        return int(out_runs[0]), int(out_competitors[0]), int(out_dims[0])

    def summary(self) -> dict:
        mean_rounds = _ffi.new("double *")
        early_rate = _ffi.new("double *")
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_summary(
                self._ptr, mean_rounds, early_rate, err, _ERR
            ),
            err,
        )
        return {
            "mean_rounds": float(mean_rounds[0]),
            "early_termination_rate": float(early_rate[0]),
        }

    def mean_final_vote_shares(self) -> np.ndarray:
        _, n_competitors, _ = self.dims()
        buf = _ffi.new("double[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_mean_final_vote_shares(
                self._ptr, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 8), dtype=np.float64).copy()

    def mean_final_seat_shares(self) -> np.ndarray:
        _, n_competitors, _ = self.dims()
        buf = _ffi.new("double[]", n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_mean_final_seat_shares(
                self._ptr, buf, n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_competitors * 8), dtype=np.float64).copy()

    def run_round_counts(self) -> np.ndarray:
        n_runs, _, _ = self.dims()
        buf = _ffi.new("int[]", n_runs)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_run_round_counts(
                self._ptr, buf, n_runs, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_runs * 4), dtype=np.int32).copy()

    def run_termination_reasons(self) -> list[str]:
        n_runs, _, _ = self.dims()
        buf = _ffi.new("SCS_CompetitionTerminationReason[]", n_runs)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_run_termination_reasons(
                self._ptr, buf, n_runs, err, _ERR
            ),
            err,
        )
        return [
            _TERM_REASON_STR.get(int(_ffi.cast("int", buf[i])), f"unknown({int(_ffi.cast('int', buf[i]))})")
            for i in range(n_runs)
        ]

    def run_terminated_early_flags(self) -> np.ndarray:
        n_runs, _, _ = self.dims()
        buf = _ffi.new("int[]", n_runs)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_run_terminated_early_flags(
                self._ptr, buf, n_runs, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_runs * 4), dtype=np.int32).astype(bool)

    def run_final_vote_shares(self) -> np.ndarray:
        n_runs, n_competitors, _ = self.dims()
        buf = _ffi.new("double[]", n_runs * n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_run_final_vote_shares(
                self._ptr, buf, n_runs * n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_runs * n_competitors * 8), dtype=np.float64).reshape(
            n_runs, n_competitors
        ).copy()

    def run_final_seat_shares(self) -> np.ndarray:
        n_runs, n_competitors, _ = self.dims()
        buf = _ffi.new("double[]", n_runs * n_competitors)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_run_final_seat_shares(
                self._ptr, buf, n_runs * n_competitors, err, _ERR
            ),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_runs * n_competitors * 8), dtype=np.float64).reshape(
            n_runs, n_competitors
        ).copy()

    def run_final_positions(self) -> np.ndarray:
        n_runs, n_competitors, n_dims = self.dims()
        buf = _ffi.new("double[]", n_runs * n_competitors * n_dims)
        err = new_err_buf()
        _check(
            _lib.scs_competition_experiment_run_final_positions(
                self._ptr, buf, n_runs * n_competitors * n_dims, err, _ERR
            ),
            err,
        )
        return np.frombuffer(
            _ffi.buffer(buf, n_runs * n_competitors * n_dims * 8), dtype=np.float64
        ).reshape(n_runs, n_competitors, n_dims).copy()


_SHAPE_DOC = """
    The number of competitors is ``len(strategy_kinds)``.  The number of
    dimensions follows the data and must be 1 or 2.

    Parameters
    ----------
    competitor_positions:
        Either a flat sequence in row-major order (one number per competitor
        for one dimension, ``[x1, y1, x2, y2, ...]`` for two), or a 2D array
        with one row per competitor and one column per dimension.
    strategy_kinds:
        One strategy name per competitor.
    voter_ideals:
        A flat sequence with ``n_dims`` numbers per voter, or a 2D array with
        one row per voter.  The output of ``draw_voters`` can be passed as it
        is.
    competitor_headings:
        Optional starting directions, in the same form and size as
        ``competitor_positions``.
    dist_config:
        A :class:`DistanceConfig`, or ``None`` (the default) for Euclidean
        distance with a weight of 1 on every dimension.  If
        ``salience_weights`` is given it must hold exactly one weight per
        dimension of the data.
    engine_config:
        A :class:`CompetitionEngineConfig`; ``None`` uses the defaults.
"""


def competition_run(
    competitor_positions,
    strategy_kinds,
    voter_ideals,
    competitor_headings=None,
    dist_config: DistanceConfig | None = None,
    engine_config: CompetitionEngineConfig | None = None,
    stream_manager=None,
) -> CompetitionTrace:
    """Run a spatial candidate competition simulation.

    ``strategy_kinds`` entries are ``"sticker"``, ``"hunter"``,
    ``"aggregator"``, ``"predator"`` or ``"hunter_sticker"``.  An
    ``"aggregator"`` moves, in one move, to the average position of the voters
    who currently support it (Laver 2005; Fowler and Laver 2008; Laver and
    Sergenti 2012, ch. 3).  The step size does not apply to it.  An aggregator
    with no supporters stays where it is.
    """
    a = _prepare_competition_args(
        "competition_run", _RUN_STRATEGIES, competitor_positions, strategy_kinds,
        voter_ideals, competitor_headings, dist_config, engine_config,
    )
    mgr = (
        _ffi.NULL
        if stream_manager is None
        else check_stream_manager(stream_manager)._handle()
    )
    err = new_err_buf()
    ptr = _lib.scs_competition_run(
        a["positions"], a["headings"], a["strategies"], a["n_competitors"],
        a["voters"], a["n_voters"], a["n_dims"], a["dist_cfg"], a["engine_cfg"],
        mgr, err, _ERR,
    )
    if ptr == _ffi.NULL:
        raise SCSError(f"scs_competition_run failed: {_ffi_string(err)}")
    return CompetitionTrace(ptr)


def competition_run_experiment(
    competitor_positions,
    strategy_kinds,
    voter_ideals,
    competitor_headings=None,
    dist_config: DistanceConfig | None = None,
    engine_config: CompetitionEngineConfig | None = None,
    master_seed: int = 1,
    num_runs: int = 10,
) -> CompetitionExperiment:
    """Run the same competition several times, each with its own seed.

    ``strategy_kinds`` entries are ``"sticker"``, ``"hunter"``,
    ``"aggregator"`` or ``"predator"`` (``"hunter_sticker"`` is not available
    here).  ``master_seed`` is a single whole number from 0 to 2^53 - 1, from
    which the seed of each run is derived.  ``num_runs`` is a single whole
    number of at least 1.
    """
    master_seed = check_seed(master_seed, "competition_run_experiment", "master_seed")
    num_runs = check_whole(num_runs, "competition_run_experiment", "num_runs", 1, INT_MAX)
    a = _prepare_competition_args(
        "competition_run_experiment", _EXPERIMENT_STRATEGIES, competitor_positions,
        strategy_kinds, voter_ideals, competitor_headings, dist_config, engine_config,
    )
    err = new_err_buf()
    ptr = _lib.scs_competition_run_experiment(
        a["positions"], a["headings"], a["strategies"], a["n_competitors"],
        a["voters"], a["n_voters"], a["n_dims"], a["dist_cfg"], a["engine_cfg"],
        master_seed, num_runs, err, _ERR,
    )
    if ptr == _ffi.NULL:
        raise SCSError(f"scs_competition_run_experiment failed: {_ffi_string(err)}")
    return CompetitionExperiment(ptr)


competition_run.__doc__ += _SHAPE_DOC
competition_run_experiment.__doc__ += _SHAPE_DOC
