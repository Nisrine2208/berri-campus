#include "Database.hpp"

#include <sqlite3.h>

namespace ensab {

// ---------- Statement ----------

Statement::Statement(sqlite3* db, const char* sql) : db_(db), stmt_(nullptr) {
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt_, nullptr) != SQLITE_OK)
        throw SqliteError(std::string("prepare : ") + sqlite3_errmsg(db_) + "\n  SQL : " + sql);
}

Statement::~Statement() {
    sqlite3_finalize(stmt_); // accepte nullptr
}

Statement::Statement(Statement&& other) noexcept : db_(other.db_), stmt_(other.stmt_) {
    other.stmt_ = nullptr;
}

Statement& Statement::bind(int index, int value) {
    sqlite3_bind_int(stmt_, index, value);
    return *this;
}

Statement& Statement::bind(int index, double value) {
    sqlite3_bind_double(stmt_, index, value);
    return *this;
}

Statement& Statement::bind(int index, const std::string& value) {
    sqlite3_bind_text(stmt_, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT);
    return *this;
}

Statement& Statement::bindNull(int index) {
    sqlite3_bind_null(stmt_, index);
    return *this;
}

bool Statement::step() {
    const int rc = sqlite3_step(stmt_);
    if (rc == SQLITE_ROW)
        return true;
    if (rc == SQLITE_DONE)
        return false;
    throw SqliteError(std::string("step : ") + sqlite3_errmsg(db_));
}

void Statement::reset() {
    sqlite3_reset(stmt_);
    sqlite3_clear_bindings(stmt_);
}

int Statement::columnInt(int col) const { return sqlite3_column_int(stmt_, col); }

double Statement::columnDouble(int col) const { return sqlite3_column_double(stmt_, col); }

std::string Statement::columnText(int col) const {
    const unsigned char* text = sqlite3_column_text(stmt_, col);
    return text ? std::string(reinterpret_cast<const char*>(text)) : std::string();
}

// ---------- Database ----------

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        std::string msg = db_ ? sqlite3_errmsg(db_) : "mémoire insuffisante";
        sqlite3_close(db_);
        throw SqliteError("Ouverture de " + path + " impossible : " + msg);
    }
    exec("PRAGMA foreign_keys = ON;");
}

Database::~Database() { sqlite3_close(db_); }

void Database::exec(const char* sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "erreur inconnue";
        sqlite3_free(err);
        throw SqliteError(msg + "\n  SQL : " + sql);
    }
}

long long Database::lastInsertId() const { return sqlite3_last_insert_rowid(db_); }

// ---------- Transaction ----------

Transaction::Transaction(Database& db) : db_(db) { db_.exec("BEGIN;"); }

void Transaction::commit() {
    db_.exec("COMMIT;");
    done_ = true;
}

Transaction::~Transaction() {
    if (!done_) {
        try {
            db_.exec("ROLLBACK;"); // annule tout ce qui a été fait depuis BEGIN
        } catch (...) {
            // un destructeur ne doit jamais laisser sortir d'exception
        }
    }
}

} // namespace ensab
