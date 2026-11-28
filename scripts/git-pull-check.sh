#!/bin/sh
set -eu

git pull "$@"
cd "$(git rev-parse --show-toplevel)"
exec sh scripts/check-local.sh
