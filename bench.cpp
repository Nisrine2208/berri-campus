// bench.cpp — Étape 3 : mesures de performance.
//
// Pour chaque taille N : génération SQLite, chargement + construction de
// l'index, puis temps moyen d'une requête pour 3 méthodes :
//   - index inversé (notre structure),
//   - recherche naïve (relit tous les textes),
//   - SQL LIKE '%mot%'.
// Chaque mesure est répétée ; on garde la médiane (robuste aux perturbations).
// Chronomètre : std::chrono::steady_clock (monotone, comme CLOCK_MONOTONIC).
// Sortie CSV sur la sortie standard, progression sur la sortie d'erreur.
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "DataGenerator.hpp"
#include "Database.hpp"
#include "InvertedIndex.hpp"
#include "NaiveSearch.hpp"
#include "Repository.hpp"
#include "SearchEngine.hpp"

using namespace ensab;

namespace {

const char* const kQueries[] = {"stage data", "covoiturage Casablanca", "colocation gare", "certificat scolarite",
                                "Aero Club robots", "examen machine learning", "calculatrice", "tournoi football",
                                "logement Settat", "stage aeronautique Nouaceur"};
constexpr int kReps = 7;

template <class F>
double medianMs(int reps, F&& f) {
    std::vector<double> t;
    for (int i = 0; i < reps; ++i) {
        const double t0 = nowMs();
        f();
        t.push_back(nowMs() - t0);
    }
    std::sort(t.begin(), t.end());
    return t[t.size() / 2];
}

} // namespace

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "build/bench.db";
    const std::size_t nq = sizeof kQueries / sizeof kQueries[0];

    // 1) Effet des transactions : 500 insertions avec / sans BEGIN ... COMMIT.
    {
        const auto docs = generateDocuments(500);
        double without, with;
        {
            std::remove(path.c_str());
            Database db(path);
            Repository repo(db);
            repo.createSchema();
            const double t0 = nowMs();
            repo.replaceAll(docs, false);
            without = nowMs() - t0;
        }
        {
            std::remove(path.c_str());
            Database db(path);
            Repository repo(db);
            repo.createSchema();
            const double t0 = nowMs();
            repo.replaceAll(docs, true);
            with = nowMs() - t0;
        }
        std::printf("#insert500,%.3f,%.3f\n", without, with);
        std::cerr << "500 insertions : sans transaction " << without << " ms, avec " << with << " ms\n";
    }

    std::printf("n,build_ms,termes,memoire_mo,index_ms,naive_ms,like_ms,total_index,total_naive\n");
    for (std::size_t n : {105, 500, 1000, 2000, 5000, 10000, 20000, 50000, 100000}) {
        std::remove(path.c_str());
        Database db(path);
        Repository repo(db);
        repo.createSchema();
        repo.replaceAll(generateDocuments(n));

        std::vector<std::string> texts;
        std::unique_ptr<InvertedIndex> idx;
        const double build = medianMs(kReps, [&] { // lecture SQLite + construction de l'index
            idx = std::make_unique<InvertedIndex>();
            texts.clear();
            for (const Document& d : repo.loadAll()) {
                texts.push_back(d.searchableText());
                idx->addDocument(d.id, texts.back());
            }
        });

        std::size_t totalIndex = 0, totalNaive = 0;
        const double qi = medianMs(kReps, [&] {
            totalIndex = 0;
            for (const char* q : kQueries)
                totalIndex += idx->search(q, 10).total;
        }) / nq;
        const double qn = medianMs(kReps, [&] {
            totalNaive = 0;
            for (const char* q : kQueries)
                totalNaive += naiveSearch(texts, q);
        }) / nq;
        const double ql = medianMs(3, [&] {
            for (const char* q : kQueries)
                repo.likeSearchCount(q);
        }) / nq;

        std::printf("%zu,%.3f,%zu,%.2f,%.5f,%.4f,%.4f,%zu,%zu\n", n, build, idx->termCount(),
                    idx->memoryBytes() / (1024.0 * 1024.0), qi, qn, ql, totalIndex, totalNaive);
        std::fflush(stdout);
        std::cerr << "N = " << n << " : index " << qi << " ms, naïf " << qn << " ms, LIKE " << ql << " ms\n";
    }
    std::remove(path.c_str());
    return 0;
}
