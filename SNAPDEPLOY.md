# SnapDeploy deployment

Deploy this directory with its Dockerfile.

## Container port
18080

## Environment variables
Set these in SnapDeploy:

DB_HOST=mysql-shivam-techroumer3-01cb.i.aivencloud.com
DB_PORT=26306
DB_NAME=DIATM_LIB
DB_USER=avnadmin
DB_PASSWORD=<Aiven password>
DB_SSL=true

Optional:
DB_SSL_CA=/app/certs/ca.pem
DB_SSL_VERIFY=true

Do not commit the real password.

## Health
- `/health` is a lightweight container health endpoint.
- `/api/health` checks the Aiven database connection.

## Database
The application connects to the existing Aiven MySQL database.
Do not run `database_recreate.sql` automatically during deployment.

## Frontend
The application serves `/app/public/index.html` directly, avoiding dependence
on the process working directory or Crow Mustache template lookup.
