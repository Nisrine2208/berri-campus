#include "Site.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <utility>

#include "Html.hpp"
#include "Tokenizer.hpp"

namespace ensab {

using html::escape;

namespace {

constexpr int kPerPage = 10;

const char* const kSuggestions[] = {"covoiturage Maârif", "studio gare Berrechid", "colocation", "stage data Casablanca",
                                    "choix de filière", "certificat de scolarité", "Enactus", "objet perdu"};

std::string trim(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    const auto notSpace = [](unsigned char c) { return c != ' ' && c != '\n' && c != '\t'; };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

int toInt(const std::string& s, int fallback) {
    char* end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    if (end == s.c_str() || v < -1000000000L || v > 1000000000L)
        return fallback;
    return static_cast<int>(v);
}

/// Premier nombre entier contenu dans un texte (« 1200 DH/mois » -> 1200), ou `fallback`.
int firstNumber(const std::string& s, int fallback = -1) {
    std::size_t i = 0;
    while (i < s.size() && !(s[i] >= '0' && s[i] <= '9'))
        ++i;
    if (i == s.size())
        return fallback;
    return toInt(s.substr(i), fallback);
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::string factOf(const Facts& f, const char* key) {
    const auto it = f.find(key);
    return it == f.end() ? std::string() : it->second;
}

/// Lien vers une recherche (dans du HTML : & s'écrit &amp;).
std::string searchHref(const std::string& q, const std::string& type, int page = 0) {
    std::string url = "/?q=" + urlEncode(q);
    if (!type.empty())
        url += "&amp;type=" + urlEncode(type);
    if (page > 0)
        url += "&amp;p=" + std::to_string(page);
    return url;
}

/// Lien vers une page filtrée : /covoiturage?sens=aller&quartier=...
std::string listHref(const std::string& base, const std::vector<std::pair<std::string, std::string>>& params,
                     int page = 0) {
    std::string url = base;
    char sep = '?';
    for (const auto& [k, v] : params)
        if (!v.empty()) {
            url += sep + k + "=" + urlEncode(v);
            sep = '&';
        }
    if (page > 0)
        url += std::string(1, sep) + "p=" + std::to_string(page);
    // dans du HTML, & s'écrit &amp;
    std::string out;
    for (char c : url)
        out += c == '&' ? std::string("&amp;") : std::string(1, c);
    return out;
}

std::string badge(const std::string& type) {
    const Category* c = findCategory(type);
    if (!c)
        return "";
    return std::string("<span class=\"badge\">") + escape(c->label) + "</span>";
}

std::string filiereLabel(const std::string& code) {
    const Filiere* f = findFiliere(code);
    return f ? f->name : "Toutes les filières";
}

std::string dh(int amount) { return html::number(amount) + "&nbsp;DH"; }

std::string option(const std::string& value, const std::string& label, const std::string& chosen) {
    return "<option value=\"" + escape(value) + "\"" + (value == chosen ? " selected" : "") + ">" + escape(label) +
           "</option>";
}

// ---------------------------------------------------------------------------
// Cartes
// ---------------------------------------------------------------------------

bool isRide(const Document& d, const Facts& f) { return d.type == "covoiturage" && f.count("Trajet"); }
bool isHousing(const Document& d, const Facts& f) { return d.type == "logement" && f.count("Loyer"); }

std::string docHref(const Document& d, const std::string& q, const std::string& type) {
    std::string h = "/doc?id=" + std::to_string(d.id);
    if (!q.empty())
        h += "&amp;q=" + urlEncode(q);
    if (!type.empty())
        h += "&amp;type=" + urlEncode(type);
    return h;
}

/// Trajet : « 7h30 » en grand à gauche, l'itinéraire au centre, la participation à droite.
std::string rideCard(const Document& d, const Facts& f, const std::vector<std::string>& terms, const std::string& q,
                     const std::string& type) {
    const bool back = factOf(f, "Sens") == "retour";
    const bool demand = factOf(f, "Annonce") == "demande";
    std::string route = factOf(f, "Trajet");
    // « A → B » : la flèche est mise en couleur
    const std::string arrow = "→";
    std::string routeHtml;
    const std::size_t at = route.find(arrow);
    if (at != std::string::npos)
        routeHtml = html::highlight(trim(route.substr(0, at)), terms) + " <i>→</i> " +
                    html::highlight(route.substr(at + arrow.size() + 1), terms);
    else
        routeHtml = html::highlight(route, terms);
    std::string h = "<a class=\"ride\" href=\"" + docHref(d, q, type) + "\"><div class=\"time" +
                    (back ? " back" : "") + "\"><b>" + escape(factOf(f, "Départ")) + "</b><span>" +
                    (back ? "retour" : "aller") + "</span></div><div class=\"body\">";
    h += demand ? "<span class=\"badge warn\">Recherche une place</span>" : "<span class=\"badge\">Propose un trajet</span>";
    h += "<h3>" + routeHtml + "</h3><div class=\"meta\"><span>" + escape(factOf(f, "Jours")) + "</span>";
    if (!demand && !factOf(f, "Places").empty()) {
        const int n = firstNumber(factOf(f, "Places"), 0);
        h += "<span>" + std::to_string(n) + " place" + (n > 1 ? "s" : "") + "</span>";
    }
    h += "<span>" + escape(d.author) + "</span></div></div><div class=\"price\"><b>" +
         dh(firstNumber(factOf(f, "Participation"), 0)) + "</b><span>par trajet</span></div></a>\n";
    return h;
}

/// Logement : loyer à gauche, description et caractéristiques à droite.
std::string housingCard(const Document& d, const Facts& f, const std::vector<std::string>& terms,
                        const std::string& q, const std::string& type) {
    std::string h = "<a class=\"home\" href=\"" + docHref(d, q, type) + "\"><div class=\"rent\"><b>" +
                    html::number(firstNumber(factOf(f, "Loyer"), 0)) + "</b><span>DH / mois</span><small>" +
                    escape(factOf(f, "Charges")) + "</small></div><div class=\"body\"><span class=\"badge\">" +
                    escape(factOf(f, "Type")) + "</span><h3>" + html::highlight(d.place, terms) +
                    "</h3><div class=\"where\">Distance de l'ENSA : " + escape(factOf(f, "Distance ENSA")) +
                    "</div><div class=\"chips\">";
    const int rooms = firstNumber(factOf(f, "Chambres"), 0);
    if (rooms > 0)
        h += "<span class=\"chip\">" + std::to_string(rooms) + (rooms > 1 ? " chambres" : " chambre") + "</span>";
    if (!factOf(f, "Surface").empty())
        h += "<span class=\"chip\">" + escape(factOf(f, "Surface")) + "</span>";
    if (factOf(f, "Meublé") == "oui")
        h += "<span class=\"chip\">Meublé</span>";
    if (!factOf(f, "Disponible").empty())
        h += "<span class=\"chip\">Dispo. " + escape(factOf(f, "Disponible")) + "</span>";
    if (!factOf(f, "Profil").empty())
        h += "<span class=\"chip\">" + escape(factOf(f, "Profil")) + "</span>";
    h += "</div></div></a>\n";
    return h;
}

/// Carte d'une publication dans une liste : fiche dédiée pour covoiturage et logement.
std::string card(const Document& d, const std::vector<std::string>& terms, const std::string& q,
                 const std::string& type) {
    if (d.type == "covoiturage" || d.type == "logement") {
        const Facts f = parseFacts(d.body);
        if (isRide(d, f))
            return rideCard(d, f, terms, q, type);
        if (isHousing(d, f))
            return housingCard(d, f, terms, q, type);
    }
    std::string h = "<a class=\"res\" href=\"" + docHref(d, q, type) + "\"><h3>" + html::highlight(d.title, terms) +
                    "</h3><div class=\"meta\">" + badge(d.type);
    if (!d.filiere.empty())
        h += "<span>" + escape(d.filiere) + "</span>";
    if (!d.place.empty())
        h += "<span>" + html::highlight(d.place, terms) + "</span>";
    h += "<span>" + html::frenchDate(d.date) + "</span>";
    h += "<span>" + escape(d.author) + "</span></div>";
    h += "<p>" + html::highlight(html::snippet(d.body, 240), terms) + "</p></a>\n";
    return h;
}

std::string pagination(const std::string& base, const std::vector<std::pair<std::string, std::string>>& params,
                       int page, std::size_t total) {
    const int pages = static_cast<int>((total + kPerPage - 1) / kPerPage);
    if (pages <= 1)
        return "";
    std::string c = "<nav class=\"pages\">";
    if (page > 0)
        c += "<a href=\"" + listHref(base, params, page - 1) + "\">&larr;</a>";
    const int from = std::max(0, page - 4), to = std::min(pages, from + 9);
    for (int p = from; p < to; ++p)
        c += p == page ? "<span class=\"on\">" + std::to_string(p + 1) + "</span>"
                       : "<a href=\"" + listHref(base, params, p) + "\">" + std::to_string(p + 1) + "</a>";
    if (page + 1 < pages)
        c += "<a href=\"" + listHref(base, params, page + 1) + "\">&rarr;</a>";
    return c + "</nav>\n";
}

} // namespace

// ===========================================================================
// Routage
// ===========================================================================

HttpResponse Site::handle(const HttpRequest& req) {
    if (req.path == "/")
        return homeOrSearch(req);
    if (req.path == "/doc")
        return documentPage(req);
    if (req.path == "/covoiturage")
        return ridesPage(req);
    if (req.path == "/covoiturage/proposer")
        return req.method == "POST" ? rideSubmit(req) : rideForm(req, "");
    if (req.path == "/logement")
        return housingPage(req);
    if (req.path == "/logement/proposer")
        return req.method == "POST" ? housingSubmit(req) : housingForm(req, "");
    if (req.path == "/publier")
        return req.method == "POST" ? publishSubmit(req) : publishPage(req, "");
    if (req.path == "/favicon.ico")
        return HttpResponse::notFound("");
    return HttpResponse::notFound(layout("Page introuvable", "", "", "",
        "<div class=\"panel empty\"><b>Cette page n'existe pas.</b><a href=\"/\">Retour à l'accueil</a></div>"));
}

// ===========================================================================
// Habillage commun
// ===========================================================================

std::string Site::layout(const std::string& title, const std::string& active, const std::string& query,
                         const std::string& category, const std::string& content) const {
    std::string h;
    h.reserve(content.size() + 16000);
    h += "<!doctype html>\n<html lang=\"fr\">\n<head>\n<meta charset=\"utf-8\">\n"
         "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n<title>";
    h += escape(title) + " · ENSAB Student</title>\n<style>";
    h += styleSheet();
    h += "</style>\n</head>\n<body>\n<header>\n<div class=\"bar\"><div class=\"wrap\">\n"
         "<a class=\"brand\" href=\"/\"><div class=\"mark\">E</div><div><b>ENSAB Student</b>"
         "<small>École Nationale des Sciences Appliquées de Berrechid</small></div></a>\n<nav class=\"nav\">";
    const auto link = [&](const char* key, const char* href, const char* label) {
        return std::string("<a href=\"") + href + "\"" + (active == key ? " class=\"on\"" : "") + ">" + label + "</a>";
    };
    h += link("home", "/", "Accueil");
    h += link("covoiturage", "/covoiturage", "Covoiturage");
    h += link("logement", "/logement", "Logement");
    h += link("stage", "/?type=stage", "Stages");
    h += link("clubs", "/?type=evenement", "Clubs");
    h += "<a class=\"cta\" href=\"/publier\">Publier</a></nav>\n</div></div>\n"
         "<div class=\"band\"><div class=\"wrap\">\n"
         "<h1>La vie étudiante, côté pratique.</h1>\n"
         "<p>Le point de repère des étudiants de l'ENSA Berrechid : trajets Casa–campus, logement, stages et entraide.</p>\n"
         // Formulaire HTML : à l'envoi, le navigateur demande /?q=...&type=...
         "<form class=\"search\" action=\"/\" method=\"get\">\n"
         "<input name=\"q\" type=\"text\" placeholder=\"Rechercher : studio gare Berrechid, covoiturage Maârif, stage data…\" "
         "value=\"";
    h += escape(query) + "\"" + (active == "home" && query.empty() ? " autofocus" : "") + ">\n";
    h += "<select name=\"type\" aria-label=\"Catégorie\"><option value=\"\">Toutes les rubriques</option>";
    for (const Category& c : categories())
        h += std::string("<option value=\"") + c.code + "\"" + (category == c.code ? " selected" : "") + ">" +
             escape(c.label) + "</option>";
    h += "</select>\n<button type=\"submit\">Rechercher</button>\n</form>\n<div class=\"sugg\"><span>Idées</span>";
    for (const char* s : kSuggestions)
        h += "<a href=\"" + searchHref(s, "") + "\">" + escape(s) + "</a>";
    h += "</div>\n</div></div>\n</header>\n<main><div class=\"wrap\">\n";
    h += content;
    h += "</div></main>\n<footer><div class=\"wrap\"><b>ENSAB Student</b> · la plateforme des étudiants de "
         "l'ENSA Berrechid (Université Hassan Ier de Settat)<br>"
         "Les annonces sont des exemples fictifs : vérifie toujours les procédures officielles auprès de "
         "l'administration de l'école, et rencontre toujours en lieu public avant de verser un loyer ou une caution."
         "</div></footer>\n</body>\n</html>\n";
    return h;
}

std::string Site::sidebar() const {
    std::string h = "<aside class=\"side\">\n"
                    "<div class=\"panel top\"><h3>Tu as quelque chose à proposer&nbsp;?</h3>"
                    "<p>Un trajet depuis Casablanca, une chambre, un stage, un événement de club, un objet trouvé…</p>"
                    "<a class=\"btn navy block\" href=\"/covoiturage/proposer\">Proposer un trajet</a>"
                    "<div style=\"height:8px\"></div>"
                    "<a class=\"btn navy block\" href=\"/logement/proposer\">Proposer un logement</a>"
                    "<div style=\"height:8px\"></div>"
                    "<a class=\"btn ghost block\" href=\"/publier\">Autre annonce</a></div>\n"
                    "<div class=\"panel\"><h3>Recherches populaires</h3><ul class=\"hist\">";
    const auto top = engine_.repository().topSearches(8);
    for (const auto& [query, count] : top)
        h += "<li><a href=\"" + searchHref(query, "") + "\"><span>" + escape(query) + "</span><span class=\"n\">" +
             std::to_string(count) + "&times;</span></a></li>";
    if (top.empty())
        for (const char* s : {"stage PFE", "covoiturage Casablanca", "certificat de scolarité", "colocation"})
            h += "<li><a href=\"" + searchHref(s, "") + "\"><span>" + escape(s) + "</span></a></li>";
    h += "</ul></div>\n</aside>\n";
    return h;
}

// ===========================================================================
// Accueil / catégorie / résultats de recherche
// ===========================================================================

HttpResponse Site::homeOrSearch(const HttpRequest& req) {
    const std::string q = trim(req.get("q"));
    const std::string type = findCategory(req.get("type")) ? req.get("type") : "";
    const int page = std::clamp(toInt(req.get("p"), 0), 0, 1000);
    const Category* cat = findCategory(type);

    std::string c = "<div class=\"grid\">\n<section>\n";

    if (q.empty() && type.empty()) {
        // ---------- Accueil ----------
        std::map<std::string, int> counts;
        for (const auto& [code, n] : engine_.repository().countByType())
            counts[code] = n;

        // Les deux services en avant : trajets Casablanca <-> ENSA et logements.
        std::string rides, homes;
        int nr = 0, nh = 0;
        for (const Document* d : engine_.latest("covoiturage", 600)) {
            const Facts f = parseFacts(d->body);
            if (nr < 3 && isRide(*d, f) && factOf(f, "Annonce") == "offre" && factOf(f, "Sens") == "aller") {
                rides += "<a class=\"mini\" href=\"/doc?id=" + std::to_string(d->id) + "\"><div><b>" +
                         escape(d->place) + " → ENSA</b><small>" + escape(factOf(f, "Jours")) + " · " +
                         escape(factOf(f, "Places")) + " pl. · " + dh(firstNumber(factOf(f, "Participation"), 0)) +
                         "</small></div><span class=\"r\">" + escape(factOf(f, "Départ")) + "</span></a>";
                ++nr;
            }
        }
        for (const Document* d : engine_.latest("logement", 600)) {
            const Facts f = parseFacts(d->body);
            if (nh < 3 && isHousing(*d, f)) {
                homes += "<a class=\"mini\" href=\"/doc?id=" + std::to_string(d->id) + "\"><div><b>" +
                         escape(factOf(f, "Type")) + "</b><small>" + escape(d->place) + " · " +
                         escape(factOf(f, "Distance ENSA")) + "</small></div><span class=\"r\">" +
                         dh(firstNumber(factOf(f, "Loyer"), 0)) + "</span></a>";
                ++nh;
            }
        }
        c += "<div class=\"services\">\n"
             "<div class=\"service\"><span class=\"label\">Covoiturage</span><h2>Casablanca ⇄ ENSA Berrechid</h2>"
             "<p class=\"sub\">Partage la route et les frais avec d'autres étudiants.</p>" + rides +
             "<a class=\"more\" href=\"/covoiturage\">Voir tous les trajets &rarr;</a></div>\n"
             "<div class=\"service alt\"><span class=\"label\">Logement</span><h2>Se loger près de l'école</h2>"
             "<p class=\"sub\">Chambres, studios et colocations autour de Berrechid.</p>" + homes +
             "<a class=\"more\" href=\"/logement\">Voir tous les logements &rarr;</a></div>\n</div>\n";

        c += "<div class=\"panel\"><h2>Toutes les rubriques</h2><p class=\"muted\" style=\"margin:0\">"
             "Démarches, stages, clubs, objets perdus et résumés de cours : choisis une rubrique ou utilise "
             "la barre de recherche.</p><div class=\"cats\">";
        for (const Category& k : categories()) {
            const char* href = std::string(k.code) == "covoiturage" ? "/covoiturage"
                               : std::string(k.code) == "logement"  ? "/logement"
                                                                     : nullptr;
            c += std::string("<a class=\"cat\" href=\"") +
                 (href ? std::string(href) : std::string("/?type=") + k.code) + "\"><b>" + escape(k.label) +
                 "</b><small>" + html::number(counts[k.code]) + " publications</small></a>";
        }
        c += "</div></div>\n";
    } else if (q.empty()) {
        // ---------- Parcourir une catégorie ----------
        c += "<div class=\"panel top\"><h2>" + escape(cat->label) + "</h2>";
        if (type == "evenement") {
            c += "<p class=\"muted\" style=\"margin:0\">Les clubs de l'ENSA Berrechid et leurs prochaines activités. "
                 "Clique sur un club pour voir ses annonces.</p><div class=\"clubs\">";
            for (const Club& club : clubs())
                c += "<a class=\"club\" href=\"" + searchHref(club.searchQuery, "evenement") + "\"><b>" +
                     escape(club.name) + "</b><small>" + escape(club.domain) + "</small></a>";
            c += "</div>";
        } else {
            c += "<p class=\"muted\" style=\"margin:0\">Les publications les plus récentes. Tape des mots dans la "
                 "barre de recherche pour chercher dans cette rubrique.</p>";
        }
        c += "</div>\n<div class=\"results\">";
        for (const Document* d : engine_.latest(type, 20))
            c += card(*d, {}, "", type);
        c += "</div>\n";
    } else {
        // ---------- Résultats ----------
        const std::size_t want = static_cast<std::size_t>(page + 1) * kPerPage;
        const SearchAnswer a = engine_.search(q, type, want, page == 0);
        const auto& r = a.result;

        c += "<div class=\"panel top\"><p class=\"count\">" + html::number(static_cast<long long>(r.total)) +
             " <small>résultat" + (r.total > 1 ? "s" : "") + " pour « " + escape(q) + " »" +
             (cat ? std::string(" dans ") + escape(cat->label) : "") + "</small></p></div>\n<div class=\"results\">";

        if (r.total == 0) {
            c += "<div class=\"panel empty\"><b>Aucune publication ne correspond à ta recherche.</b>"
                 "Les résultats contiennent <i>tous</i> les mots tapés : retire un mot, change de rubrique "
                 "ou essaie une idée du bandeau.";
            if (!a.suggestion.empty())
                c += "<div class=\"didyou\">Tu voulais dire : <a href=\"" + searchHref(a.suggestion, type) + "\">" +
                     escape(a.suggestion) + "</a>&nbsp;?</div>";
            c += "</div>";
        }
        const std::size_t first = static_cast<std::size_t>(page) * kPerPage;
        for (std::size_t i = first; i < r.hits.size(); ++i)
            if (const Document* d = engine_.document(r.hits[i].docId))
                c += card(*d, r.terms, q, type);
        if (r.total > 0 && first >= r.hits.size())
            c += "<div class=\"panel empty\"><b>Il n'y a pas autant de pages.</b><a href=\"" + searchHref(q, type) +
                 "\">Revenir à la première page</a></div>";
        c += "</div>\n";

        // Pagination
        const int pages = static_cast<int>((r.total + kPerPage - 1) / kPerPage);
        if (pages > 1) {
            c += "<nav class=\"pages\">";
            if (page > 0)
                c += "<a href=\"" + searchHref(q, type, page - 1) + "\">&larr;</a>";
            const int from = std::max(0, page - 4), to = std::min(pages, from + 9);
            for (int p = from; p < to; ++p)
                c += p == page ? "<span class=\"on\">" + std::to_string(p + 1) + "</span>"
                               : "<a href=\"" + searchHref(q, type, p) + "\">" + std::to_string(p + 1) + "</a>";
            if (page + 1 < pages)
                c += "<a href=\"" + searchHref(q, type, page + 1) + "\">&rarr;</a>";
            c += "</nav>\n";
        }
    }
    c += "</section>\n" + sidebar() + "</div>\n";

    const std::string title = !q.empty() ? q : (cat ? cat->label : "Accueil");
    const std::string active = !q.empty() ? "" : type == "evenement" ? "clubs" : type == "stage" ? "stage" : type.empty() ? "home" : "";
    HttpResponse response;
    response.body = layout(title, active, q, type, c);
    return response;
}

// ===========================================================================
// Covoiturage Casablanca <-> ENSA Berrechid
// ===========================================================================

HttpResponse Site::ridesPage(const HttpRequest& req) {
    const std::string sens = req.get("sens") == "aller" || req.get("sens") == "retour" ? req.get("sens") : "";
    const std::string annonce = req.get("annonce") == "offre" || req.get("annonce") == "demande" ? req.get("annonce") : "";
    const std::string quartier = trim(req.get("quartier"));
    const int maxPrice = std::clamp(toInt(req.get("prix"), 0), 0, 1000);
    const int page = std::clamp(toInt(req.get("p"), 0), 0, 1000);
    const std::vector<std::pair<std::string, std::string>> params = {
        {"sens", sens}, {"annonce", annonce}, {"quartier", quartier}, {"prix", maxPrice ? std::to_string(maxPrice) : ""}};

    std::vector<const Document*> hits;
    for (const Document* d : engine_.latest("covoiturage", std::numeric_limits<std::size_t>::max())) {
        const Facts f = parseFacts(d->body);
        if (!isRide(*d, f))
            continue;
        if (!sens.empty() && factOf(f, "Sens") != sens)
            continue;
        if (!annonce.empty() && factOf(f, "Annonce") != annonce)
            continue;
        if (!quartier.empty() && d->place != quartier)
            continue;
        if (maxPrice > 0 && firstNumber(factOf(f, "Participation"), 0) > maxPrice)
            continue;
        hits.push_back(d);
    }

    std::string c = "<div class=\"grid\">\n<section>\n<div class=\"panel top\"><span class=\"label\">Covoiturage étudiant</span>"
                    "<h2>Casablanca ⇄ ENSA Berrechid</h2><p class=\"muted\" style=\"margin:0\">Retrouve des offres de places "
                    "et des demandes de covoiturage entre quartiers de Casablanca et campus. Les participations sont "
                    "indicatives et se règlent directement entre étudiants. Les annonces affichées sont des données de démonstration.</p><div class=\"actions\">"
                    "<a class=\"btn\" href=\"/covoiturage/proposer\">Proposer un trajet</a>"
                    "<a class=\"btn ghost\" href=\"/covoiturage/proposer?annonce=demande\">Chercher une place</a></div></div>\n";
    c += "<div class=\"panel\" style=\"margin-top:16px\"><p class=\"count\">" + html::number(static_cast<long long>(hits.size())) +
         " <small>trajet" + (hits.size() > 1 ? "s" : "") + "</small></p></div>\n<div class=\"results\">";
    if (hits.empty())
        c += "<div class=\"panel empty\"><b>Aucun trajet ne correspond à ces filtres.</b>Élargis ta recherche ou "
             "<a href=\"/covoiturage/proposer\">propose le tien</a>.</div>";
    const std::size_t first = static_cast<std::size_t>(page) * kPerPage;
    for (std::size_t i = first; i < hits.size() && i < first + kPerPage; ++i)
        c += card(*hits[i], {}, "", "");
    c += "</div>\n" + pagination("/covoiturage", params, page, hits.size()) + "</section>\n";

    c += "<aside class=\"side\"><div class=\"panel top\"><h3>Filtrer</h3><form class=\"filters\" action=\"/covoiturage\" "
         "method=\"get\"><label>Sens<select name=\"sens\">" + option("", "Aller et retour", sens) +
         option("aller", "Casablanca → ENSA (aller)", sens) + option("retour", "ENSA → Casablanca (retour)", sens) +
         "</select></label><label>Annonces<select name=\"annonce\">" + option("", "Offres et demandes", annonce) +
         option("offre", "Propose des places (offres)", annonce) + option("demande", "Cherche une place (demandes)", annonce) +
         "</select></label><label>Quartier<select name=\"quartier\">" + option("", "Tous les quartiers", quartier);
    for (const std::string& a : casablancaAreas())
        c += option(a, a, quartier);
    c += "</select></label><label>Participation max. (DH)<input name=\"prix\" type=\"number\" min=\"0\" max=\"1000\" "
         "step=\"5\" placeholder=\"ex. 20\" value=\"" + (maxPrice ? std::to_string(maxPrice) : "") +
         "\"></label><button class=\"btn navy\" type=\"submit\">Afficher les trajets</button>"
         "<a class=\"reset\" href=\"/covoiturage\">Réinitialiser</a></form></div>\n"
         "<div class=\"panel\"><h3>Bon à savoir</h3><ul class=\"tips\"><li>Convenez du point de rendez-vous et de "
         "l'heure avant le départ.</li><li>Le train Casablanca – Berrechid reste une alternative : vérifie les "
         "horaires sur le site de l'ONCF.</li><li>Partagez votre trajet avec un proche.</li></ul></div></aside>\n</div>\n";

    HttpResponse response;
    response.body = layout("Covoiturage Casablanca – Berrechid", "covoiturage", "", "", c);
    return response;
}

namespace {

/// « 07:30 », « 7h30 », « 7 h » -> « 7h30 » ; texte invalide -> "".
std::string normalizeTime(const std::string& raw) {
    int h = -1, m = 0;
    std::size_t i = 0;
    const std::string s = trim(raw);
    while (i < s.size() && !(s[i] >= '0' && s[i] <= '9'))
        ++i;
    if (i == s.size())
        return "";
    h = toInt(s.substr(i), -1);
    while (i < s.size() && s[i] >= '0' && s[i] <= '9')
        ++i;
    while (i < s.size() && !(s[i] >= '0' && s[i] <= '9'))
        ++i;
    if (i < s.size())
        m = toInt(s.substr(i), 0);
    if (h < 0 || h > 23 || m < 0 || m > 59)
        return "";
    char buf[16];
    std::snprintf(buf, sizeof buf, "%dh%02d", h, m);
    return buf;
}

const char* const kRideDays[] = {"lundi au vendredi", "lundi, mercredi et vendredi", "mardi et jeudi",
                                 "tous les jours de cours", "lundi matin et vendredi soir"};

} // namespace

HttpResponse Site::rideForm(const HttpRequest& req, const std::string& error) {
    const auto field = [&](const char* name) { return escape(req.get(name)); };
    const std::string annonce = req.get("annonce") == "demande" ? "demande" : "offre";
    const std::string sens = req.get("sens") == "retour" ? "retour" : "aller";
    const std::string area = req.get("quartier");
    const std::string days = req.get("jours");

    std::string c = "<div class=\"grid\">\n<section>\n<div class=\"panel top\"><span class=\"label\">Covoiturage</span>"
                    "<h2>" + std::string(annonce == "demande" ? "Chercher une place" : "Proposer un trajet") +
                    "</h2><p class=\"muted\" style=\"margin:0 0 16px\">Trajet entre Casablanca et l'ENSA Berrechid. "
                    "L'annonce apparaît tout de suite dans la liste et dans la recherche.</p>";
    if (!error.empty())
        c += "<div class=\"alert bad\">" + escape(error) + "</div>";
    c += "<form class=\"form\" action=\"/covoiturage/proposer\" method=\"post\"><fieldset><legend>Le trajet</legend>"
         "<div class=\"row2\"><label>Je…<select name=\"annonce\">" + option("offre", "propose des places dans ma voiture", annonce) +
         option("demande", "cherche une place", annonce) + "</select></label><label>Sens<select name=\"sens\">" +
         option("aller", "Casablanca → ENSA Berrechid (aller)", sens) + option("retour", "ENSA Berrechid → Casablanca (retour)", sens) +
         "</select></label></div><div class=\"row2\"><label>Quartier à Casablanca<select name=\"quartier\">";
    for (const std::string& a : casablancaAreas())
        c += option(a, a, area);
    c += "</select></label><label>Heure de départ<input name=\"depart\" type=\"time\" required value=\"" + field("depart") +
         "\"></label></div><label>Jours<select name=\"jours\">";
    for (const char* d : kRideDays)
        c += option(d, d, days);
    c += "</select></label></fieldset><fieldset><legend>Places et participation</legend><div class=\"row3\">"
         "<label>Places <small>(si tu proposes)</small><input name=\"places\" type=\"number\" min=\"1\" max=\"6\" value=\"" +
         (req.get("places").empty() ? std::string("3") : field("places")) + "\"></label>"
         "<label>Participation (DH / trajet)<input name=\"participation\" type=\"number\" min=\"0\" max=\"200\" step=\"5\" required value=\"" +
         (req.get("participation").empty() ? std::string("20") : field("participation")) + "\"></label>"
         "<label>Point de rendez-vous <small>(facultatif)</small><input name=\"rdv\" maxlength=\"60\" "
         "placeholder=\"ex. station de tramway\" value=\"" + field("rdv") + "\"></label></div></fieldset>"
         "<fieldset><legend>Toi</legend><div class=\"row2\"><label>Ton prénom <small>(et ta classe)</small>"
         "<input name=\"auteur\" maxlength=\"60\" required placeholder=\"ex. Salma (GI 4)\" value=\"" + field("auteur") + "\"></label>"
         "<label>Contact <small>(facultatif : WhatsApp ou e-mail)</small><input name=\"contact\" maxlength=\"60\" value=\"" +
         field("contact") + "\"></label></div><label>Précisions <small>(facultatif, 500 caractères)</small>"
         "<textarea name=\"note\" maxlength=\"500\" placeholder=\"ex. Non-fumeur, bagages légers, départ à l'heure…\">" +
         field("note") + "</textarea></label></fieldset><div><button class=\"btn\" type=\"submit\">Publier le trajet</button></div></form></div>\n"
         "</section>\n<aside class=\"side\"><div class=\"panel\"><h3>Conseils</h3><ul class=\"tips\"><li>Indique une heure "
         "réaliste, avec le retour si tu le fais.</li><li>La participation couvre le carburant et l'autoroute, pas un bénéfice.</li>"
         "<li>Ne donne un contact que si tu es à l'aise : sinon, précise « message via ADEI ».</li></ul></div>"
         "<div class=\"panel\"><a class=\"btn ghost block\" href=\"/covoiturage\">&larr; Voir les trajets</a></div></aside>\n</div>\n";
    HttpResponse response;
    response.body = layout("Proposer un trajet", "covoiturage", "", "", c);
    return response;
}

HttpResponse Site::rideSubmit(const HttpRequest& req) {
    const bool offer = req.get("annonce") != "demande";
    const bool back = req.get("sens") == "retour";
    const std::string area = req.get("quartier");
    const std::string days = req.get("jours");
    const std::string time = normalizeTime(req.get("depart"));
    const int seats = toInt(req.get("places"), 0);
    const int price = toInt(req.get("participation"), -1);
    const std::string meet = cleanFactValue(req.get("rdv"));
    const std::string contact = cleanFactValue(req.get("contact"));
    const std::string note = trim(req.get("note"));
    Document d;
    d.type = "covoiturage";
    d.author = trim(req.get("auteur"));
    d.place = area;

    std::string error;
    const auto& areas = casablancaAreas();
    if (std::find(areas.begin(), areas.end(), area) == areas.end())
        error = "Choisis un quartier de la liste.";
    else if (std::find(std::begin(kRideDays), std::end(kRideDays), days) == std::end(kRideDays))
        error = "Choisis les jours du trajet.";
    else if (time.empty())
        error = "Indique une heure de départ valide (ex. 07:30).";
    else if (offer && (seats < 1 || seats > 6))
        error = "Le nombre de places doit être compris entre 1 et 6.";
    else if (price < 0 || price > 200)
        error = "La participation doit être comprise entre 0 et 200 DH.";
    else if (meet.size() > 60 || contact.size() > 60)
        error = "Le rendez-vous et le contact font 60 caractères au maximum.";
    else if (d.author.size() < 2 || d.author.size() > 60)
        error = "Indique ton prénom (2 à 60 caractères).";
    else if (note.size() > 500)
        error = "Les précisions font 500 caractères au maximum.";
    if (!error.empty())
        return rideForm(req, error);

    const std::string route = back ? "ENSA Berrechid → " + area : area + " → ENSA Berrechid";
    d.title = std::string(offer ? "Covoiturage " : "Cherche covoiturage ") + route + " (" + days + ", " + time + ")";
    d.body = std::string("Annonce : ") + (offer ? "offre" : "demande") + ". Sens : " + (back ? "retour" : "aller") +
             ". Trajet : " + route + ". Jours : " + days + ". Départ : " + time + ".";
    if (offer)
        d.body += " Places : " + std::to_string(seats) + ".";
    d.body += " Participation : " + std::to_string(price) + " DH.";
    if (!meet.empty())
        d.body += " Rendez-vous : " + meet + ".";
    if (!contact.empty())
        d.body += " Contact : " + contact + ".";
    d.body += "\n" + (note.empty() ? std::string("Trajet Casablanca – Berrechid, ") + days + "." : note);

    const int id = engine_.publish(d);
    return HttpResponse::redirect("/doc?id=" + std::to_string(id) + "&publie=1");
}

// ===========================================================================
// Logement autour de l'ENSA Berrechid
// ===========================================================================

HttpResponse Site::housingPage(const HttpRequest& req) {
    const std::string kind = lower(req.get("type"));
    const std::string area = trim(req.get("secteur"));
    const int maxRent = std::clamp(toInt(req.get("loyer"), 0), 0, 100000);
    const bool furnished = req.get("meuble") == "1";
    const bool byPrice = req.get("tri") == "prix";
    const int page = std::clamp(toInt(req.get("p"), 0), 0, 1000);
    const std::vector<std::pair<std::string, std::string>> params = {
        {"type", kind}, {"secteur", area}, {"loyer", maxRent ? std::to_string(maxRent) : ""},
        {"meuble", furnished ? "1" : ""}, {"tri", byPrice ? "prix" : ""}};

    std::vector<std::pair<int, const Document*>> found; // (loyer, annonce)
    for (const Document* d : engine_.latest("logement", std::numeric_limits<std::size_t>::max())) {
        const Facts f = parseFacts(d->body);
        if (!isHousing(*d, f))
            continue;
        const int rent = firstNumber(factOf(f, "Loyer"), 0);
        if (!kind.empty() && lower(factOf(f, "Type")).rfind(kind, 0) != 0)
            continue;
        if (!area.empty() && d->place != area)
            continue;
        if (maxRent > 0 && rent > maxRent)
            continue;
        if (furnished && factOf(f, "Meublé") != "oui")
            continue;
        found.emplace_back(rent, d);
    }
    if (byPrice)
        std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    std::string c = "<div class=\"grid\">\n<section>\n<div class=\"panel top\"><span class=\"label\">Logement</span>"
                    "<h2>Se loger près de l'ENSA Berrechid</h2><p class=\"muted\" style=\"margin:0\">Chambres, studios "
                    "et appartements à partager, proposés par des étudiants. Visite sur place et contrat écrit avant "
                    "tout versement.</p><div class=\"actions\"><a class=\"btn\" href=\"/logement/proposer\">Proposer un logement</a>"
                    "<a class=\"btn ghost\" href=\"/covoiturage\">Habiter Casablanca : voir les trajets</a></div></div>\n";
    c += "<div class=\"panel\" style=\"margin-top:16px\"><p class=\"count\">" + html::number(static_cast<long long>(found.size())) +
         " <small>logement" + (found.size() > 1 ? "s" : "") + "</small></p></div>\n<div class=\"results\">";
    if (found.empty())
        c += "<div class=\"panel empty\"><b>Aucun logement ne correspond à ces filtres.</b>Augmente le loyer maximum ou "
             "retire un filtre.</div>";
    const std::size_t first = static_cast<std::size_t>(page) * kPerPage;
    for (std::size_t i = first; i < found.size() && i < first + kPerPage; ++i)
        c += card(*found[i].second, {}, "", "");
    c += "</div>\n" + pagination("/logement", params, page, found.size()) + "</section>\n";

    c += "<aside class=\"side\"><div class=\"panel top\"><h3>Filtrer</h3><form class=\"filters\" action=\"/logement\" "
         "method=\"get\"><label>Type<select name=\"type\">" + option("", "Tous les types", kind) +
         option("chambre", "Chambre", kind) + option("studio", "Studio", kind) + option("appartement", "Appartement", kind) +
         "</select></label><label>Secteur<select name=\"secteur\">" + option("", "Tous les secteurs", area);
    for (const HousingArea& a : housingAreas())
        c += option(a.name, a.name, area);
    c += "</select></label><label>Loyer max. (DH / mois)<input name=\"loyer\" type=\"number\" min=\"0\" step=\"100\" "
         "placeholder=\"ex. 1200\" value=\"" + (maxRent ? std::to_string(maxRent) : "") + "\"></label>"
         "<label class=\"check\"><input type=\"checkbox\" name=\"meuble\" value=\"1\"" + (furnished ? " checked" : "") +
         "> Meublé uniquement</label><label>Trier par<select name=\"tri\">" + option("", "Plus récents", byPrice ? "prix" : "") +
         option("prix", "Loyer croissant", byPrice ? "prix" : "") +
         "</select></label><button class=\"btn navy\" type=\"submit\">Afficher les logements</button>"
         "<a class=\"reset\" href=\"/logement\">Réinitialiser</a></form></div>\n"
         "<div class=\"panel\"><h3>Avant de signer</h3><ul class=\"tips\"><li>Visite le logement et rencontre le "
         "propriétaire ou les colocataires.</li><li>Demande un contrat ou un reçu pour la caution.</li>"
         "<li>Vérifie ce que couvrent les charges (eau, électricité, Wi-Fi).</li></ul></div></aside>\n</div>\n";

    HttpResponse response;
    response.body = layout("Logement près de l'ENSA", "logement", "", "", c);
    return response;
}

namespace {
const char* const kHousingKinds[] = {"Chambre en colocation", "Studio meublé", "Appartement à partager",
                                     "Chambre chez l'habitant"};
const char* const kHousingProfiles[] = {"étudiant(e)s de l'ENSA", "étudiantes uniquement", "étudiants uniquement",
                                        "colocataires calmes et sérieux"};
} // namespace

HttpResponse Site::housingForm(const HttpRequest& req, const std::string& error) {
    const auto field = [&](const char* name) { return escape(req.get(name)); };
    const auto value = [&](const char* name, const char* fallback) {
        return req.get(name).empty() ? std::string(fallback) : escape(req.get(name));
    };
    std::string c = "<div class=\"grid\">\n<section>\n<div class=\"panel top\"><span class=\"label\">Logement</span>"
                    "<h2>Proposer un logement</h2><p class=\"muted\" style=\"margin:0 0 16px\">Une chambre, un studio ou "
                    "une place en colocation près de l'ENSA Berrechid.</p>";
    if (!error.empty())
        c += "<div class=\"alert bad\">" + escape(error) + "</div>";
    c += "<form class=\"form\" action=\"/logement/proposer\" method=\"post\"><fieldset><legend>Le logement</legend>"
         "<div class=\"row2\"><label>Type<select name=\"type\">";
    for (const char* k : kHousingKinds)
        c += option(k, k, req.get("type"));
    c += "</select></label><label>Secteur<select name=\"secteur\">";
    for (const HousingArea& a : housingAreas())
        c += option(a.name, a.name, req.get("secteur"));
    c += "</select></label></div><div class=\"row3\"><label>Loyer (DH / mois)<input name=\"loyer\" type=\"number\" min=\"200\" "
         "max=\"10000\" step=\"50\" required value=\"" + field("loyer") + "\"></label><label>Charges<select name=\"charges\">" +
         option("comprises", "comprises", req.get("charges")) + option("hors charges", "hors charges", req.get("charges")) +
         "</select></label><label>Meublé<select name=\"meuble\">" + option("oui", "oui", req.get("meuble")) +
         option("non", "non", req.get("meuble")) + "</select></label></div><div class=\"row3\">"
         "<label>Chambres<input name=\"chambres\" type=\"number\" min=\"1\" max=\"10\" value=\"" + value("chambres", "1") + "\"></label>"
         "<label>Surface (m²)<input name=\"surface\" type=\"number\" min=\"5\" max=\"300\" value=\"" + field("surface") + "\"></label>"
         "<label>Disponible dès <small>(ex. 1er septembre)</small><input name=\"dispo\" maxlength=\"30\" required value=\"" +
         field("dispo") + "\"></label></div><label>Profil recherché<select name=\"profil\">";
    for (const char* p : kHousingProfiles)
        c += option(p, p, req.get("profil"));
    c += "</select></label></fieldset><fieldset><legend>Toi</legend><div class=\"row2\"><label>Ton prénom <small>(et ta classe)</small>"
         "<input name=\"auteur\" maxlength=\"60\" required placeholder=\"ex. Yassine (GI 3)\" value=\"" + field("auteur") + "\"></label>"
         "<label>Contact <small>(facultatif : WhatsApp ou e-mail)</small><input name=\"contact\" maxlength=\"60\" value=\"" +
         field("contact") + "\"></label></div><label>Description <small>(facultatif, 800 caractères)</small>"
         "<textarea name=\"note\" maxlength=\"800\" placeholder=\"ex. Wi-Fi, cuisine équipée, visite le week-end…\">" +
         field("note") + "</textarea></label></fieldset><div><button class=\"btn\" type=\"submit\">Publier le logement</button></div></form></div>\n"
         "</section>\n<aside class=\"side\"><div class=\"panel\"><h3>Conseils</h3><ul class=\"tips\"><li>Annonce le loyer réel et ce que "
         "couvrent les charges.</li><li>Précise le profil recherché et les règles de vie.</li><li>Pas de photo de pièce d'identité ni de "
         "document privé dans l'annonce.</li></ul></div><div class=\"panel\"><a class=\"btn ghost block\" href=\"/logement\">"
         "&larr; Voir les logements</a></div></aside>\n</div>\n";
    HttpResponse response;
    response.body = layout("Proposer un logement", "logement", "", "", c);
    return response;
}

HttpResponse Site::housingSubmit(const HttpRequest& req) {
    const std::string kind = req.get("type"), areaName = req.get("secteur"), charges = req.get("charges");
    const std::string furnished = req.get("meuble"), profile = req.get("profil");
    const int rent = toInt(req.get("loyer"), -1), rooms = toInt(req.get("chambres"), 0);
    const int surface = toInt(req.get("surface"), 0);
    const std::string dispo = cleanFactValue(req.get("dispo"));
    const std::string contact = cleanFactValue(req.get("contact"));
    const std::string note = trim(req.get("note"));
    Document d;
    d.type = "logement";
    d.author = trim(req.get("auteur"));
    d.place = areaName;

    const HousingArea* area = nullptr;
    for (const HousingArea& a : housingAreas())
        if (areaName == a.name)
            area = &a;
    const auto in = [](const char* const* first, std::size_t n, const std::string& v) {
        return std::find(first, first + n, v) != first + n;
    };
    std::string error;
    if (!in(kHousingKinds, 4, kind))
        error = "Choisis un type de logement.";
    else if (!area)
        error = "Choisis un secteur de la liste.";
    else if (rent < 200 || rent > 10000)
        error = "Le loyer doit être compris entre 200 et 10 000 DH par mois.";
    else if (charges != "comprises" && charges != "hors charges")
        error = "Indique si les charges sont comprises.";
    else if (furnished != "oui" && furnished != "non")
        error = "Indique si le logement est meublé.";
    else if (rooms < 1 || rooms > 10)
        error = "Le nombre de chambres doit être compris entre 1 et 10.";
    else if (surface != 0 && (surface < 5 || surface > 300))
        error = "La surface doit être comprise entre 5 et 300 m².";
    else if (dispo.size() < 2 || dispo.size() > 30)
        error = "Indique la date de disponibilité (2 à 30 caractères).";
    else if (!in(kHousingProfiles, 4, profile))
        error = "Choisis un profil recherché.";
    else if (contact.size() > 60)
        error = "Le contact fait 60 caractères au maximum.";
    else if (d.author.size() < 2 || d.author.size() > 60)
        error = "Indique ton prénom (2 à 60 caractères).";
    else if (note.size() > 800)
        error = "La description fait 800 caractères au maximum.";
    if (!error.empty())
        return housingForm(req, error);

    d.title = kind + " – " + areaName + " – " + std::to_string(rent) + " DH/mois";
    d.body = "Type : " + kind + ". Loyer : " + std::to_string(rent) + " DH/mois. Charges : " + charges +
             ". Chambres : " + std::to_string(rooms) + ".";
    if (surface > 0)
        d.body += " Surface : " + std::to_string(surface) + " m².";
    d.body += " Meublé : " + furnished + ". Distance ENSA : " + area->distance + ". Disponible : " + dispo +
              ". Profil : " + profile + ".";
    if (!contact.empty())
        d.body += " Contact : " + contact + ".";
    d.body += "\n" + (note.empty() ? std::string("Visite possible sur rendez-vous.") : note);

    const int id = engine_.publish(d);
    return HttpResponse::redirect("/doc?id=" + std::to_string(id) + "&publie=1");
}

// ===========================================================================
// Une publication
// ===========================================================================

HttpResponse Site::documentPage(const HttpRequest& req) {
    const int id = toInt(req.get("id"), 0);
    const std::string q = trim(req.get("q"));
    const std::string type = findCategory(req.get("type")) ? req.get("type") : "";
    const std::optional<Document> doc = engine_.documentFromDatabase(id); // SELECT ... WHERE id = ?

    std::string c = "<div class=\"grid\">\n<section>\n<div class=\"panel doc top\">";
    c += "<a class=\"back\" href=\"" + (q.empty() && type.empty() ? std::string("/") : searchHref(q, type)) +
         "\">&larr; " + (q.empty() ? "Retour" : "Retour aux résultats") + "</a>\n";
    if (!doc) {
        c += "<h2>Publication introuvable</h2><p class=\"muted\">Cette publication n'existe pas ou a été supprimée.</p>"
             "</div></section>" + sidebar() + "</div>";
        return HttpResponse::notFound(layout("Introuvable", "", q, type, c));
    }
    const std::vector<std::string> terms = Tokenizer::tokenize(q);

    if (req.get("publie") == "1")
        c += "<div class=\"alert good\">Ta publication est en ligne : elle apparaît déjà dans les "
             "recherches. <a href=\"" + searchHref(doc->title, "") + "\">Vérifie&nbsp;!</a></div>";

    const Facts f = parseFacts(doc->body);
    const auto fact = [&](const char* label, const std::string& value, bool key = false) {
        return value.empty() ? std::string()
                             : std::string("<div") + (key ? " class=\"key\"" : "") + "><dt>" + label + "</dt><dd>" +
                                   escape(value) + "</dd></div>";
    };
    std::string body = doc->body; // texte affiché sous la fiche
    c += badge(doc->type) + "<h2>" + html::highlight(doc->title, terms) + "</h2>\n<dl class=\"facts\">";
    if (isRide(*doc, f)) {
        body = freeText(doc->body);
        c += fact("Départ", factOf(f, "Départ"), true);
        c += fact("Participation", factOf(f, "Participation") + " par trajet", true);
        c += fact("Trajet", factOf(f, "Trajet"));
        c += fact("Jours", factOf(f, "Jours"));
        c += fact(factOf(f, "Annonce") == "demande" ? "Annonce" : "Places", factOf(f, "Annonce") == "demande"
                                                                               ? std::string("Recherche une place")
                                                                               : factOf(f, "Places"));
        c += fact("Rendez-vous", factOf(f, "Rendez-vous"));
        c += fact("Contact", factOf(f, "Contact"));
    } else if (isHousing(*doc, f)) {
        body = freeText(doc->body);
        c += fact("Loyer", factOf(f, "Loyer") + ", " + factOf(f, "Charges"), true);
        c += fact("Distance de l'ENSA", factOf(f, "Distance ENSA"), true);
        c += fact("Type", factOf(f, "Type"));
        c += fact("Secteur", doc->place);
        c += fact("Chambres", factOf(f, "Chambres"));
        c += fact("Surface", factOf(f, "Surface"));
        c += fact("Meublé", factOf(f, "Meublé"));
        c += fact("Disponible dès", factOf(f, "Disponible"));
        c += fact("Profil recherché", factOf(f, "Profil"));
        c += fact("Contact", factOf(f, "Contact"));
    } else {
        c += "<div><dt>Filière</dt><dd>" + escape(filiereLabel(doc->filiere)) + "</dd></div>";
        if (!doc->place.empty())
            c += "<div><dt>Lieu</dt><dd>" + escape(doc->place) + "</dd></div>";
    }
    c += "<div><dt>Publié le</dt><dd>" + html::frenchDate(doc->date) + "</dd></div>";
    c += "<div><dt>Par</dt><dd>" + escape(doc->author) + "</dd></div></dl>\n<div class=\"text\">";
    std::size_t start = 0;
    while (start <= body.size()) {
        std::size_t end = body.find('\n', start);
        if (end == std::string::npos)
            end = body.size();
        const std::string para = trim(body.substr(start, end - start));
        if (!para.empty())
            c += "<p>" + html::highlight(para, terms) + "</p>";
        start = end + 1;
    }
    c += "</div></div>\n";

    // Autres publications de la même rubrique
    std::string more;
    int shown = 0;
    for (const Document* d : engine_.latest(doc->type, 4))
        if (d->id != doc->id && shown < 3) {
            more += card(*d, {}, "", "");
            ++shown;
        }
    if (!more.empty()) {
        const Category* k = findCategory(doc->type);
        c += "<div class=\"panel\" style=\"margin-top:16px\"><h3>Aussi dans « " + escape(k ? k->label : "") +
             " »</h3></div><div class=\"results\">" + more + "</div>";
    }
    c += "</section>\n" + sidebar() + "</div>\n";

    HttpResponse response;
    const std::string active = doc->type == "covoiturage" ? "covoiturage" : doc->type == "logement" ? "logement" : "";
    response.body = layout(doc->title, active, q, type, c);
    return response;
}

// ===========================================================================
// Publier (autres rubriques)
// ===========================================================================

HttpResponse Site::publishPage(const HttpRequest& req, const std::string& error) {
    const auto field = [&](const char* name) { return escape(req.form.count(name) ? req.form.at(name) : ""); };
    const std::string chosenType = req.form.count("type") ? req.form.at("type") : "stage";
    const std::string chosenFil = req.form.count("filiere") ? req.form.at("filiere") : "";

    std::string c = "<div class=\"grid\">\n<section>\n<div class=\"panel top\"><h2>Publier une annonce</h2>"
                    "<p class=\"muted\" style=\"margin:0 0 16px\">Ton annonce sera visible par tous les étudiants "
                    "dès que tu cliques sur « Publier ». Pour un trajet ou un logement, utilise le formulaire dédié.</p>"
                    "<div class=\"actions\" style=\"margin:-4px 0 16px\"><a class=\"btn ghost\" href=\"/covoiturage/proposer\">"
                    "Proposer un trajet</a><a class=\"btn ghost\" href=\"/logement/proposer\">Proposer un logement</a></div>";
    if (!error.empty())
        c += "<div class=\"alert bad\">" + escape(error) + "</div>";
    c += "<form class=\"form\" action=\"/publier\" method=\"post\">"
         "<div class=\"row2\"><label>Rubrique<select name=\"type\">";
    for (const Category& k : categories())
        if (k.userCanPost && std::string(k.code) != "covoiturage" && std::string(k.code) != "logement")
            c += std::string("<option value=\"") + k.code + "\"" + (chosenType == k.code ? " selected" : "") + ">" +
                 escape(k.label) + "</option>";
    c += "</select></label><label>Filière concernée<select name=\"filiere\"><option value=\"\">Toutes les filières</option>";
    for (const Filiere& f : filieres())
        c += "<option value=\"" + f.code + "\"" + (chosenFil == f.code ? " selected" : "") + ">" + escape(f.name) +
             "</option>";
    c += "</select></label></div>"
         "<label>Titre <small>(5 à 120 caractères)</small><input name=\"titre\" maxlength=\"120\" required "
         "placeholder=\"ex. Stage PFE data engineering – Atlas Data (Casablanca)\" value=\"" + field("titre") + "\"></label>"
         "<label>Texte <small>(10 à 2000 caractères)</small><textarea name=\"contenu\" maxlength=\"2000\" required "
         "placeholder=\"Donne tous les détails utiles : dates, contact, état de l'objet…\">" + field("contenu") +
         "</textarea></label><div class=\"row2\">"
         "<label>Ton prénom <small>(et ta classe)</small><input name=\"auteur\" maxlength=\"60\" required "
         "placeholder=\"ex. Salma (GI 4)\" value=\"" + field("auteur") + "\"></label>"
         "<label>Lieu <small>(facultatif)</small><input name=\"lieu\" maxlength=\"80\" "
         "placeholder=\"ex. Casablanca, bibliothèque…\" value=\"" + field("lieu") + "\"></label></div>"
         "<div><button class=\"btn\" type=\"submit\">Publier</button></div></form></div>\n</section>\n"
         "<aside class=\"side\"><div class=\"panel\"><h3>Conseils pour une bonne annonce</h3>"
         "<ul class=\"tips\"><li>Un titre court et précis : ce qu'on cherche ou propose, et où.</li>"
         "<li>Les mots que les autres vont taper : ville, module, objet, filière…</li>"
         "<li>Les détails pratiques : dates, prix, comment te contacter.</li>"
         "<li>Pas de numéro de carte, de mot de passe ou d'information privée.</li></ul></div></aside>\n</div>\n";

    HttpResponse response;
    response.body = layout("Publier", "", "", "", c);
    return response;
}

HttpResponse Site::publishSubmit(const HttpRequest& req) {
    Document d;
    d.type = req.get("type");
    d.filiere = req.get("filiere");
    d.title = trim(req.get("titre"));
    d.body = trim(req.get("contenu"));
    d.author = trim(req.get("auteur"));
    d.place = trim(req.get("lieu"));

    const Category* k = findCategory(d.type);
    std::string error;
    if (d.type == "covoiturage" || d.type == "logement")
        error = "Pour un trajet ou un logement, utilise le formulaire dédié.";
    else if (!k || !k->userCanPost)
        error = "Choisis une rubrique.";
    else if (!d.filiere.empty() && !findFiliere(d.filiere))
        error = "Filière inconnue.";
    else if (d.title.size() < 5 || d.title.size() > 120)
        error = "Le titre doit faire entre 5 et 120 caractères.";
    else if (d.body.size() < 10 || d.body.size() > 2000)
        error = "Le texte doit faire entre 10 et 2000 caractères.";
    else if (d.author.size() < 2 || d.author.size() > 60)
        error = "Indique ton prénom (2 à 60 caractères).";
    else if (d.place.size() > 80)
        error = "Le lieu est trop long (80 caractères maximum).";
    if (!error.empty())
        return publishPage(req, error);

    const int id = engine_.publish(d); // INSERT (transaction) + ajout dans l'index
    // Redirection vers la page de la publication (motif « Post / Redirect / Get »).
    return HttpResponse::redirect("/doc?id=" + std::to_string(id) + "&publie=1");
}

} // namespace ensab
