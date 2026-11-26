#include "InvertedIndex.hpp"

#include <algorithm>
#include <cmath>

#include "Tokenizer.hpp"

namespace ensab {

InvertedIndex::InvertedIndex(std::size_t initialBuckets) : dict_(initialBuckets) {}

void InvertedIndex::addPosting(std::vector<Posting>& list, int docId) {
    // Cas courant : le terme réapparaît dans le document en cours -> tf + 1.
    if (!list.empty() && list.back().docId == docId) {
        ++list.back().tf;
        return;
    }
    // Les documents arrivent par docId croissant : ajout en fin, O(1) amorti
    // (std::vector double sa capacité quand il est plein).
    if (list.empty() || list.back().docId < docId) {
        list.push_back({docId, 1});
        ++postingCount_;
        return;
    }
    // Ordre quelconque : recherche dichotomique de la position, puis insertion.
    auto it = std::lower_bound(list.begin(), list.end(), docId,
                               [](const Posting& p, int id) { return p.docId < id; });
    if (it != list.end() && it->docId == docId) {
        ++it->tf;
        return;
    }
    list.insert(it, {docId, 1});
    ++postingCount_;
}

std::size_t InvertedIndex::addDocument(int docId, std::string_view text) {
    const std::vector<std::string> terms = Tokenizer::tokenize(text);
    for (const std::string& term : terms)
        addPosting(dict_.getOrInsert(term), docId); // hachage : O(1) en moyenne
    ++docCount_;
    return terms.size();
}

SearchResult InvertedIndex::search(std::string_view query, std::size_t maxHits,
                                   const std::function<bool(int)>& keep) const {
    SearchResult result;

    // 1. Normaliser la requête exactement comme les documents.
    std::vector<const std::vector<Posting>*> lists;
    for (std::string& term : Tokenizer::tokenize(query)) {
        if (std::find(result.terms.begin(), result.terms.end(), term) != result.terms.end())
            continue; // terme répété dans la requête
        const std::vector<Posting>* list = dict_.find(term);
        if (list)
            lists.push_back(list);
        else
            result.unknownTerms.push_back(term);
        result.terms.push_back(std::move(term));
    }
    // Recherche ET : un seul terme absent suffit pour qu'aucun document ne réponde.
    if (lists.empty() || !result.unknownTerms.empty())
        return result;

    // 2. Partir de la liste la plus courte : elle borne le nombre de candidats.
    std::sort(lists.begin(), lists.end(),
              [](const auto* a, const auto* b) { return a->size() < b->size(); });

    const double n = static_cast<double>(docCount_);
    auto idf = [n](std::size_t df) { return std::log(n / static_cast<double>(df)); };

    std::vector<SearchHit> candidates;
    candidates.reserve(lists[0]->size());
    const double idf0 = idf(lists[0]->size());
    for (const Posting& p : *lists[0])
        if (!keep || keep(p.docId))
            candidates.push_back({p.docId, p.tf * idf0});

    // 3. Intersection : chaque candidat est cherché par dichotomie dans les autres
    //    listes ; le curseur ne recule jamais car tout est trié par docId.
    for (std::size_t k = 1; k < lists.size() && !candidates.empty(); ++k) {
        const std::vector<Posting>& list = *lists[k];
        const double w = idf(list.size());
        std::size_t kept = 0;
        auto cursor = list.begin();
        for (const SearchHit& c : candidates) {
            cursor = std::lower_bound(cursor, list.end(), c.docId,
                                      [](const Posting& p, int id) { return p.docId < id; });
            if (cursor == list.end())
                break;
            if (cursor->docId == c.docId)
                candidates[kept++] = {c.docId, c.score + cursor->tf * w};
        }
        candidates.resize(kept);
    }

    // 4. Classer par score décroissant (à score égal : le plus récent d'abord).
    result.total = candidates.size();
    const std::size_t keepCount = std::min(maxHits, candidates.size());
    auto byScore = [](const SearchHit& a, const SearchHit& b) {
        return a.score != b.score ? a.score > b.score : a.docId > b.docId;
    };
    std::partial_sort(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(keepCount),
                      candidates.end(), byScore);
    candidates.resize(keepCount);
    result.hits = std::move(candidates);
    return result;
}

std::size_t editDistance(const std::string& a, const std::string& b, std::size_t limit) {
    const std::size_t la = a.size(), lb = b.size();
    if ((la > lb ? la - lb : lb - la) > limit)
        return limit + 1;
    std::vector<std::size_t> prev(lb + 1), cur(lb + 1);
    for (std::size_t j = 0; j <= lb; ++j)
        prev[j] = j;
    for (std::size_t i = 1; i <= la; ++i) {
        cur[0] = i;
        std::size_t rowMin = cur[0];
        for (std::size_t j = 1; j <= lb; ++j) {
            const std::size_t cost = a[i - 1] == b[j - 1] ? 0 : 1;
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + cost});
            rowMin = std::min(rowMin, cur[j]);
        }
        if (rowMin > limit)
            return limit + 1; // inutile de continuer
        std::swap(prev, cur);
    }
    return prev[lb];
}

std::string InvertedIndex::suggest(const std::string& term) const {
    if (term.size() < 3)
        return "";
    const std::size_t limit = term.size() <= 4 ? 1 : 2;
    std::string best;
    std::size_t bestDist = limit + 1, bestDf = 0;
    dict_.forEach([&](const std::string& word, const std::vector<Posting>& list) {
        const std::size_t d = editDistance(term, word, limit);
        if (d < bestDist || (d == bestDist && d <= limit && list.size() > bestDf)) {
            best = word;
            bestDist = d;
            bestDf = list.size();
        }
    });
    return bestDist <= limit ? best : "";
}

std::size_t InvertedIndex::docFreq(const std::string& term) const {
    const std::vector<Posting>* list = dict_.find(term);
    return list ? list->size() : 0;
}

std::size_t InvertedIndex::memoryBytes() const {
    std::size_t total = sizeof(*this) + dict_.structureBytes();
    dict_.forEach([&](const std::string& word, const std::vector<Posting>& list) {
        total += word.capacity() + list.capacity() * sizeof(Posting);
    });
    return total;
}

} // namespace ensab
