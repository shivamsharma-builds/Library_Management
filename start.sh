#!/bin/sh
set -eu

cd "$(dirname "$0")"

export LD_LIBRARY_PATH="/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"

exec ./build/library_web
