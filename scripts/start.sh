#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if [[ ! -f .env ]]; then
    echo "ERROR: .env not found. Run: cp .env.example .env" >&2
    exit 1
fi
set -a
# shellcheck source=/dev/null
source .env
set +a

on_exit() {
    local code=$?
    if [[ $code -ne 0 ]]; then
        echo "start.sh failed (exit code $code). Run ./scripts/stop.sh to clean up." >&2
    fi
}
trap on_exit EXIT

exists() { docker ps -a --format '{{.Names}}' | grep -qx "$1"; }

echo "Starting Student Information System..."

# Network and volume (idempotent)
docker network inspect "$NETWORK_NAME" >/dev/null 2>&1 || docker network create "$NETWORK_NAME" >/dev/null
docker volume inspect "$VOLUME_NAME" >/dev/null 2>&1 || docker volume create "$VOLUME_NAME" >/dev/null

# PostgreSQL container
if exists "$DB_CONTAINER"; then
    docker start "$DB_CONTAINER" >/dev/null
else
    docker run -d --name "$DB_CONTAINER" \
        --network "$NETWORK_NAME" \
        -v "$VOLUME_NAME":/var/lib/postgresql/data \
        -e PGDATA=/var/lib/postgresql/data \
        -e POSTGRES_USER="$POSTGRES_USER" \
        -e POSTGRES_PASSWORD="$POSTGRES_PASSWORD" \
        -e POSTGRES_DB="$POSTGRES_DB" \
        postgres:latest >/dev/null
fi

# Wait for readiness (TCP check, so the init-time temp server does not count)
echo "Waiting for PostgreSQL..."
ready=0
for _ in $(seq 1 30); do
    if docker exec "$DB_CONTAINER" pg_isready -h 127.0.0.1 -U "$POSTGRES_USER" -d "$POSTGRES_DB" >/dev/null 2>&1; then
        ready=1
        break
    fi
    sleep 2
done
if [[ $ready -ne 1 ]]; then
    echo "ERROR: PostgreSQL did not become ready in time." >&2
    exit 1
fi
echo "PostgreSQL is ready."

# Application image and container
docker build -t "$APP_IMAGE:latest" .
docker rm -f "$APP_CONTAINER" >/dev/null 2>&1 || true
docker run --name "$APP_CONTAINER" \
    --network "$NETWORK_NAME" \
    -e DB_HOST="$DB_CONTAINER" \
    -e POSTGRES_PORT=5432 \
    -e POSTGRES_USER="$POSTGRES_USER" \
    -e POSTGRES_PASSWORD="$POSTGRES_PASSWORD" \
    -e POSTGRES_DB="$POSTGRES_DB" \
    "$APP_IMAGE:latest"

echo "Start script finished."
