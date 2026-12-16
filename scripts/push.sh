#!/usr/bin/env bash
# Tag and push the application image to Docker Hub.
# Usage: ./scripts/push.sh [version]      (default version: v1.0)
# Run "docker login -u <user>" first.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

trap 'echo "push.sh failed." >&2' ERR

if [[ ! -f .env ]]; then
    echo "ERROR: .env not found. Run: cp .env.example .env" >&2
    exit 1
fi
set -a
# shellcheck source=/dev/null
source .env
set +a

VERSION="${1:-v1.0}"

echo "Building $APP_IMAGE:latest ..."
docker build -t "$APP_IMAGE:latest" .

docker tag "$APP_IMAGE:latest" "$APP_IMAGE:$VERSION"

echo "Pushing $APP_IMAGE:$VERSION and $APP_IMAGE:latest ..."
docker push "$APP_IMAGE:$VERSION"
docker push "$APP_IMAGE:latest"

echo "Pushed. https://hub.docker.com/r/$APP_IMAGE"
