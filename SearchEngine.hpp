// SearchEngine.hpp — Le cœur de l'application : relie la base SQLite et l'index.
//
// Au démarrage : lecture de tous les documents dans SQLite, puis construction
// de l'index inversé en mémoire. Chaque recherche utilise l'index (rapide) et,
// pour comparer, la méthode naïve (lente). Chaque publication est enregistrée
// dans SQLite puis ajoutée à l'index immédiatement.
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Database.hpp"
#include "Document.hpp"
#include "InvertedIndex.hpp"
#include "Repository.hpp"

namespace ensab {

struct SearchAnswer {
    SearchResult result;
    double indexMs = 0;       // temps de la recherche avec l'index inversé
    double naiveMs = 0;       // temps de la même recherche par balayage complet
    std::size_t naiveTotal = 0;
    std::string suggestion;   // requête corrigée (« Vouliez-vous dire... ? »), ou ""
};

/// Chronomètre monotone (std::chrono::steady_clock, l'équivalent C++ de
/// clock_gettime(CLOCK_MONOTONIC)) : renvoie des millisecondes.
double nowMs();

class SearchEngine {
public:
    /// Ouvre la base ; si elle est vide, génère `defaultCount` documents.
    SearchEngine(const std::string& dbPath, std::size_t defaultCount);

    /// `compareWithNaive` : refait la même recherche par balayage complet et
    /// chronomètre les deux (utilisé pour les mesures, pas par le site).
    SearchAnswer search(const std::string& query, const std::string& category,
                        std::size_t maxHits, bool logIt, bool compareWithNaive = false);

    /// Les `n` publications les plus récentes (d'une catégorie, ou toutes si "").
    std::vector<const Document*> latest(const std::string& category, std::size_t n) const;

    const Document* document(int id) const;          // copie en mémoire
    std::optional<Document> documentFromDatabase(int id); // relue dans SQLite

    /// Enregistre dans SQLite puis indexe. Renvoie l'id ; `indexMs` (facultatif) = temps d'indexation.
    int publish(Document doc, double* indexMs = nullptr);

    /// Recrée la base avec `count` documents et reconstruit l'index.
    void regenerate(std::size_t count);

    Repository& repository() { return repo_; }
    const InvertedIndex& index() const { return *index_; }
    std::size_t documentCount() const { return docs_.size(); }
    double loadMs() const { return loadMs_; }
    double buildMs() const { return buildMs_; }

private:
    Database db_;
    Repository repo_;
    std::unique_ptr<InvertedIndex> index_;
    std::vector<Document> docs_;    // triés par id
    std::vector<std::string> texts_; // textes indexés (pour la méthode naïve)
    double loadMs_ = 0, buildMs_ = 0;

    void reload();
};

} // namespace ensab
