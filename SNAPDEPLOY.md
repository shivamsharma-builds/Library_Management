# SnapDeploy deployment

## Container
Deploy this directory using its Dockerfile.

## Port
Expose **18080**.

## Environment variables
Set these in SnapDeploy's environment/secrets UI:

- `DB_HOST`
- `DB_PORT`
- `DB_NAME`
- `DB_USER`
- `DB_PASSWORD`
- `DB_SSL`
- `PORT=18080`

Do not commit the real Aiven password.

## Database
The existing Aiven MySQL/MariaDB database remains external and persistent.
`database_recreate.sql` is for a deliberate database reset/import; do not run it
automatically during every deployment because it drops the application tables.

## Local test
Build with MSYS2 UCRT64 using:

cmake -G "MinGW Makefiles" -S . -B build
cmake --build build

Then run `run.ps1`.

## Deployment start
The Docker image runs `/app/start.sh`.


## Dependency fix
The Docker build installs `git` because `CMakeLists.txt` uses CMake FetchContent
to clone the Crow dependency during the Linux build.
