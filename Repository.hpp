// Repository.hpp — Toutes les requêtes SQL de l'application, au même endroit.
//
// Tables :
//   filieres(code PK, nom, cycle)
//   documents(id PK, type, titre, contenu, filiere -> filieres.code, auteur, lieu, date_pub)
//   search_log(id PK, requete, categorie, nb_resultats, duree_ms, date)
#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "Database.hpp"
#include "Document.hpp"

namespace ensab {

class Repository {
public:
    explicit Repository(Database& db) : db_(db) {}

    /// Crée les tables (si besoin) et remplit la table des filières.
    void createSchema();

    std::size_t countDocuments();

    /// Remplace tous les documents, dans UNE transaction (ROLLBACK si erreur).
    /// `oneTransaction = false` : une transaction implicite par INSERT (pour les mesures).
    void replaceAll(const std::vector<Document>& docs, bool oneTransaction = true);

    /// Ajoute un document et renvoie son identifiant.
    int insert(const Document& doc);

    std::vector<Document> loadAll();          // triés par id
    std::optional<Document> find(int id);

    void logSearch(const std::string& query, const std::string& category,
                   std::size_t results, double ms);
    std::vector<std::pair<std::string, int>> topSearches(int limit);
    std::vector<std::pair<std::string, int>> countByType();
    std::vector<std::pair<std::string, int>> countByFiliere();

    /// Référence pour les mesures : recherche SQL « LIKE '%mot%' » (ET).
    std::size_t likeSearchCount(const std::string& query);

private:
    Database& db_;
};

} // namespace ensab
