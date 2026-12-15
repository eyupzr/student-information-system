#!/usr/bin/env bash
# Build the image and run the unit and integration tests inside the project network.
# The database must be running (./scripts/start.sh).
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

trap 'echo "test.sh failed." >&2' ERR

if [[ ! -f .env ]]; then
    echo "ERROR: .env not found. Run: cp .env.example .env" >&2
    exit 1
fi
set -a
# shellcheck source=/dev/null
source .env
set +a

if ! docker ps --format '{{.Names}}' | grep -qx "$DB_CONTAINER"; then
    echo "ERROR: database container is not running. Run ./scripts/start.sh first." >&2
    exit 1
fi

docker build -t "$APP_IMAGE:latest" .

for suite in unit integration; do
    echo "== $suite tests =="
    docker run --rm \
        --network "$NETWORK_NAME" \
        -e DB_HOST="$DB_CONTAINER" \
        -e POSTGRES_PORT=5432 \
        -e POSTGRES_USER="$POSTGRES_USER" \
        -e POSTGRES_PASSWORD="$POSTGRES_PASSWORD" \
        -e POSTGRES_DB="$POSTGRES_DB" \
        --entrypoint ./build/sis_tests \
        "$APP_IMAGE:latest" "$suite"
done

echo "All tests passed."
