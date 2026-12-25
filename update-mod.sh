#!/bin/zsh
# Updates the zig~zag mod to the latest Vorssaint release:
#   1. fetches Vorssaint's tags,
#   2. replays the mod's commits on the newest stable release,
#   3. tests, builds and installs it into /Applications, keeping settings,
#   4. with --relaunch, reopens Vorssaint.
# If the mod no longer applies cleanly or the tests fail, nothing is installed
# and the branch is left as it was. Options: --force (rebuild even when up to
# date), --skip-tests, --relaunch.
set -euo pipefail
cd "${0:A:h}"

FORCE=0 SKIP_TESTS=0 RELAUNCH=0
for arg in "$@"; do
    case "$arg" in
        --force) FORCE=1 ;;
        --skip-tests) SKIP_TESTS=1 ;;
        --relaunch) RELAUNCH=1 ;;
        *) echo "unknown option: $arg" >&2; exit 2 ;;
    esac
done

notify() { /usr/bin/osascript -e "display notification \"$2\" with title \"$1\"" >/dev/null 2>&1 || true; }
fail() { echo "✗ $1"; notify "zig~zag mod update failed" "$1"; exit 1; }

echo "== $(date '+%Y-%m-%d %H:%M:%S') zig~zag mod update"
branch="$(git rev-parse --abbrev-ref HEAD)"
case "$branch" in
    fullscreen-guard|media-controller|zigzag-mod) ;;
    *) fail "check out the fullscreen-guard or media-controller branch first" ;;
esac
[[ -z "$(git status --porcelain --untracked-files=no)" ]] || fail "the checkout has uncommitted changes"

git fetch --quiet upstream --tags
latest="$(git tag -l 'v[0-9]*' --sort=-v:refname | grep -v -- '-' | head -1)"
base="$(git describe --tags --abbrev=0 --match 'v[0-9]*' HEAD)"
echo "mod is on $base; latest release is $latest"

if [[ "$base" != "$latest" ]]; then
    before="$(git rev-parse HEAD)"
    # From the merge base, not $base: the mod may start a few upstream commits
    # after that release, and those must not be replayed as the mod's own.
    if ! git rebase --quiet "$latest" "$branch"; then
        git rebase --abort || true
        fail "the mod does not apply on $latest yet; still on $base"
    fi
    echo "mod replayed on $latest"
elif (( ! FORCE )); then
    echo "already up to date"
    (( RELAUNCH )) && open -a /Applications/Vorssaint.app || true
    exit 0
fi

if (( ! SKIP_TESTS )); then
    # The suites the mod touches (the island, the feature catalog, Settings).
    if ! ./build.sh --test-suite=notch --test-suite=features --test-suite=settings; then
        [[ -n "${before:-}" ]] && git reset --quiet --hard "$before"
        fail "tests failed on $latest; still on $base"
    fi
fi
./build.sh --install || fail "the build failed; the installed app was not changed"
echo "✓ installed Vorssaint $latest with the zig~zag mod"
notify "Vorssaint updated" "$latest with the zig~zag mod"
(( RELAUNCH )) && open -a /Applications/Vorssaint.app
exit 0
