#!/usr/bin/env bash
# Remove containers, network AND the database volume (all data is lost).
# Usage: ./scripts/reset.sh [-y]
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

trap 'echo "reset.sh failed." >&2' ERR

if [[ ! -f .env ]]; then
    echo "ERROR: .env not found. Run: cp .env.example .env" >&2
    exit 1
fi
set -a
# shellcheck source=/dev/null
source .env
set +a

if [[ "${1:-}" != "-y" ]]; then
    read -r -p "This deletes ALL data (volume '$VOLUME_NAME'). Continue? [y/N] " answer
    if [[ ! "$answer" =~ ^[yY]$ ]]; then
        echo "Aborted."
        exit 0
    fi
fi

echo "Resetting Student Information System..."

for name in "$APP_CONTAINER" "$DB_CONTAINER"; do
    if docker ps -a --format '{{.Names}}' | grep -qx "$name"; then
        docker rm -f "$name" >/dev/null
        echo "Removed container: $name"
    fi
done

if docker network inspect "$NETWORK_NAME" >/dev/null 2>&1; then
    docker network rm "$NETWORK_NAME" >/dev/null
    echo "Removed network: $NETWORK_NAME"
fi

if docker volume inspect "$VOLUME_NAME" >/dev/null 2>&1; then
    docker volume rm "$VOLUME_NAME" >/dev/null
    echo "Removed volume: $VOLUME_NAME"
fi

echo "Reset complete."
