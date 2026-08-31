# SnapDeploy deployment

This package is prepared for a Linux/container deployment.

## Build

Docker automatically runs:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Start

```text
./build/library_web
```

The application listens on:

```text
0.0.0.0:18080
```

Configure the deployment platform to expose/container-forward port **18080**.

## Database

The application uses MySQL/MariaDB. Set these environment variables in SnapDeploy:

- `DB_HOST`
- `DB_PORT`
- `DB_NAME`
- `DB_USER`
- `DB_PASSWORD`
- `DB_SSL`

Use the actual Aiven password as a secret. The ZIP intentionally does not include `.env`.

## Database recreation

`database_recreate.sql` can be imported separately into the Aiven database when a clean
schema/seed reset is required. Do not automatically run it on every deployment because it
drops the application's tables.

## Important

The project is compiled for Linux in the Docker image; do not upload the Windows
`build/library_web.exe` from your local machine.

## Health check

A simple HTTP check can target:

```text
/
```

on port `18080`.
