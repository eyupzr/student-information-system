# Student Information System

## Project Description
A C++ command-line application for managing
student information using PostgreSQL and Docker.

## Features
- Add student
- List students
- Update student
- Delete student

## Technologies
- C++
- PostgreSQL
- Docker
- Bash
- Git and GitHub

## Project Status
Week 2 - Docker and Bash orchestration done (start.sh, stop.sh, status.sh). Application features in progress.# student-information-system

## Branch Strategy
- `main`: stable releases
- `develop`: integration branch
- `feature/*`: one branch per feature, merged via Pull Request

## Docker Hub
Application image: https://hub.docker.com/r/eyupzr/sis-project-app

## Quick Start
```bash
cp .env.example .env     # edit the password first
./scripts/start.sh       # network, volume, PostgreSQL, application
./scripts/status.sh      # show state
./scripts/stop.sh        # remove containers and network (volume is kept)
```
