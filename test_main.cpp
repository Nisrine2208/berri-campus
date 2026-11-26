// test_main.cpp — Tests unitaires (sans bibliothèque externe).
// Étape 1 de la démarche : la structure est testée SEULE, sans base de données ;
// la couche SQLite est testée ensuite avec une base en mémoire (":memory:").
#include <algorithm>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "DataGenerator.hpp"
#include "Database.hpp"
#include "HashTable.hpp"
#include "HttpServer.hpp"
#include "Html.hpp"
#include "InvertedIndex.hpp"
#include "NaiveSearch.hpp"
#include "Repository.hpp"
#include "Tokenizer.hpp"

using namespace ensab;

static int checks = 0, failures = 0;
#define CHECK(cond)                                                                  \
    do {                                                                             \
        ++checks;                                                                    \
        if (!(cond)) {                                                               \
            ++failures;                                                              \
            std::cerr << "ECHEC " << __FILE__ << ":" << __LINE__ << " : " #cond "\n"; \
        }                                                                            \
    } while (0)

static void testHashTable() {
    HashTable<std::string, int> t(4); // toute petite : force plusieurs redimensionnements
    CHECK(t.empty());
    for (int i = 0; i < 1000; ++i)
        t.getOrInsert("mot" + std::to_string(i)) = i;
    CHECK(t.size() == 1000);
    CHECK(t.loadFactor() <= 0.75);           // le rehash a bien eu lieu
    CHECK(t.bucketCount() >= 1334);
    CHECK(*t.find("mot0") == 0 && *t.find("mot999") == 999);
    CHECK(t.find("absent") == nullptr);
    t.getOrInsert("mot5") += 100;             // pas de doublon : on modifie la valeur existante
    CHECK(t.size() == 1000 && *t.find("mot5") == 105);
    CHECK(t.erase("mot5") && !t.contains("mot5") && t.size() == 999);
    CHECK(!t.erase("mot5"));
    CHECK(t.longestChain() <= 8);             // djb2 répartit bien les clés
    int sum = 0, count = 0;
    t.forEach([&](const std::string&, int v) { sum += v; ++count; });
    CHECK(count == 999);
    t.clear();
    CHECK(t.size() == 0 && t.find("mot1") == nullptr);

    HashTable<int, std::string> ints(2);       // clés entières
    for (int i = -50; i < 50; ++i)
        ints.getOrInsert(i) = std::to_string(i);
    CHECK(ints.size() == 100 && *ints.find(-7) == "-7");

    HashTable<std::string, int> moved = std::move(t); // déplacement autorisé
    CHECK(moved.size() == 0);
}

static void testTokenizer() {
    auto t = Tokenizer::tokenize("Comment obtenir un CERTIFICAT de scolarité à l'ENSA ?");
    CHECK((t == std::vector<std::string>{"obtenir", "certificat", "scolarite", "ensa"}));
    t = Tokenizer::tokenize("Élevée, ÇA, cœur, Fès");
    CHECK((t == std::vector<std::string>{"elevee", "ca", "coeur", "fes"}));
    t = Tokenizer::tokenize("Facture \xC9LEV\xC9" "E \xE0 F\xE8s"); // même phrase en Windows-1252
    CHECK((t == std::vector<std::string>{"facture", "elevee", "fes"}));
    t = Tokenizer::tokenize("Casablanca → Berrechid « 7h30 »");
    CHECK((t == std::vector<std::string>{"casablanca", "berrechid", "7h30"}));
    CHECK(Tokenizer::tokenize("").empty());
    CHECK(Tokenizer::tokenize("le la de et").empty());
    CHECK(Tokenizer::isStopword("comment") && !Tokenizer::isStopword("stage"));
    CHECK(Tokenizer::tokenize(std::string(200, 'a'))[0].size() == Tokenizer::kMaxTermLength);
}

static void testIndex() {
    InvertedIndex idx(2);
    idx.addDocument(1, "Stage data à Casablanca, stage data, data !");
    idx.addDocument(2, "Covoiturage Casablanca vers Berrechid");
    idx.addDocument(3, "Stage aéronautique à Nouaceur");
    idx.addDocument(4, "Colocation près de la gare de Berrechid");
    CHECK(idx.documentCount() == 4);
    CHECK(idx.docFreq("stage") == 2 && idx.docFreq("berrechid") == 2 && idx.docFreq("zzz") == 0);

    auto r = idx.search("stage", 10);
    CHECK(r.total == 2 && r.hits[0].docId == 1);              // tf = 2 : meilleur score
    r = idx.search("STAGE Casablanca", 10);
    CHECK(r.total == 1 && r.hits[0].docId == 1);              // ET logique
    r = idx.search("stage berrechid", 10);
    CHECK(r.total == 0 && r.unknownTerms.empty());
    r = idx.search("stage licorne", 10);
    CHECK(r.total == 0 && r.unknownTerms == std::vector<std::string>{"licorne"});
    r = idx.search("berrechid", 1);
    CHECK(r.total == 2 && r.hits.size() == 1);                // total > maxHits
    r = idx.search("berrechid", 10, [](int id) { return id == 4; });
    CHECK(r.total == 1 && r.hits[0].docId == 4);              // filtre par catégorie
    r = idx.search("aeronautique", 10);                       // sans accent -> trouve « aéronautique »
    CHECK(r.total == 1 && r.hits[0].docId == 3);

    InvertedIndex shuffled;                                    // ajout dans le désordre
    shuffled.addDocument(30, "alpha beta");
    shuffled.addDocument(10, "alpha");
    shuffled.addDocument(20, "alpha beta");
    shuffled.addDocument(10, "alpha");                         // même document : tf + 1
    CHECK(shuffled.search("alpha beta", 5).total == 2 && shuffled.docFreq("alpha") == 3);

    CHECK(idx.suggest("casablnca") == "casablanca");          // « Vouliez-vous dire » ?
    CHECK(idx.suggest("berechid") == "berrechid");
    CHECK(idx.suggest("xyzxyz").empty());
    CHECK(editDistance("chat", "chats", 2) == 1 && editDistance("abc", "xyzabc", 2) == 3);
}

static void testAgainstNaive() {
    const std::vector<Document> docs = generateDocuments(800);
    std::vector<std::string> texts;
    InvertedIndex idx;
    for (const Document& d : docs) {
        texts.push_back(d.searchableText());
        idx.addDocument(d.id, texts.back());
    }
    const char* queries[] = {"stage", "covoiturage settat", "colocation gare", "certificat scolarite",
                             "Aero Club arduino", "examen machine learning", "calculatrice", "zzz", "le"};
    for (const char* q : queries)
        CHECK(idx.search(q, 5).total == naiveSearch(texts, q)); // mêmes résultats, toujours
    auto keepStage = [&](std::size_t i) { return docs[i].type == "stage"; };
    auto keepStageId = [&](int id) { return docs[static_cast<std::size_t>(id - 1)].type == "stage"; };
    CHECK(idx.search("casablanca", 5, keepStageId).total == naiveSearch(texts, "casablanca", keepStage));
}

static void testGenerator() {
    const auto a = generateDocuments(500), b = generateDocuments(500);
    CHECK(a.size() == 500 && a[0].type == "faq" && a.back().id == 500);
    bool same = true;
    for (std::size_t i = 0; i < a.size(); ++i)
        same = same && a[i].title == b[i].title && a[i].body == b[i].body;
    CHECK(same);                                               // reproductible
    std::set<std::string> types;
    for (const Document& d : a) {
        types.insert(d.type);
        CHECK(findCategory(d.type) != nullptr);
        CHECK(d.filiere.empty() || findFiliere(d.filiere) != nullptr);
    }
    CHECK(types.size() == 7);                                  // les 7 catégories
    CHECK(a.front().date >= "2025-09-01" && a.back().date >= "2026-11-01" && a.back().date <= "2026-11-14");
}

static void testDatabase() {
    Database db(":memory:");
    Repository repo(db);
    repo.createSchema();
    repo.createSchema();                                       // relançable sans erreur
    CHECK(repo.countDocuments() == 0);
    const auto docs = generateDocuments(120);                  // >= 105 enregistrements
    repo.replaceAll(docs);
    CHECK(repo.countDocuments() == 120);
    const auto loaded = repo.loadAll();
    CHECK(loaded.size() == 120 && loaded[41].title == docs[41].title && loaded[41].filiere == docs[41].filiere);
    CHECK(repo.find(7).has_value() && !repo.find(9999).has_value());

    Document d;
    d.type = "objet";
    d.title = "Calculatrice Casio trouvée";
    d.body = "Trouvée en amphi A.";
    d.author = "Salma";
    d.date = "2026-11-14";
    CHECK(repo.insert(d) == 121);

    // Transaction : une erreur au milieu annule TOUT (ROLLBACK automatique).
    std::vector<Document> bad = generateDocuments(50);
    bad[30].type = "type_interdit";                            // refusé par la contrainte CHECK
    bool threw = false;
    try {
        repo.replaceAll(bad);
    } catch (const SqliteError&) {
        threw = true;
    }
    CHECK(threw && repo.countDocuments() == 121);              // la base n'a pas bougé

    bad[30].filiere = "INCONNUE";                              // clé étrangère invalide
    bad[30].type = "stage";
    threw = false;
    try {
        repo.replaceAll(bad);
    } catch (const SqliteError&) {
        threw = true;
    }
    CHECK(threw && repo.countDocuments() == 121);

    repo.logSearch("stage data", "", 12, 0.05);
    repo.logSearch("stage data", "stage", 3, 0.04);
    repo.logSearch("covoiturage", "", 9, 0.03);
    const auto top = repo.topSearches(5);
    CHECK(top.size() == 2 && top[0].first == "stage data" && top[0].second == 2);
    CHECK(repo.likeSearchCount("Calculatrice Casio") >= 1);
    CHECK(!repo.countByType().empty() && repo.countByFiliere().size() == filieres().size());
}

static void testHtmlAndUrl() {
    CHECK(html::escape("<b>\"Tom & Jerry\"</b>") == "&lt;b&gt;&quot;Tom &amp; Jerry&quot;&lt;/b&gt;");
    CHECK(html::highlight("Facture ÉLEVÉE", {"elevee"}) == "Facture <mark>ÉLEVÉE</mark>");
    CHECK(html::highlight("<script>", {"script"}) == "&lt;<mark>script</mark>&gt;");
    CHECK(urlDecode("stage+data%20%C3%A9t%C3%A9") == "stage data été");
    CHECK(urlDecode("%ZZ%") == "%ZZ%");
    CHECK(urlEncode("stage été") == "stage+%C3%A9t%C3%A9");
    const Params p = parseUrlEncoded("q=fibre+lente&type=stage&vide=&seul");
    CHECK(p.at("q") == "fibre lente" && p.at("type") == "stage" && p.at("vide").empty() && p.count("seul") == 1);
    CHECK(html::number(1234567) == "1&#8239;234&#8239;567" && html::decimal(3.14159, 2) == "3,14");
    CHECK(html::frenchDate("2026-11-14") == "14 nov. 2026");
}

static void testListings() {
    // Segments « Clé : valeur. » du premier paragraphe
    const Facts f = parseFacts("Annonce : offre. Sens : aller. Départ : 7h30. Places : 3. Contact : a@b.ma.\nTexte libre. Places : 9.");
    CHECK(f.at("Annonce") == "offre" && f.at("Départ") == "7h30" && f.at("Places") == "3");
    CHECK(f.at("Contact") == "a@b.ma");                        // le point d'une adresse ne coupe pas
    CHECK(f.count("Loyer") == 0);                              // le texte libre n'est pas relu
    CHECK(freeText("Départ : 7h30.\nBonjour") == "Bonjour" && freeText("sans fiche").empty());
    CHECK(cleanFactValue("  06.12 ab. ") == "06.12 ab" && cleanFactValue("x@y.ma") == "x@y.ma");

    const auto docs = generateDocuments(2000);
    int rides = 0, backRides = 0, homes = 0;
    for (const Document& d : docs) {
        if (d.type == "covoiturage") {
            const Facts r = parseFacts(d.body);
            ++rides;
            backRides += r.count("Sens") && r.at("Sens") == "retour";
            const bool offer = r.count("Annonce") && r.at("Annonce") == "offre";
            CHECK(r.count("Trajet") && r.count("Départ") && r.count("Participation") && r.count("Jours"));
            CHECK(offer == (r.count("Places") == 1));          // les places n'existent que pour une offre
            CHECK(r.at("Trajet").find("ENSA Berrechid") != std::string::npos);
            const auto& areas = casablancaAreas();
            CHECK(std::find(areas.begin(), areas.end(), d.place) != areas.end());
        } else if (d.type == "logement") {
            const Facts h = parseFacts(d.body);
            ++homes;
            CHECK(h.count("Type") && h.count("Loyer") && h.count("Distance ENSA") && h.count("Disponible"));
            CHECK(d.title.find("DH/mois") != std::string::npos);
        }
    }
    CHECK(rides > 100 && homes > 100 && backRides > 0 && backRides < rides); // aller ET retour
}

int main() {
    testHashTable();
    testTokenizer();
    testIndex();
    testAgainstNaive();
    testGenerator();
    testDatabase();
    testHtmlAndUrl();
    testListings();
    std::cout << (checks - failures) << "/" << checks << " vérifications réussies\n";
    return failures ? 1 : 0;
}
