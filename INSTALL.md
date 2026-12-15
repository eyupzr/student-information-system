# Installation Guide

## Requirements
- Ubuntu 22.04 (or WSL2 with Ubuntu)
- Git
- Docker (the user must be allowed to run `docker` without sudo)
- Optional: ShellCheck (`sudo apt install shellcheck`) to lint the scripts

Docker without sudo:

    sudo usermod -aG docker $USER

Log out and log in again afterwards.

## Install and run

1. Clone the repository:

       git clone https://github.com/eyupzr/student-information-system.git
       cd student-information-system

2. Create your environment file and edit it:

       cp .env.example .env
       nano .env

   Set `POSTGRES_PASSWORD` (letters and digits only) and `DOCKERHUB_USER`.

3. Start the system (creates the network and volume, starts PostgreSQL, waits for it,
   builds the application image and creates the table):

       ./scripts/start.sh

   The script is idempotent: running it again is safe.

4. Check the state:

       ./scripts/status.sh

5. Try the application:

       ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
       ./sis list

6. Run the tests:

       ./scripts/test.sh

7. Stop the system (data is kept in the volume):

       ./scripts/stop.sh

   Remove everything including the data:

       ./scripts/reset.sh

## Using the published image

    docker pull eyupzr/sis-project-app:v1.0

The image needs a reachable PostgreSQL server. Set `DB_HOST`, `POSTGRES_USER`,
`POSTGRES_PASSWORD` and `POSTGRES_DB` when you run it.

## Troubleshooting
- `permission denied` from docker: see "Docker without sudo" above.
- `.env not found`: run `cp .env.example .env`.
- `cannot connect to the database`: run `./scripts/status.sh`, then `./scripts/start.sh`.
- Start over from scratch: `./scripts/reset.sh -y && ./scripts/start.sh`.
