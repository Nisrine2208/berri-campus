#include "Repository.hpp"

#include "Tokenizer.hpp"

namespace ensab {

void Repository::createSchema() {
    db_.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS filieres (
            code  TEXT PRIMARY KEY,
            nom   TEXT NOT NULL,
            cycle TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS documents (
            id       INTEGER PRIMARY KEY,
            type     TEXT NOT NULL CHECK (type IN
                       ('faq','evenement','stage','covoiturage','logement','objet','cours')),
            titre    TEXT NOT NULL,
            contenu  TEXT NOT NULL,
            filiere  TEXT REFERENCES filieres(code),
            auteur   TEXT NOT NULL,
            lieu     TEXT NOT NULL DEFAULT '',
            date_pub TEXT NOT NULL
        );
        CREATE INDEX IF NOT EXISTS idx_documents_type ON documents(type);
        CREATE TABLE IF NOT EXISTS search_log (
            id           INTEGER PRIMARY KEY AUTOINCREMENT,
            requete      TEXT NOT NULL,
            categorie    TEXT NOT NULL DEFAULT '',
            nb_resultats INTEGER NOT NULL,
            duree_ms     REAL NOT NULL,
            date         TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
        );
    )SQL");

    Transaction tx(db_);
    Statement st = db_.prepare("INSERT OR IGNORE INTO filieres(code, nom, cycle) VALUES (?, ?, ?);");
    for (const Filiere& f : filieres()) {
        st.bind(1, f.code).bind(2, f.name).bind(3, f.cycle);
        st.step();
        st.reset();
    }
    tx.commit();
}

std::size_t Repository::countDocuments() {
    Statement st = db_.prepare("SELECT COUNT(*) FROM documents;");
    return st.step() ? static_cast<std::size_t>(st.columnInt(0)) : 0;
}

namespace {

void bindDocument(Statement& st, const Document& d, int firstIndex) {
    st.bind(firstIndex, d.type)
        .bind(firstIndex + 1, d.title)
        .bind(firstIndex + 2, d.body);
    if (d.filiere.empty())
        st.bindNull(firstIndex + 3);
    else
        st.bind(firstIndex + 3, d.filiere);
    st.bind(firstIndex + 4, d.author)
        .bind(firstIndex + 5, d.place)
        .bind(firstIndex + 6, d.date);
}

Document readDocument(const Statement& st) {
    Document d;
    d.id = st.columnInt(0);
    d.type = st.columnText(1);
    d.title = st.columnText(2);
    d.body = st.columnText(3);
    d.filiere = st.columnText(4);
    d.author = st.columnText(5);
    d.place = st.columnText(6);
    d.date = st.columnText(7);
    return d;
}

constexpr const char* kSelectColumns =
    "SELECT id, type, titre, contenu, filiere, auteur, lieu, date_pub FROM documents";

} // namespace

void Repository::replaceAll(const std::vector<Document>& docs, bool oneTransaction) {
    const char* sql =
        "INSERT INTO documents(id, type, titre, contenu, filiere, auteur, lieu, date_pub) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
    if (!oneTransaction) {
        db_.exec("DELETE FROM documents;");
        Statement st = db_.prepare(sql);
        for (const Document& d : docs) {
            st.bind(1, d.id);
            bindDocument(st, d, 2);
            st.step(); // chaque INSERT est validé séparément sur le disque
            st.reset();
        }
        return;
    }
    Transaction tx(db_); // BEGIN
    db_.exec("DELETE FROM documents;");
    Statement st = db_.prepare(sql);
    for (const Document& d : docs) {
        st.bind(1, d.id);
        bindDocument(st, d, 2);
        st.step(); // une erreur lève une exception -> ROLLBACK automatique
        st.reset();
    }
    tx.commit(); // COMMIT : tout est écrit d'un coup
}

int Repository::insert(const Document& doc) {
    Transaction tx(db_);
    Statement st = db_.prepare(
        "INSERT INTO documents(type, titre, contenu, filiere, auteur, lieu, date_pub) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);");
    bindDocument(st, doc, 1);
    st.step();
    const int id = static_cast<int>(db_.lastInsertId());
    tx.commit();
    return id;
}

std::vector<Document> Repository::loadAll() {
    std::vector<Document> docs;
    Statement st = db_.prepare((std::string(kSelectColumns) + " ORDER BY id;").c_str());
    while (st.step())
        docs.push_back(readDocument(st));
    return docs;
}

std::optional<Document> Repository::find(int id) {
    Statement st = db_.prepare((std::string(kSelectColumns) + " WHERE id = ?;").c_str());
    st.bind(1, id);
    if (st.step())
        return readDocument(st);
    return std::nullopt;
}

void Repository::logSearch(const std::string& query, const std::string& category,
                           std::size_t results, double ms) {
    Statement st = db_.prepare(
        "INSERT INTO search_log(requete, categorie, nb_resultats, duree_ms) VALUES (?, ?, ?, ?);");
    st.bind(1, query).bind(2, category).bind(3, static_cast<int>(results)).bind(4, ms);
    st.step();
}

std::vector<std::pair<std::string, int>> Repository::topSearches(int limit) {
    std::vector<std::pair<std::string, int>> out;
    Statement st = db_.prepare(
        "SELECT requete, COUNT(*) AS n FROM search_log "
        "GROUP BY requete ORDER BY n DESC, MAX(id) DESC LIMIT ?;");
    st.bind(1, limit);
    while (st.step())
        out.emplace_back(st.columnText(0), st.columnInt(1));
    return out;
}

std::vector<std::pair<std::string, int>> Repository::countByType() {
    std::vector<std::pair<std::string, int>> out;
    Statement st = db_.prepare("SELECT type, COUNT(*) FROM documents GROUP BY type;");
    while (st.step())
        out.emplace_back(st.columnText(0), st.columnInt(1));
    return out;
}

std::vector<std::pair<std::string, int>> Repository::countByFiliere() {
    std::vector<std::pair<std::string, int>> out;
    // Jointure : nom complet de la filière depuis la table filieres.
    Statement st = db_.prepare(
        "SELECT f.nom, COUNT(d.id) FROM filieres f "
        "LEFT JOIN documents d ON d.filiere = f.code "
        "GROUP BY f.code ORDER BY COUNT(d.id) DESC;");
    while (st.step())
        out.emplace_back(st.columnText(0), st.columnInt(1));
    return out;
}

std::size_t Repository::likeSearchCount(const std::string& query) {
    const std::vector<std::string> terms = Tokenizer::tokenize(query);
    if (terms.empty())
        return 0;
    std::string sql = "SELECT COUNT(*) FROM documents WHERE 1";
    for (std::size_t i = 0; i < terms.size(); ++i)
        sql += " AND (titre || ' ' || contenu || ' ' || lieu) LIKE ?";
    Statement st = db_.prepare(sql.c_str());
    for (std::size_t i = 0; i < terms.size(); ++i)
        st.bind(static_cast<int>(i) + 1, "%" + terms[i] + "%");
    return st.step() ? static_cast<std::size_t>(st.columnInt(0)) : 0;
}

} // namespace ensab
