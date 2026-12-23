"""Every public signature must match the shared table (review package F19).

``signatures.tsv`` lists every public function and method of the R and the
Python package: its name, its arguments in order, and each default. The same
file is kept in ``r/tests/testthat/`` and here, and the R test
``test_signature_table.R`` reads its copy. A row marked ``both`` is one
signature that R and Python share. A row marked ``r`` or ``python`` exists in
one language only, or differs, and must carry a note that says why.

So a new difference between the languages fails here and in R: the changed
signature no longer matches its ``both`` row. To change a signature on
purpose, change it in both languages and edit both copies of the table.

How a signature is written in the table:

- ``name=default`` for an argument with a default, ``name`` without.
- ``NULL`` stands for R's ``NULL`` and Python's ``None``.
- An R default that only builds a default configuration, such as
  ``make_loss_config()``, is written ``NULL``: Python's ``None`` means the
  same there.
- Numbers are written the same way in both (``1``, ``0.5``, ``1e-08``),
  text in double quotes, a vector or tuple as ``[a, b]``.
- ``Class()`` is the constructor, ``Class.method`` a method.
"""

from __future__ import annotations

import dataclasses
import inspect
from pathlib import Path

import socialchoicelab
import socialchoicelab.plots

_HERE = Path(__file__).resolve().parent
_TABLE = _HERE / "signatures.tsv"
_R_TABLE = _HERE.parents[1] / "r" / "tests" / "testthat" / "signatures.tsv"


def _value(v) -> str:
    if v is None:
        return "NULL"
    if isinstance(v, bool):
        return "TRUE" if v else "FALSE"
    if isinstance(v, (int, float)):
        return "%.15g" % v
    if isinstance(v, str):
        return '"' + v + '"'
    if isinstance(v, (tuple, list)):
        return "[" + ", ".join(_value(x) for x in v) + "]"
    if v is dataclasses.MISSING or type(v).__name__ == "_HAS_DEFAULT_FACTORY_CLASS":
        return "<default>"
    return repr(v)


def _args(fn, drop_self: bool) -> str:
    out = []
    for name, p in inspect.signature(fn).parameters.items():
        if drop_self and name == "self":
            continue
        if p.kind is inspect.Parameter.KEYWORD_ONLY:
            name = "*" + name
        out.append(name if p.default is inspect.Parameter.empty else f"{name}={_value(p.default)}")
    return ", ".join(out)


def python_signatures() -> dict[str, str]:
    """name -> arguments, for everything public in the Python package."""
    rows: dict[str, str] = {}
    names = {n: getattr(socialchoicelab, n) for n in dir(socialchoicelab) if not n.startswith("_")}
    for n in socialchoicelab.plots.__all__:
        names.setdefault(n, getattr(socialchoicelab.plots, n))
    for n, obj in names.items():
        if not getattr(obj, "__module__", "").startswith("socialchoicelab"):
            continue
        if inspect.isclass(obj):
            if issubclass(obj, Exception):
                rows[f"{n}()"] = "<exception>"
                continue
            rows[f"{n}()"] = _args(obj, drop_self=False)
            for m, f in vars(obj).items():
                if m.startswith("_") or not inspect.isfunction(f):
                    continue
                rows[f"{n}.{m}"] = _args(f, drop_self=True)
        elif inspect.isfunction(obj):
            rows[n] = _args(obj, drop_self=False)
    return rows


def _read_table(path: Path) -> list[tuple[str, str, str, str]]:
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        lang, name, args, note = (line.split("\t") + ["", ""])[:4]
        rows.append((lang, name, args, note))
    return rows


def test_every_python_signature_matches_the_table():
    table = {name: args for lang, name, args, _ in _read_table(_TABLE) if lang in ("both", "python")}
    live = python_signatures()
    assert sorted(live) == sorted(table), (
        "The public names of the Python package differ from signatures.tsv. "
        f"Not in the table: {sorted(set(live) - set(table))}. "
        f"In the table but not in the package: {sorted(set(table) - set(live))}."
    )
    wrong = {n: (live[n], table[n]) for n in live if live[n] != table[n]}
    assert not wrong, (
        "These Python signatures differ from signatures.tsv (package, table): "
        f"{wrong}. R and Python must share one signature: change both "
        "languages and both copies of the table."
    )


def test_a_row_for_one_language_says_why():
    rows = _read_table(_TABLE)
    assert rows, "signatures.tsv is empty"
    for lang, name, _, note in rows:
        assert lang in ("both", "r", "python"), f"{name}: unknown language mark {lang!r}"
        if lang != "both":
            assert note.strip(), f"{name} is marked {lang!r} but has no note that says why."
    both = [name for lang, name, _, _ in rows if lang == "both"]
    assert len(both) == len(set(both)), "a name is listed twice as 'both'"


def test_the_two_copies_of_the_table_are_the_same():
    # The R copy is not there when the Python package is tested on its own.
    if not _R_TABLE.exists():
        import pytest

        pytest.skip("the R package folder is not next to the Python package")
    assert _TABLE.read_bytes() == _R_TABLE.read_bytes(), (
        "python/tests/signatures.tsv and r/tests/testthat/signatures.tsv "
        "differ. Edit both copies together."
    )


if __name__ == "__main__":  # print the live Python signatures, one per line
    for _name, _a in sorted(python_signatures().items()):
        print(f"{_name}\t{_a}")
