#!/usr/bin/env bash
set -euo pipefail
# Canonical RC12.87 build also publishes the server hash whitelist/identity.
exec "${PYTHON:-python3}" "$(dirname "$0")/../tools/build_zig.py" "$@"
