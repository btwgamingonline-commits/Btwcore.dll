#!/usr/bin/env bash
set -euo pipefail
# Canonical unified build; candidate only unless --publish-current is explicitly supplied.
exec "${PYTHON:-python3}" "$(dirname "$0")/../tools/build_zig.py" "$@"
