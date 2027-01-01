#!/bin/sh
# Builds the patched source tree: upstream Mesa (the "mesa" submodule) plus every file in patches/, in number order.
#
#   scripts/apply.sh [folder]            creates the tree (default: src-patched) and stops at the first patch that fails
#   scripts/apply.sh --check [commit]    tries every patch on another Mesa commit or tag, and only reports
#
# The folder a patch is in does not matter for the order: only its number does. To drop a patch, delete its file.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
check=0
if [ "${1:-}" = --check ]; then check=1; shift; fi

if [ ! -e "$root/mesa/.git" ]; then
  git -C "$root" submodule update --init --depth 1 mesa
fi
m=$root/mesa
if [ $check = 1 ]; then
  rev=${1:-HEAD}
  tree=$(mktemp -d)/mesa
  trap 'git -C "$m" worktree remove --force "$tree" 2>/dev/null || true; rmdir "$(dirname "$tree")" 2>/dev/null || true' EXIT
  trap 'exit 130' INT TERM HUP
else
  rev=HEAD
  tree=${1:-$root/src-patched}
  case $tree in /*) ;; *) tree=$PWD/$tree ;; esac
  if [ -e "$tree" ]; then
    echo "$tree already exists. If you have no changes to keep there, remove it with:" >&2
    echo "  git -C \"$m\" worktree remove --force \"$tree\"" >&2
    exit 1
  fi
fi
git -C "$m" worktree prune
git -C "$m" worktree add --quiet --detach "$tree" "$rev"
# git am needs an identity for the commits, which only exist in this tree
t() { git -C "$tree" -c user.name=mesa-framboesa -c user.email=mesa-framboesa@localhost -c commit.gpgsign=false "$@"; }

ok=0 merged=0 failed=0
for p in $(cd "$root/patches" && find . -name '*.patch' | sed 's|.*/\([^/]*\)$|\1 &|' | sort | cut -d' ' -f2); do
  p=${p#./}
  before=$(t rev-parse HEAD)
  if t am --quiet -3 "$root/patches/$p" >"$tree.log" 2>&1; then
    if [ "$(t rev-parse HEAD)" = "$before" ]; then
      echo "already in Mesa: patches/$p  (delete it)"; merged=$((merged + 1))
    else
      ok=$((ok + 1))
    fi
  else
    t am --abort >/dev/null 2>&1 || true
    echo "does not apply:  patches/$p"; failed=$((failed + 1))
    if [ $check = 0 ]; then
      cat "$tree.log" >&2; rm -f "$tree.log"
      echo "Stopped. The tree in $tree has the patches before this one." >&2
      exit 1
    fi
  fi
done
rm -f "$tree.log"
echo "Mesa $(git -C "$m" rev-parse --short=11 "$rev"): $ok applied, $merged already in Mesa, $failed failed"
[ $check = 1 ] || echo "Source tree: $tree"
[ $failed = 0 ]
