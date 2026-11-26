// Document.hpp — Une publication de la plateforme (fiche FAQ, annonce, stage...).
#pragma once

#include <map>
#include <string>
#include <vector>

namespace ensab {

struct Document {
    int id = 0;
    std::string type;    // code de la catégorie : faq, evenement, stage, covoiturage...
    std::string title;
    std::string body;
    std::string filiere; // code de filière (ISIBD, GI...) ou vide si tout le monde est concerné
    std::string author;
    std::string place;
    std::string date;    // AAAA-MM-JJ

    /// Texte réellement indexé : titre + contenu + lieu + auteur + filière + catégorie.
    std::string searchableText() const;
};

struct Category {
    const char* code;
    const char* label;
    const char* icon;   // entité HTML d'un emoji
    bool userCanPost;   // proposée dans le formulaire « Publier »
};

/// Les 7 catégories de la plateforme.
const std::vector<Category>& categories();
const Category* findCategory(const std::string& code);

struct Filiere {
    std::string code;
    std::string name;
    std::string cycle;
};

struct Club {
    const char* name;
    const char* domain;
    const char* searchQuery; // mots pour retrouver ses annonces
    const char* filiere;     // filière la plus concernée, "" = tout le monde
};

/// Les clubs de l'ENSA Berrechid.
const std::vector<Club>& clubs();

// ---------------------------------------------------------------------------
// Annonces de covoiturage et de logement : champs structurés.
//
// Pas de colonne en plus dans SQLite : le premier paragraphe du texte contient des
// segments « Clé : valeur. » (ex. « Départ : 7h30. Places : 3. Participation : 20 DH. »).
// Ils restent indexés (donc cherchables) et le site les relit pour afficher une fiche.
// ---------------------------------------------------------------------------
using Facts = std::map<std::string, std::string>;

/// Relit les segments « Clé : valeur. » du premier paragraphe de `body`.
Facts parseFacts(const std::string& body);

/// Texte libre d'une annonce structurée : ce qui suit le premier paragraphe.
std::string freeText(const std::string& body);

/// Nettoie une valeur saisie : ni « . » final/suivi d'un espace, ni saut de ligne (ils séparent les segments).
std::string cleanFactValue(const std::string& value);

/// Quartiers de départ à Casablanca (libellés complets, ex. « Casablanca Maârif »).
const std::vector<std::string>& casablancaAreas();

/// Secteurs de logement autour de l'ENSA Berrechid et distance indicative jusqu'à l'école.
struct HousingArea {
    const char* name;
    const char* distance;
};
const std::vector<HousingArea>& housingAreas();

/// Filières de l'ENSA Berrechid (cycle préparatoire + cycle ingénieur).
const std::vector<Filiere>& filieres();
const Filiere* findFiliere(const std::string& code);

} // namespace ensab
