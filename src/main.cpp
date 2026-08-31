#include <crow.h>
#include <mysql.h>

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <mutex>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

struct Config {
std::string dbHost = "127.0.0.1";
unsigned int dbPort = 3306;
std::string dbName = "DIATM_LIB";
std::string dbUser = "root";
std::string dbPassword;

// Aiven TLS settings.
std::string dbSslCa;
std::string dbSslCert;
std::string dbSslKey;
bool dbSslVerify = true;

std::string appHost = "0.0.0.0";
uint16_t appPort = 18080;

};

static std::string trim(std::string s) {
const char* ws = " \t\r\n";

const auto start = s.find_first_not_of(ws);
if (start == std::string::npos) {
    return "";
}

const auto end = s.find_last_not_of(ws);
return s.substr(start, end - start + 1);

}

static void loadDotEnv(const std::string& path) {
std::ifstream in(path);

if (!in) {
    return;
}

std::string line;

while (std::getline(in, line)) {
    line = trim(line);

    if (line.empty() || line[0] == '#') {
        continue;
    }

    const auto eq = line.find('=');

    if (eq == std::string::npos) {
        continue;
    }

    const std::string key = trim(line.substr(0, eq));
    std::string value = trim(line.substr(eq + 1));

    if (
        value.size() >= 2 &&
        (
            (value.front() == '"' && value.back() == '"') ||
            (value.front() == '\'' && value.back() == '\'')
        )
    ) {
        value = value.substr(1, value.size() - 2);
    }

#ifdef _WIN32
_putenv_s(key.c_str(), value.c_str());
#else
setenv(key.c_str(), value.c_str(), 0);
#endif
}
}

static std::string env(
const char* key,
const std::string& fallback = ""
) {
const char* value = std::getenv(key);
return value ? std::string(value) : fallback;
}

class Database {
public:
explicit Database(const Config& config)
: cfg_(config) {}

struct Row {
    std::vector<std::string> values;
};

std::vector<Row> query(
    const std::string& sql,
    const std::vector<std::string>& params = {}
) {
    MYSQL* conn = connect();

    MYSQL_STMT* stmt = mysql_stmt_init(conn);

    if (!stmt) {
        fail(conn, "mysql_stmt_init failed");
    }

    if (
        mysql_stmt_prepare(
            stmt,
            sql.c_str(),
            static_cast<unsigned long>(sql.size())
        )
    ) {
        const std::string error = mysql_stmt_error(stmt);

        mysql_stmt_close(stmt);
        mysql_close(conn);

        throw std::runtime_error(error);
    }

    bindParams(stmt, params);

    if (mysql_stmt_execute(stmt)) {
        const std::string error = mysql_stmt_error(stmt);

        mysql_stmt_close(stmt);
        mysql_close(conn);

        throw std::runtime_error(error);
    }

    MYSQL_RES* meta = mysql_stmt_result_metadata(stmt);

    // Statement did not return a result set.
    if (!meta) {
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return {};
    }

    const unsigned int columnCount = mysql_num_fields(meta);

    std::vector<std::vector<char>> buffers(
        columnCount,
        std::vector<char>(4096)
    );

    std::vector<unsigned long> lengths(columnCount, 0);
    std::vector<my_bool> isNull(columnCount, 0);
    std::vector<MYSQL_BIND> binds(columnCount);

    std::memset(
        binds.data(),
        0,
        sizeof(MYSQL_BIND) * columnCount
    );

    for (unsigned int i = 0; i < columnCount; ++i) {
        binds[i].buffer_type = MYSQL_TYPE_STRING;
        binds[i].buffer = buffers[i].data();
        binds[i].buffer_length =
            static_cast<unsigned long>(buffers[i].size());
        binds[i].length = &lengths[i];
        binds[i].is_null = &isNull[i];
    }

    if (mysql_stmt_bind_result(stmt, binds.data())) {
        const std::string error = mysql_stmt_error(stmt);

        mysql_free_result(meta);
        mysql_stmt_close(stmt);
        mysql_close(conn);

        throw std::runtime_error(error);
    }

    mysql_stmt_store_result(stmt);

    std::vector<Row> rows;

    while (true) {
        const int rc = mysql_stmt_fetch(stmt);

        if (rc == MYSQL_NO_DATA) {
            break;
        }

        if (rc == 1 || rc == MYSQL_DATA_TRUNCATED) {
            const std::string error = mysql_stmt_error(stmt);

            mysql_free_result(meta);
            mysql_stmt_close(stmt);
            mysql_close(conn);

            throw std::runtime_error(error);
        }

        Row row;

        for (unsigned int i = 0; i < columnCount; ++i) {
            if (isNull[i]) {
                row.values.emplace_back("");
            } else {
                row.values.emplace_back(
                    buffers[i].data(),
                    lengths[i]
                );
            }
        }

        rows.push_back(std::move(row));
    }

    mysql_free_result(meta);
    mysql_stmt_close(stmt);
    mysql_close(conn);

    return rows;
}

void execute(
    const std::string& sql,
    const std::vector<std::string>& params = {}
) {
    MYSQL* conn = connect();

    MYSQL_STMT* stmt = mysql_stmt_init(conn);

    if (!stmt) {
        fail(conn, "mysql_stmt_init failed");
    }

    if (
        mysql_stmt_prepare(
            stmt,
            sql.c_str(),
            static_cast<unsigned long>(sql.size())
        )
    ) {
        const std::string error = mysql_stmt_error(stmt);

        mysql_stmt_close(stmt);
        mysql_close(conn);

        throw std::runtime_error(error);
    }

    bindParams(stmt, params);

    if (mysql_stmt_execute(stmt)) {
        const std::string error = mysql_stmt_error(stmt);

        mysql_stmt_close(stmt);
        mysql_close(conn);

        throw std::runtime_error(error);
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

private:
Config cfg_;

MYSQL* connect() {
    MYSQL* conn = mysql_init(nullptr);

    if (!conn) {
        throw std::runtime_error(
            "MySQL initialization failed"
        );
    }

    if (
        mysql_options(
            conn,
            MYSQL_SET_CHARSET_NAME,
            "utf8mb4"
        )
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Failed to configure UTF-8: " + error
        );
    }

    // ----------------------------------------------------
    // Aiven MySQL TLS
    // ----------------------------------------------------
    //
    // MariaDB Connector/C uses mysql_ssl_set() for the CA,
    // client certificate and client key.
    //
    // Aiven normally only requires the CA for server
    // certificate validation; client cert/key are optional.
    // ----------------------------------------------------

    const char* ca =
        cfg_.dbSslCa.empty()
            ? nullptr
            : cfg_.dbSslCa.c_str();

    const char* cert =
        cfg_.dbSslCert.empty()
            ? nullptr
            : cfg_.dbSslCert.c_str();

    const char* key =
        cfg_.dbSslKey.empty()
            ? nullptr
            : cfg_.dbSslKey.c_str();

    if (
        mysql_ssl_set(
            conn,
            key,
            cert,
            ca,
            nullptr,
            nullptr
        ) != 0
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Failed to configure MySQL TLS: " + error
        );
    }

    // Force TLS.
    my_bool enforceTls = 1;

    if (
        mysql_optionsv(
            conn,
            MYSQL_OPT_SSL_ENFORCE,
            &enforceTls
        ) != 0
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Failed to require MySQL TLS: " + error
        );
    }

    // Verify the server certificate when requested.
    my_bool verifyServer =
        cfg_.dbSslVerify ? 1 : 0;

    if (
        mysql_optionsv(
            conn,
            MYSQL_OPT_SSL_VERIFY_SERVER_CERT,
            &verifyServer
        ) != 0
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Failed to configure TLS verification: " +
            error
        );
    }

    if (
        !cfg_.dbSslCert.empty() &&
        mysql_options(
            conn,
            MYSQL_OPT_SSL_CERT,
            cfg_.dbSslCert.c_str()
        )
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Failed to configure TLS certificate: " +
            error
        );
    }

    if (
        !cfg_.dbSslKey.empty() &&
        mysql_options(
            conn,
            MYSQL_OPT_SSL_KEY,
            cfg_.dbSslKey.c_str()
        )
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Failed to configure TLS key: " +
            error
        );
    }

    if (
        !mysql_real_connect(
            conn,
            cfg_.dbHost.c_str(),
            cfg_.dbUser.c_str(),
            cfg_.dbPassword.c_str(),
            cfg_.dbName.c_str(),
            cfg_.dbPort,
            nullptr,
            CLIENT_SSL
        )
    ) {
        const std::string error = mysql_error(conn);

        mysql_close(conn);

        throw std::runtime_error(
            "Database connection failed: " + error
        );
    }

    return conn;
}

static void bindParams(
    MYSQL_STMT* stmt,
    const std::vector<std::string>& params
) {
    if (params.empty()) {
        return;
    }

    std::vector<MYSQL_BIND> binds(params.size());

    std::memset(
        binds.data(),
        0,
        sizeof(MYSQL_BIND) * binds.size()
    );

    for (size_t i = 0; i < params.size(); ++i) {
        binds[i].buffer_type = MYSQL_TYPE_STRING;
        binds[i].buffer =
            const_cast<char*>(params[i].data());
        binds[i].buffer_length =
            static_cast<unsigned long>(params[i].size());
    }

    if (mysql_stmt_bind_param(
            stmt,
            binds.data()
        )) {
        throw std::runtime_error(
            mysql_stmt_error(stmt)
        );
    }
}

static void fail(
    MYSQL* conn,
    const char* message
) {
    const std::string error = mysql_error(conn);

    mysql_close(conn);

    throw std::runtime_error(
        std::string(message) + ": " + error
    );
}

};

static crow::json::wvalue rowToJson(
const Database::Row& row,
const std::vector<std::string>& keys
) {
crow::json::wvalue output;

for (
    size_t i = 0;
    i < keys.size() && i < row.values.size();
    ++i
) {
    output[keys[i]] = row.values[i];
}

return output;

}

class SessionStore {
std::mutex mutex_;
std::unordered_set<std::string> tokens_;

public:
std::string create() {
std::random_device rd;
std::mt19937_64 generator(rd());

    std::ostringstream stream;
    stream
        << std::hex
        << generator()
        << generator();

    const std::string token = stream.str();

    std::lock_guard<std::mutex> lock(mutex_);

    tokens_.insert(token);

    return token;
}

bool valid(const crow::request& request) {
    const auto token =
        request.get_header_value("X-Session-Token");

    if (token.empty()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    return tokens_.count(token) != 0;
}

};

static crow::response jsonError(
int code,
const std::string& message
) {
crow::json::wvalue json;
json["error"] = message;

crow::response response(code, json);

response.set_header(
    "Content-Type",
    "application/json"
);

return response;

}

int main() {
loadDotEnv(".env");

Config cfg;

cfg.dbHost =
    env("DB_HOST", cfg.dbHost);

cfg.dbPort =
    static_cast<unsigned int>(
        std::stoul(
            env(
                "DB_PORT",
                "3306"
            )
        )
    );

cfg.dbName =
    env("DB_NAME", cfg.dbName);

cfg.dbUser =
    env("DB_USER", cfg.dbUser);

cfg.dbPassword =
    env("DB_PASSWORD");

cfg.dbSslCa =
    env("DB_SSL_CA");

if (cfg.dbSslCa.empty()) {
    const std::filesystem::path bundledCa =
        std::filesystem::path("/app") / "certs" / "ca.pem";

    const std::filesystem::path localCa =
        std::filesystem::path("certs") / "ca.pem";

    if (std::filesystem::exists(bundledCa)) {
        cfg.dbSslCa = bundledCa.string();
    } else if (std::filesystem::exists(localCa)) {
        cfg.dbSslCa = localCa.string();
    }
}

cfg.dbSslCert =
    env("DB_SSL_CERT");

cfg.dbSslKey =
    env("DB_SSL_KEY");

cfg.dbSslVerify =
    env(
        "DB_SSL_VERIFY",
        "true"
    ) != "false";

cfg.appHost =
    env("APP_HOST", cfg.appHost);

cfg.appPort =
    static_cast<uint16_t>(
        std::stoul(
            env(
                "APP_PORT",
                "18080"
            )
        )
    );

Database db(cfg);
SessionStore sessions;

crow::SimpleApp app;

// --------------------------------------------------------
// Frontend
// --------------------------------------------------------

static crow::response serveIndex() {
    std::vector<std::filesystem::path> candidates = {
        std::filesystem::path("/app/public/index.html"),
        std::filesystem::current_path() / "public" / "index.html"
    };

    for (const auto& path : candidates) {
        std::ifstream file(path, std::ios::binary);
        if (file) {
            std::ostringstream contents;
            contents << file.rdbuf();

            crow::response response(contents.str());
            response.set_header(
                "Content-Type",
                "text/html; charset=utf-8"
            );
            return response;
        }
    }

    return jsonError(
        500,
        "Frontend file public/index.html not found"
    );
}

CROW_ROUTE(app, "/")([] {
    return serveIndex();
});

// --------------------------------------------------------
// Health check
// --------------------------------------------------------

CROW_ROUTE(app, "/health")([] {
    crow::json::wvalue json;
    json["status"] = "ok";
    return crow::response{json};
});

CROW_ROUTE(app, "/api/health")([&] {
    try {
        db.query("SELECT 1");

        crow::json::wvalue json;

        json["status"] = "ok";
        json["database"] = "connected";

        return crow::response{json};
    }
    catch (const std::exception& error) {
        return jsonError(
            503,
            error.what()
        );
    }
});

// --------------------------------------------------------
// Login
// --------------------------------------------------------

CROW_ROUTE(app, "/api/login")
    .methods(crow::HTTPMethod::POST)
    ([&](const crow::request& request) {
        try {
            const auto body =
                crow::json::load(request.body);

            if (
                !body ||
                !body.has("email") ||
                !body.has("password")
            ) {
                return jsonError(
                    400,
                    "Email and password are required"
                );
            }

            const std::string email =
                body["email"].s();

            const std::string password =
                body["password"].s();

            const auto rows =
                db.query(
                    "SELECT T_ID, NAME, EMAIL "
                    "FROM administration "
                    "WHERE EMAIL = ? "
                    "AND PASSWORD = ? "
                    "LIMIT 1",
                    {
                        email,
                        password
                    }
                );

            if (rows.empty()) {
                return jsonError(
                    401,
                    "Invalid email or password"
                );
            }

            const std::string token =
                sessions.create();

            crow::json::wvalue output;

            output["token"] = token;

            output["user"] =
                rowToJson(
                    rows[0],
                    {
                        "id",
                        "name",
                        "email"
                    }
                );

            return crow::response{output};
        }
        catch (const std::exception& error) {
            return jsonError(
                500,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Dashboard statistics
// --------------------------------------------------------

CROW_ROUTE(app, "/api/stats")
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto books =
                db.query(
                    "SELECT COUNT(*) FROM books"
                );

            const auto available =
                db.query(
                    "SELECT COUNT(*) FROM available"
                );

            const auto checkedOut =
                db.query(
                    "SELECT COUNT(*) FROM checkout"
                );

            crow::json::wvalue output;

            output["books"] =
                books[0].values[0];

            output["available"] =
                available[0].values[0];

            output["checkedOut"] =
                checkedOut[0].values[0];

            return crow::response{output};
        }
        catch (const std::exception& error) {
            return jsonError(
                500,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Books
// --------------------------------------------------------

CROW_ROUTE(app, "/api/books")
    ([&](const crow::request& request) {
        try {
            const char* query =
                request.url_params.get("q");

            std::vector<Database::Row> rows;

            if (query && *query) {
                const std::string pattern =
                    std::string("%") +
                    query +
                    "%";

                rows =
                    db.query(
                        "SELECT Book_id, Name, Author, ISBN "
                        "FROM books "
                        "WHERE Name LIKE ? "
                        "OR Author LIKE ? "
                        "OR ISBN LIKE ? "
                        "ORDER BY Name",
                        {
                            pattern,
                            pattern,
                            pattern
                        }
                    );
            }
            else {
                rows =
                    db.query(
                        "SELECT Book_id, Name, Author, ISBN "
                        "FROM books "
                        "ORDER BY Name"
                    );
            }

            crow::json::wvalue array =
                crow::json::wvalue::list();

            for (size_t i = 0; i < rows.size(); ++i) {
                array[i] =
                    rowToJson(
                        rows[i],
                        {
                            "id",
                            "name",
                            "author",
                            "isbn"
                        }
                    );
            }

            return crow::response{array};
        }
        catch (const std::exception& error) {
            return jsonError(
                500,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Add book
// --------------------------------------------------------

CROW_ROUTE(app, "/api/books")
    .methods(crow::HTTPMethod::POST)
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto body =
                crow::json::load(request.body);

            if (
                !body ||
                !body.has("id") ||
                !body.has("name") ||
                !body.has("author") ||
                !body.has("isbn")
            ) {
                return jsonError(
                    400,
                    "id, name, author and isbn are required"
                );
            }

            db.execute(
                "INSERT INTO books "
                "(Book_id, Name, Author, ISBN) "
                "VALUES (?, ?, ?, ?)",
                {
                    body["id"].s(),
                    body["name"].s(),
                    body["author"].s(),
                    body["isbn"].s()
                }
            );

            crow::json::wvalue output;

            output["message"] =
                "Book added";

            return crow::response(
                201,
                output
            );
        }
        catch (const std::exception& error) {
            return jsonError(
                400,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Available books
// --------------------------------------------------------

CROW_ROUTE(app, "/api/available")
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto rows =
                db.query(
                    "SELECT Book_id, Name, Author, ISBN "
                    "FROM available "
                    "ORDER BY Name"
                );

            crow::json::wvalue array =
                crow::json::wvalue::list();

            for (size_t i = 0; i < rows.size(); ++i) {
                array[i] =
                    rowToJson(
                        rows[i],
                        {
                            "id",
                            "name",
                            "author",
                            "isbn"
                        }
                    );
            }

            return crow::response{array};
        }
        catch (const std::exception& error) {
            return jsonError(
                500,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Checkout
// --------------------------------------------------------

CROW_ROUTE(app, "/api/checkout")
    .methods(crow::HTTPMethod::POST)
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto body =
                crow::json::load(request.body);

            if (
                !body ||
                !body.has("bookName") ||
                !body.has("userId") ||
                !body.has("dueDate")
            ) {
                return jsonError(
                    400,
                    "bookName, userId and dueDate are required"
                );
            }

            const auto available =
                db.query(
                    "SELECT Book_id "
                    "FROM available "
                    "WHERE Name = ? "
                    "LIMIT 1",
                    {
                        body["bookName"].s()
                    }
                );

            if (available.empty()) {
                return jsonError(
                    409,
                    "That book is not currently available"
                );
            }

            db.execute(
                "INSERT INTO checkout "
                "(Book_name, User_ID, Due_Date) "
                "VALUES (?, ?, ?)",
                {
                    body["bookName"].s(),
                    body["userId"].s(),
                    body["dueDate"].s()
                }
            );

            crow::json::wvalue output;

            output["message"] =
                "Book checked out";

            return crow::response(
                201,
                output
            );
        }
        catch (const std::exception& error) {
            return jsonError(
                400,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Checkout list
// --------------------------------------------------------

CROW_ROUTE(app, "/api/checkout")
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto rows =
                db.query(
                    "SELECT ID, Book_name, User_ID, "
                    "Due_Date, Checked_Out_At "
                    "FROM checkout "
                    "ORDER BY Due_Date"
                );

            crow::json::wvalue array =
                crow::json::wvalue::list();

            for (size_t i = 0; i < rows.size(); ++i) {
                array[i] =
                    rowToJson(
                        rows[i],
                        {
                            "id",
                            "bookName",
                            "userId",
                            "dueDate",
                            "checkedOutAt"
                        }
                    );
            }

            return crow::response{array};
        }
        catch (const std::exception& error) {
            return jsonError(
                500,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Return book
// --------------------------------------------------------

CROW_ROUTE(app, "/api/return")
    .methods(crow::HTTPMethod::POST)
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto body =
                crow::json::load(request.body);

            if (
                !body ||
                !body.has("checkoutId")
            ) {
                return jsonError(
                    400,
                    "checkoutId is required"
                );
            }

            const auto rows =
                db.query(
                    "SELECT Book_name, User_ID "
                    "FROM checkout "
                    "WHERE ID = ? "
                    "LIMIT 1",
                    {
                        body["checkoutId"].s()
                    }
                );

            if (rows.empty()) {
                return jsonError(
                    404,
                    "Checkout record not found"
                );
            }

            db.execute(
                "INSERT INTO return_book "
                "(Book_name, User_ID) "
                "VALUES (?, ?)",
                {
                    rows[0].values[0],
                    rows[0].values[1]
                }
            );

            db.execute(
                "DELETE FROM checkout "
                "WHERE ID = ?",
                {
                    body["checkoutId"].s()
                }
            );

            crow::json::wvalue output;

            output["message"] =
                "Book returned";

            return crow::response{output};
        }
        catch (const std::exception& error) {
            return jsonError(
                400,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Administrators
// --------------------------------------------------------

CROW_ROUTE(app, "/api/admins")
    ([&](const crow::request& request) {
        if (!sessions.valid(request)) {
            return jsonError(
                401,
                "Login required"
            );
        }

        try {
            const auto rows =
                db.query(
                    "SELECT T_ID, NAME, EMAIL "
                    "FROM administration "
                    "ORDER BY NAME"
                );

            crow::json::wvalue array =
                crow::json::wvalue::list();

            for (size_t i = 0; i < rows.size(); ++i) {
                array[i] =
                    rowToJson(
                        rows[i],
                        {
                            "id",
                            "name",
                            "email"
                        }
                    );
            }

            return crow::response{array};
        }
        catch (const std::exception& error) {
            return jsonError(
                500,
                error.what()
            );
        }
    });

// --------------------------------------------------------
// Start server
// --------------------------------------------------------

CROW_LOG_INFO
    << "Library Management Web Application";

CROW_LOG_INFO
    << "Listening on "
    << cfg.appHost
    << ":"
    << cfg.appPort;

app
    .bindaddr(cfg.appHost)
    .port(cfg.appPort)
    .multithreaded()
    .run();

return 0;

}
