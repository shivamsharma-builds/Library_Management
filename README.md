# Library Management Web App — Crow + Aiven MySQL

A minimal web version of the C++ library-management project using **Crow** for HTTP and **Aiven MySQL** for persistence.

## Features
- Admin login
- Dashboard counts
- Book search/listing
- Add books
- Checkout and return books
- Admin/user list
- REST-style Crow routes
- Minimal responsive frontend
- Parameterized MySQL statements
- `.env` configuration
- TLS/SSL connection to Aiven MySQL

## Requirements
- C++17 compiler
- CMake 3.20+
- MySQL 8.x compatible client development library/headers
- Aiven MySQL service
- Internet access for the first CMake configure (Crow is fetched from GitHub)

## Aiven setup

### 1. Get connection information

In the Aiven Console, open your MySQL service and use its **Connection Information**. Copy the host, port, database, username, and password. Download the Aiven CA certificate (`ca.pem`) from the same connection-information area.

### 2. Configure `.env`

Windows PowerShell:

```powershell
Copy-Item .env.example .env
```

Then edit `.env`:

```env
DB_HOST=mysql-xxxxx.aivencloud.com
DB_PORT=12345
DB_NAME=defaultdb
DB_USER=avnadmin
DB_PASSWORD=YOUR_AIVEN_PASSWORD
DB_SSL_CA=C:\path\to\ca.pem
DB_SSL_VERIFY=true
```

Linux/macOS example:

```env
DB_SSL_CA=/home/you/aiven/ca.pem
```

Do **not** commit `.env` or your CA/private credentials to Git.

### 3. Import the schema into Aiven

From the project directory, use the MySQL client with the Aiven host/port/user/database. For example:

```powershell
mysql --host=mysql-xxxxx.aivencloud.com --port=12345 --user=avnadmin --password --ssl-mode=VERIFY_CA --ssl-ca="C:\path\to\ca.pem" defaultdb < sql/schema.sql
```

If the Aiven CA is not accepted by your local client, use the exact SSL command/options shown by the Aiven Console for your client version.

The schema creates the application tables in the configured database.

### 4. Build in VS Code

Open the `Library_Management` folder in VS Code. In the integrated terminal:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

### 5. Run (this project outputs the executable directly into `build`)

```powershell
.\build\library_web.exe
```

Open:

```text
http://localhost:18080
```

The application itself runs on your PC, while library data is stored in Aiven MySQL.

## Check the Aiven connection

Open this endpoint in your browser:

```text
http://localhost:18080/api/health
```

A successful response contains `"status":"ok"` and `"database":"connected"`.

## Default demo login

- Email: `admin@example.com`
- Password: `admin123`

Change/remove this seed account for a real deployment.

## Important

The original schema uses plaintext passwords. For production, migrate to password hashing (Argon2/bcrypt), secure cookie sessions, CSRF protection, rate limiting, and HTTPS.

## Windows runtime fix

If Windows reports that `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, `libwinpthread-1.dll`, or `libmariadb.dll` is missing, do **not** download random DLL files from the internet. The executable was built with the MSYS2 MinGW toolchain and needs its runtime `bin` directory on `PATH`.

From PowerShell in the project folder, run:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\run.ps1
```

The script automatically uses `C:\msys64\ucrt64\bin` or `C:\msys64\mingw64\bin` if installed.

If you want to run the executable directly, use:

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\mingw64\bin;$env:PATH"
.\build\library_web.exe
```


## Windows rebuild after the frontend-path fix

Open **MSYS2 UCRT64** in this project directory and run:

```bash
rm -rf build
cmake -G "MinGW Makefiles" -S . -B build
cmake --build build
```

Then from PowerShell:

```powershell
powershell.exe -ExecutionPolicy Bypass -File .\run.ps1
```

Open `http://localhost:18080`.
