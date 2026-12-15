# Student Information System

A C++ command-line application for managing student records. It runs in Docker containers,
stores data in PostgreSQL and is orchestrated with Bash scripts (no Docker Compose).

## Features
- Add, list, update and delete students (ID, name, surname, department, email)
- PostgreSQL access with libpqxx; every change runs in a transaction (commit / rollback)
- Input validation with clear error messages
- Logging of operations and errors
- Unit and integration tests, GitHub Actions CI

## Architecture
- Container 1: official `postgres` image, data stored in a named volume
- Container 2: C++ application built from the project `Dockerfile`
- A private Docker bridge network connects the two containers
- Bash scripts: `start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `test.sh`, `push.sh`

## Quick Start
```bash
cp .env.example .env     # edit the password and Docker Hub user first
./scripts/start.sh
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./scripts/stop.sh
```

See [INSTALL.md](INSTALL.md) for installation and [MANUAL.md](MANUAL.md) for all commands.

## Tests
```bash
./scripts/test.sh        # unit and integration tests inside the project network
```

## Docker Hub
Application image: https://hub.docker.com/r/eyupzr/sis-project-app

```bash
docker pull eyupzr/sis-project-app:v1.0
```

## Continuous Integration
GitHub Actions (`.github/workflows/ci.yml`) lints the scripts, builds the project, runs the
tests against a PostgreSQL service and builds the Docker image.

## Project Structure
```
include/    header files (validation, logging, CLI helpers, repository)
src/        main.cpp and the PostgreSQL repository
tests/      unit and integration tests
scripts/    start, stop, reset, status, test and push scripts
sis         wrapper that runs CLI commands in a container
Dockerfile  application image
```

## Branch Strategy
- `main`: stable releases
- `develop`: integration branch
- `feature/*`: one branch per feature, merged via Pull Request

## Project Status
Version 1.0: CRUD, transactions, validation, logging, tests, CI, Docker Hub image and
documentation are complete.
