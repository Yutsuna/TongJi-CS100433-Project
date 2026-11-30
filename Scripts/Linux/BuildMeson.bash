#!/usr/bin/env bash
set -euo pipefail

readonly REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
readonly ENGINE_SCRIPTS="$REPO_ROOT/ThirdParty/LumenEngine/Scripts"

export LUMEN_REPO_ROOT="$REPO_ROOT"
exec "$ENGINE_SCRIPTS/Linux/BuildMeson.bash" "$@"
