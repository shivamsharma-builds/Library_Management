# SnapDeploy

Build using the included Dockerfile.

Container port: 18080

Environment variables:
DB_HOST=mysql-shivam-techroumer3-01cb.i.aivencloud.com
DB_PORT=26306
DB_NAME=DIATM_LIB
DB_USER=avnadmin
DB_PASSWORD=<Aiven password>
DB_SSL=true

Optional:
DB_SSL_CA=/app/certs/ca.pem
DB_SSL_VERIFY=true

The application serves `/app/public/index.html` directly and exposes `/health`
for a lightweight platform health check. `/api/health` checks the database.

Do not run database_recreate.sql automatically during deployment.
