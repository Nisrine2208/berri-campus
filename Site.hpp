// Site.hpp — Les pages du site ENSAB Student, fabriquées en C++ (aucun JavaScript).
//
//   GET  /                 accueil, recherche (?q=...&type=...&p=...)
//   GET  /doc?id=12        une publication, relue dans SQLite
//   GET  /covoiturage      trajets Casablanca <-> ENSA Berrechid (filtres : sens, quartier, prix...)
//   GET  /covoiturage/proposer   formulaire d'un trajet (POST : enregistre + indexe)
//   GET  /logement         logements autour de l'ENSA (filtres : type, secteur, loyer...)
//   GET  /logement/proposer      formulaire d'un logement (POST : enregistre + indexe)
//   GET  /publier          formulaire de publication des autres rubriques
//   POST /publier          enregistre dans SQLite + indexe
#pragma once

#include <string>

#include "HttpServer.hpp"
#include "SearchEngine.hpp"

namespace ensab {

const char* styleSheet(); // Style.cpp

class Site {
public:
    explicit Site(SearchEngine& engine) : engine_(engine) {}

    /// Point d'entrée : choisit la page selon le chemin demandé.
    HttpResponse handle(const HttpRequest& req);

private:
    SearchEngine& engine_;

    HttpResponse homeOrSearch(const HttpRequest& req);
    HttpResponse documentPage(const HttpRequest& req);
    HttpResponse publishPage(const HttpRequest& req, const std::string& error);
    HttpResponse publishSubmit(const HttpRequest& req);
    HttpResponse ridesPage(const HttpRequest& req);
    HttpResponse rideForm(const HttpRequest& req, const std::string& error);
    HttpResponse rideSubmit(const HttpRequest& req);
    HttpResponse housingPage(const HttpRequest& req);
    HttpResponse housingForm(const HttpRequest& req, const std::string& error);
    HttpResponse housingSubmit(const HttpRequest& req);

    /// Habillage commun : <head>, bandeau avec la barre de recherche, pied de page.
    std::string layout(const std::string& title, const std::string& active,
                       const std::string& query, const std::string& category,
                       const std::string& content) const;
    std::string sidebar() const;
};

} // namespace ensab
