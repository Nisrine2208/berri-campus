// InvertedIndex.hpp — Index inversé : terme -> liste des documents qui le contiennent.
//
// Le dictionnaire des termes est notre HashTable (djb2 + chaînage).
// Chaque terme possède une liste de « postings » {docId, tf} triée par docId.
// La recherche est conjonctive (ET) et les résultats sont classés par TF-IDF.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "HashTable.hpp"

namespace ensab {

struct Posting {
    int docId = 0;
    std::uint32_t tf = 0; // nombre d'occurrences du terme dans le document
};

struct SearchHit {
    int docId = 0;
    double score = 0.0; // pertinence TF-IDF
};

struct SearchResult {
    std::size_t total = 0;                 // nombre total de documents trouvés
    std::vector<SearchHit> hits;           // les meilleurs, triés par score décroissant
    std::vector<std::string> terms;        // termes de la requête après normalisation
    std::vector<std::string> unknownTerms; // termes absents de l'index
};

class InvertedIndex {
public:
    explicit InvertedIndex(std::size_t initialBuckets = 1024);

    /// Indexe un document. Renvoie le nombre de termes indexés.
    std::size_t addDocument(int docId, std::string_view text);

    /// Documents contenant TOUS les termes de `query`, classés par TF-IDF.
    /// `keep` (facultatif) filtre les documents (ex. une seule catégorie).
    /// Au plus `maxHits` résultats sont renvoyés, mais `total` les compte tous.
    SearchResult search(std::string_view query, std::size_t maxHits,
                        const std::function<bool(int)>& keep = nullptr) const;

    /// Terme connu le plus proche (distance d'édition <= 2), ou "" si aucun.
    /// Sert au « Vouliez-vous dire... ? ».
    std::string suggest(const std::string& term) const;

    std::size_t docFreq(const std::string& term) const;
    std::size_t documentCount() const noexcept { return docCount_; }
    std::size_t termCount() const noexcept { return dict_.size(); }
    std::size_t postingCount() const noexcept { return postingCount_; }
    const HashTable<std::string, std::vector<Posting>>& dictionary() const noexcept { return dict_; }

    /// Estimation de la mémoire occupée, en octets.
    std::size_t memoryBytes() const;

private:
    HashTable<std::string, std::vector<Posting>> dict_;
    std::size_t docCount_ = 0;
    std::size_t postingCount_ = 0;

    void addPosting(std::vector<Posting>& list, int docId);
};

/// Distance de Levenshtein (nombre minimal d'insertions, suppressions,
/// substitutions), arrêtée dès qu'elle dépasse `limit`.
std::size_t editDistance(const std::string& a, const std::string& b, std::size_t limit);

} // namespace ensab
