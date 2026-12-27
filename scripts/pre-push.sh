#!/usr/bin/env bash
# pre-push.sh — pre-push hook that runs the full check suite when code changed.
#
# Install:
#   cp scripts/pre-push.sh .git/hooks/pre-push && chmod +x .git/hooks/pre-push
#
# Skip for a single push (use sparingly):
#   git push --no-verify
#
# The check runs when the commits being pushed change anything that
# check-all.sh tests: the C++ core and C API (src/, include/, tests/,
# CMakeLists.txt), the bindings (r/, python/), the Shiny app (app/) or the
# check scripts themselves (scripts/, lint.sh). It is skipped for pushes that change only documents.
#
# The hook always checks the checkout it runs in, with that checkout's own
# build/ and include/. It sets SCS_LIB_PATH and SCS_INCLUDE_PATH itself, so a
# value exported by a shell profile (for example the main checkout's build/
# while pushing from a git worktree) cannot make it test another library.

set -euo pipefail

ROOT="$(git rev-parse --show-toplevel)"
cd "$ROOT"

# Collect all commits being pushed (stdin format: <local-ref> <local-sha> <remote-ref> <remote-sha>)
CHANGED_CODE=0
CODE_PATHS='^(src|include|tests|r|python|scripts|app)/|^(CMakeLists\.txt|lint\.sh)$'
while read -r local_ref local_sha remote_ref remote_sha; do
  # remote_sha is all-zeros when the remote branch doesn't exist yet.
  if [[ "$remote_sha" == "0000000000000000000000000000000000000000" ]]; then
    BASE="$(git rev-list --max-parents=0 "$local_sha")"
  else
    BASE="$remote_sha"
  fi

  # Not grep -q: it exits at the first match, git diff then dies of SIGPIPE on
  # a long file list, and pipefail turns that into "no match" (skipped checks).
  if git diff --name-only "$BASE" "$local_sha" 2>/dev/null | grep -E "$CODE_PATHS" >/dev/null; then
    CHANGED_CODE=1
    break
  fi
done

if [[ $CHANGED_CODE -eq 0 ]]; then
  exit 0  # only documents changed; skip the check
fi

export SCS_LIB_PATH="$ROOT/build"
export SCS_INCLUDE_PATH="$ROOT/include"

echo "pre-push: code files changed — running full check suite."
echo "pre-push: checking $ROOT with its own build/."
echo "pre-push: (skip with: git push --no-verify)"
echo ""

if ! "$ROOT/scripts/check-all.sh"; then
  echo "" >&2
  echo "pre-push: checks FAILED. Fix the errors above before pushing." >&2
  echo "pre-push: to bypass (use sparingly): git push --no-verify" >&2
  exit 1
fi

# check-all runs pkgdown and mkdocs, which rewrite tracked trees under r/docs and
# docs/site. That would leave the working tree dirty after an otherwise good
# push. Restore those paths from the index and drop stray untracked outputs
# there so the hook only *verifies* site builds. To commit regenerated docs,
# run ./scripts/check-all.sh, commit r/docs and/or docs/site, then push.
echo ""
echo "pre-push: restoring r/docs and docs/site to match index (sites were verified)."
git restore r/docs docs/site
git clean -fdq -- r/docs docs/site 2>/dev/null || true
