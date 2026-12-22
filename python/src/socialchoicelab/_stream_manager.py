"""StreamManager: reproducible pseudo-random number streams.

Wraps the ``SCS_StreamManager`` C handle. All PRNG calls go through named
streams derived from a single master seed, enabling full reproducibility.
Registering the stream names first protects against a mistyped name; see
:meth:`StreamManager.register`.

A seed is a single whole number from 0 to 2**53 - 1 (9007199254740991), the
same range as in the R package. A stream name is a single non-empty string;
it is passed to the library as UTF-8. Anything else raises ``ValueError``
with a message that states the value that was passed.

Typical usage::

    with StreamManager(master_seed=42, stream_names=["voters", "alts"]) as sm:
        x = sm.uniform_real("voters", -1.0, 1.0)
        n = sm.uniform_int("alts", 0, 4)

The class implements the context-manager protocol for deterministic cleanup
and also registers a ``__del__`` guard as a safety net.
"""

from __future__ import annotations

from socialchoicelab._checks import (
    MAX_WHOLE,
    check_seed,
    check_stream_name,
    check_stream_names,
    check_whole,
)
from socialchoicelab._error import SCSError, _check, new_err_buf
from socialchoicelab._loader import _ffi, _lib

__all__ = ["StreamManager"]

_ERR_BUF_SIZE = 512


class StreamManager:
    """Wraps an ``SCS_StreamManager`` opaque handle.

    All PRNG draws go through named streams derived from a single master
    seed, enabling exact reproducibility.

    Parameters
    ----------
    master_seed:
        Master seed for all streams: a single whole number from 0 to
        2**53 - 1. An ``int``, a NumPy integer or a float with a whole
        value is accepted; a ``bool`` or a ``str`` is not.
    stream_names:
        Optional stream names to register immediately after creation: a
        list of non-empty strings, or one string for one name. ``None``
        (the default) registers none.
    """

    def __init__(
        self, master_seed: int, stream_names: list[str] | str | None = None
    ) -> None:
        seed = check_seed(master_seed, "StreamManager", "master_seed")
        if stream_names is not None:
            check_stream_names(stream_names)
        err = new_err_buf()
        ptr = _lib.scs_stream_manager_create(seed, err, _ERR_BUF_SIZE)
        if ptr == _ffi.NULL:
            from socialchoicelab._error import _ffi_string
            raise SCSError(
                f"scs_stream_manager_create failed: {_ffi_string(err)}"
            )
        self._ptr = ptr
        self._destroyed = False
        if stream_names is not None:
            self.register(stream_names)

    def __del__(self) -> None:
        self._destroy()

    def __enter__(self) -> "StreamManager":
        return self

    def __exit__(self, *_) -> None:
        self._destroy()

    def _destroy(self) -> None:
        if not self._destroyed and self._ptr != _ffi.NULL:
            _lib.scs_stream_manager_destroy(self._ptr)
            self._ptr = _ffi.NULL
            self._destroyed = True

    # ------------------------------------------------------------------
    # Stream management
    # ------------------------------------------------------------------

    def register(self, stream_names: list[str] | str) -> "StreamManager":
        """Register allowed stream names.

        Once any names are registered, every function that takes a stream
        name (the draw methods, profile generators, voter sampling and
        ``tie_break="random"``) accepts only registered names, and any other
        name raises an error that names it. If no names are registered, any
        name is accepted. Each call replaces the names registered before.

        Parameters
        ----------
        stream_names:
            One or more non-empty stream names: a list of strings, or one
            string for one name. An empty list is an error, so the
            registered names cannot be removed by accident.

        Returns
        -------
        self
        """
        encoded = check_stream_names(stream_names)
        bufs = [_ffi.new("char[]", s) for s in encoded]  # keep alive until C call returns
        arr = _ffi.new("const char *[]", bufs)
        err = new_err_buf()
        _check(_lib.scs_register_streams(self._ptr, arr, len(encoded), err, _ERR_BUF_SIZE), err)
        return self

    def reset_all(self, master_seed: int) -> "StreamManager":
        """Reset all streams with a new master seed.

        Parameters
        ----------
        master_seed:
            New master seed: a single whole number from 0 to 2**53 - 1.

        Returns
        -------
        self
        """
        seed = check_seed(master_seed, "reset_all", "master_seed")
        err = new_err_buf()
        _check(_lib.scs_reset_all(self._ptr, seed, err, _ERR_BUF_SIZE), err)
        return self

    def reset_stream(self, stream_name: str, seed: int) -> "StreamManager":
        """Reset a single named stream to a new seed.

        Parameters
        ----------
        stream_name:
            Name of the stream to reset.
        seed:
            New seed for this stream: a single whole number from 0 to
            2**53 - 1.

        Returns
        -------
        self
        """
        name = check_stream_name(stream_name)
        seed = check_seed(seed, "reset_stream", "seed")
        err = new_err_buf()
        _check(
            _lib.scs_reset_stream(self._ptr, name, seed, err, _ERR_BUF_SIZE),
            err,
        )
        return self

    def skip(self, stream_name: str, n: int) -> "StreamManager":
        """Discard *n* values from a named stream.

        Parameters
        ----------
        stream_name:
            The stream to advance.
        n:
            Number of draws to discard: a single whole number from 0 to
            2**53 - 1.

        Returns
        -------
        self
        """
        name = check_stream_name(stream_name)
        n = check_whole(n, "skip", "n", 0, MAX_WHOLE)
        err = new_err_buf()
        _check(
            _lib.scs_skip(self._ptr, name, n, err, _ERR_BUF_SIZE),
            err,
        )
        return self

    # ------------------------------------------------------------------
    # PRNG draw methods
    # ------------------------------------------------------------------

    def uniform_real(self, stream_name: str, min: float = 0.0, max: float = 1.0) -> float:
        """Draw a uniform real number in [min, max).

        Parameters
        ----------
        stream_name:
            Named stream to draw from.
        min:
            Lower bound (inclusive).
        max:
            Upper bound (exclusive).

        Returns
        -------
        float
        """
        out = _ffi.new("double *")
        err = new_err_buf()
        _check(
            _lib.scs_uniform_real(
                self._ptr, check_stream_name(stream_name), float(min), float(max), out, err, _ERR_BUF_SIZE
            ),
            err,
        )
        return float(out[0])

    def normal(self, stream_name: str, mean: float = 0.0, stddev: float = 1.0) -> float:
        """Draw a normal variate N(mean, stddev²).

        Parameters
        ----------
        stream_name:
            Named stream to draw from.
        mean:
            Distribution mean.
        stddev:
            Distribution standard deviation (must be > 0).

        Returns
        -------
        float
        """
        out = _ffi.new("double *")
        err = new_err_buf()
        _check(
            _lib.scs_normal(
                self._ptr, check_stream_name(stream_name), float(mean), float(stddev), out, err, _ERR_BUF_SIZE
            ),
            err,
        )
        return float(out[0])

    def bernoulli(self, stream_name: str, probability: float) -> bool:
        """Draw a Bernoulli(probability) variate.

        Parameters
        ----------
        stream_name:
            Named stream to draw from.
        probability:
            Success probability in [0, 1].

        Returns
        -------
        bool
        """
        out = _ffi.new("int *")
        err = new_err_buf()
        _check(
            _lib.scs_bernoulli(
                self._ptr, check_stream_name(stream_name), float(probability), out, err, _ERR_BUF_SIZE
            ),
            err,
        )
        return bool(out[0])

    def uniform_int(self, stream_name: str, min: int, max: int) -> int:
        """Draw a uniform integer in [min, max] (inclusive on both ends).

        Parameters
        ----------
        stream_name:
            Named stream to draw from.
        min:
            Lower bound (inclusive): a single whole number from
            -(2**53 - 1) to 2**53 - 1.
        max:
            Upper bound (inclusive): the same range, with ``min <= max``.

        Returns
        -------
        int
        """
        name = check_stream_name(stream_name)
        min = check_whole(min, "uniform_int", "min", -MAX_WHOLE, MAX_WHOLE)
        max = check_whole(max, "uniform_int", "max", -MAX_WHOLE, MAX_WHOLE)
        out = _ffi.new("int64_t *")
        err = new_err_buf()
        _check(
            _lib.scs_uniform_int(
                self._ptr, name, min, max, out, err, _ERR_BUF_SIZE
            ),
            err,
        )
        return int(out[0])

    def uniform_choice(self, stream_name: str, n: int) -> int:
        """Draw a uniform choice index in [0, n).

        Parameters
        ----------
        stream_name:
            Named stream to draw from.
        n:
            Number of choices: a single whole number from 1 to 2**53 - 1.

        Returns
        -------
        int
            Index in ``[0, n)``.
        """
        name = check_stream_name(stream_name)
        n = check_whole(n, "uniform_choice", "n", 1, MAX_WHOLE)
        out = _ffi.new("int64_t *")
        err = new_err_buf()
        _check(
            _lib.scs_uniform_choice(
                self._ptr, name, n, out, err, _ERR_BUF_SIZE
            ),
            err,
        )
        return int(out[0])

    # ------------------------------------------------------------------
    # Internal accessor used by other binding modules
    # ------------------------------------------------------------------

    def _handle(self):
        """Return the raw cffi SCS_StreamManager* pointer."""
        return self._ptr
