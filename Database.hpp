// Database.hpp — Petite surcouche C++ (RAII) autour de l'API C de SQLite.
//
//   Database    : ouvre / ferme la base (sqlite3_open / sqlite3_close).
//   Statement   : requête préparée (sqlite3_prepare_v2, sqlite3_bind_*,
//                 sqlite3_step, sqlite3_finalize appelé automatiquement).
//   Transaction : BEGIN dans le constructeur ; COMMIT si commit() est appelé,
//                 sinon ROLLBACK automatique dans le destructeur (exception...).
#pragma once

#include <stdexcept>
#include <string>

struct sqlite3;
struct sqlite3_stmt;

namespace ensab {

class SqliteError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Statement {
public:
    Statement(sqlite3* db, const char* sql);
    ~Statement();
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement(Statement&& other) noexcept;
    Statement& operator=(Statement&&) = delete;

    // Les paramètres sont numérotés à partir de 1, comme dans SQLite.
    Statement& bind(int index, int value);
    Statement& bind(int index, double value);
    Statement& bind(int index, const std::string& value);
    Statement& bindNull(int index);

    /// Exécute une étape. Vrai s'il y a une ligne à lire, faux si c'est terminé.
    bool step();
    /// Prépare la requête pour une nouvelle exécution (mêmes SQL, nouveaux paramètres).
    void reset();

    int columnInt(int col) const;
    double columnDouble(int col) const;
    std::string columnText(int col) const; // "" si NULL

private:
    sqlite3* db_;
    sqlite3_stmt* stmt_;
};

class Database {
public:
    explicit Database(const std::string& path); // ":memory:" pour une base en mémoire
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void exec(const char* sql);
    Statement prepare(const char* sql) { return Statement(db_, sql); }
    long long lastInsertId() const;

private:
    sqlite3* db_ = nullptr;
};

class Transaction {
public:
    explicit Transaction(Database& db);
    ~Transaction();
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    void commit();

private:
    Database& db_;
    bool done_ = false;
};

} // namespace ensab
