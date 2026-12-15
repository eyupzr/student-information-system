# User Manual

All commands are run from the project folder. Start the system first with `./scripts/start.sh`.

## Commands

| Command | Description |
|---|---|
| `./sis add --id N --name NAME --surname SURNAME --dept DEPT --email EMAIL` | Add a student (all options required) |
| `./sis list` | List all students ordered by ID |
| `./sis update --id N [--name ..] [--surname ..] [--dept ..] [--email ..]` | Change one or more fields |
| `./sis delete --id N` | Delete a student |
| `./sis help` | Show usage |

## Example session

    ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
    ./sis list
    ./sis update --id 1001 --email ali.yilmaz@school.edu
    ./sis delete --id 1001

## Input rules
- ID: positive whole number, at most 9 digits, unique.
- Name and surname: letters, spaces, `-` and `'`, up to 50 characters.
- Department: letters, digits, spaces, `-` and `&`, up to 50 characters.
- Email: one `@`, a dot in the domain, no spaces, unique.
- Wrap values with spaces in quotes: `--dept "Computer Science"`.

## Messages and exit codes

| Exit code | Meaning |
|---|---|
| 0 | Success |
| 1 | Runtime error (student not found, duplicate id/email, database unreachable) |
| 2 | Usage or validation error (bad option, invalid value) |

Every add, update and delete runs in a database transaction: if something fails, nothing is
changed (rollback).

## Logging
Operations and errors are logged to the terminal (stderr) with a timestamp, for example
`2026-12-15 21:30:00 [INFO] added student id=1001`. Set `LOG_FILE=/path/file.log` to also
append the log to a file.

## Scripts

| Script | Purpose |
|---|---|
| `./scripts/start.sh` | Create network and volume, start PostgreSQL, wait, build and initialise |
| `./scripts/stop.sh` | Remove containers and network (data stays in the volume) |
| `./scripts/reset.sh [-y]` | Remove containers, network and the data volume |
| `./scripts/status.sh` | Show containers, network, volume and database state |
| `./scripts/test.sh` | Run unit and integration tests |
| `./scripts/push.sh [version]` | Push the image to Docker Hub (run `docker login` first) |

## Troubleshooting
- "cannot connect to the database": run `./scripts/status.sh` and `./scripts/start.sh`.
- "database container is not running": run `./scripts/start.sh`.
