#!/bin/sh
set -eu

cd "$(dirname "$0")"

# Build a temporary .env from deployment environment variables so the existing
# application configuration works unchanged. No secrets are stored in the image.
if [ -n "${DB_HOST:-}" ]; then
  cat > .env.runtime <<EOF
DB_HOST=${DB_HOST}
DB_PORT=${DB_PORT:-26306}
DB_NAME=${DB_NAME:-DIATM_LIB}
DB_USER=${DB_USER:-avnadmin}
DB_PASSWORD=${DB_PASSWORD:-}
DB_SSL=${DB_SSL:-true}
EOF
  # The application must be configured to read .env.runtime if it does not read
  # environment variables directly. This file exists only for the running process.
fi

exec ./build/library_web
