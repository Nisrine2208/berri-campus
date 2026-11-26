#include "SearchEngine.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <functional>
#include <iostream>

#include "DataGenerator.hpp"
#include "NaiveSearch.hpp"

namespace ensab {

double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

namespace {

std::string today() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[16];
    std::strftime(buf, sizeof buf, "%Y-%m-%d", &tm);
    return buf;
}

} // namespace

SearchEngine::SearchEngine(const std::string& dbPath, std::size_t defaultCount)
    : db_(dbPath), repo_(db_) {
    repo_.createSchema();
    if (repo_.countDocuments() == 0) {
        std::cout << "Base vide : génération de " << defaultCount << " publications...\n";
        repo_.replaceAll(generateDocuments(defaultCount));
    }
    reload();
}

void SearchEngine::reload() {
    double t0 = nowMs();
    docs_ = repo_.loadAll(); // SELECT ... ORDER BY id
    loadMs_ = nowMs() - t0;

    t0 = nowMs();
    index_ = std::make_unique<InvertedIndex>();
    texts_.clear();
    texts_.reserve(docs_.size());
    for (const Document& d : docs_) {
        texts_.push_back(d.searchableText());
        index_->addDocument(d.id, texts_.back());
    }
    buildMs_ = nowMs() - t0;
    std::cout << "Index construit : " << docs_.size() << " publications, " << index_->termCount()
              << " termes, en " << static_cast<int>(buildMs_) << " ms (lecture SQLite : "
              << static_cast<int>(loadMs_) << " ms)\n";
}

const Document* SearchEngine::document(int id) const {
    auto it = std::lower_bound(docs_.begin(), docs_.end(), id,
                               [](const Document& d, int v) { return d.id < v; });
    return it != docs_.end() && it->id == id ? &*it : nullptr;
}

std::optional<Document> SearchEngine::documentFromDatabase(int id) { return repo_.find(id); }

SearchAnswer SearchEngine::search(const std::string& query, const std::string& category,
                                  std::size_t maxHits, bool logIt, bool compareWithNaive) {
    SearchAnswer answer;
    std::function<bool(int)> keepId;
    std::function<bool(std::size_t)> keepPos;
    if (!category.empty()) {
        keepId = [this, &category](int id) {
            const Document* d = document(id);
            return d && d->type == category;
        };
        keepPos = [this, &category](std::size_t i) { return docs_[i].type == category; };
    }

    double t0 = nowMs();
    answer.result = index_->search(query, maxHits, keepId);
    answer.indexMs = nowMs() - t0;

    if (compareWithNaive) {
        t0 = nowMs();
        answer.naiveTotal = naiveSearch(texts_, query, keepPos);
        answer.naiveMs = nowMs() - t0;
    }

    // « Vouliez-vous dire... ? » : on remplace chaque terme inconnu par le plus proche.
    if (!answer.result.unknownTerms.empty()) {
        std::string corrected;
        bool changed = false;
        for (const std::string& term : answer.result.terms) {
            const bool unknown = std::find(answer.result.unknownTerms.begin(), answer.result.unknownTerms.end(),
                                           term) != answer.result.unknownTerms.end();
            std::string replacement = unknown ? index_->suggest(term) : term;
            if (unknown && !replacement.empty())
                changed = true;
            if (!replacement.empty())
                corrected += (corrected.empty() ? "" : " ") + replacement;
        }
        if (changed)
            answer.suggestion = corrected;
    }

    if (logIt)
        repo_.logSearch(query, category, answer.result.total, answer.indexMs);
    return answer;
}

std::vector<const Document*> SearchEngine::latest(const std::string& category, std::size_t n) const {
    std::vector<const Document*> out;
    for (auto it = docs_.rbegin(); it != docs_.rend() && out.size() < n; ++it)
        if (category.empty() || it->type == category)
            out.push_back(&*it);
    return out;
}

int SearchEngine::publish(Document doc, double* indexMs) {
    doc.date = today();
    doc.id = repo_.insert(doc); // INSERT dans une transaction
    const double t0 = nowMs();
    texts_.push_back(doc.searchableText());
    index_->addDocument(doc.id, texts_.back()); // indexé tout de suite
    if (indexMs)
        *indexMs = nowMs() - t0;
    docs_.push_back(std::move(doc));
    return docs_.back().id;
}

void SearchEngine::regenerate(std::size_t count) {
    std::cout << "Génération de " << count << " publications...\n";
    repo_.replaceAll(generateDocuments(count));
    reload();
}

} // namespace ensab
