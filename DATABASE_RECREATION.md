# Library Management — Complete Database Recreation

## Database
MySQL/MariaDB database:
`DIATM_LIB`

The included `database_recreate.sql`:
1. Creates `DIATM_LIB` if needed.
2. Drops the application's view and tables.
3. Recreates the schema found in the project.
4. Adds the default administrator if it was not already defined by the source.
5. Adds sample books so the application is populated.

## Recreate on Windows

From PowerShell in this project directory:

```powershell
powershell -ExecutionPolicy Bypass -File .\recreate_database.ps1
```

The script will prompt for the Aiven MySQL password.

## Important

This is a destructive reset of the application's tables. It cannot recover historical
records that are not present in the uploaded project.

After recreating the database, start the application with:

```powershell
powershell -ExecutionPolicy Bypass -File .\run.ps1
```

Then open:

`http://localhost:18080`
