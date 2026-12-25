#!/bin/zsh
# Builds and runs the full-screen guard's pure core tests.
set -euo pipefail
cd "$(dirname "$0")/../.."
out="$(mktemp -d)/fsg_test"
xcrun clang -O0 -g -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -I Sources/FullscreenGuardCore/include \
    Sources/FullscreenGuardCore/model.c Sources/FullscreenGuardCore/policy.c Sources/FullscreenGuardCore/events.c \
    Tests/FullscreenGuardCore/fsg_test.c -o "$out"
"$out"
xcrun clang -O0 -g -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -I Sources/FullscreenGuardCore/include \
    Sources/FullscreenGuardCore/{model,policy,events,engine}.c \
    Tests/FullscreenGuardCore/engine_test.c -framework CoreFoundation -framework CoreGraphics -o "$out-engine"
"$out-engine"
