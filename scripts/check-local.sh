#!/bin/sh
set -u

status=0
if make coverage; then
    echo "Tests and coverage passed."
else
    echo "Tests or coverage failed. See the coverage output above." >&2
    status=1
fi
if make lint; then
    echo "Lint passed."
else
    echo "Lint failed." >&2
    status=1
fi
exit "$status"
