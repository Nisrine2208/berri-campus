#include "Document.hpp"

#include <algorithm>

namespace ensab {

std::string Document::searchableText() const {
    std::string text = title;
    text += ' ';
    text += body;
    text += ' ';
    text += place;
    text += ' ';
    text += author;
    if (const Filiere* f = findFiliere(filiere)) {
        text += ' ';
        text += f->code;
        text += ' ';
        text += f->name;
    }
    if (const Category* c = findCategory(type)) {
        text += ' ';
        text += c->label;
    }
    return text;
}

const std::vector<Category>& categories() {
    static const std::vector<Category> list = {
        {"faq", "Questions fréquentes", "&#10067;", false},
        {"evenement", "Clubs et événements", "&#127881;", true},
        {"stage", "Stages", "&#128188;", true},
        {"covoiturage", "Covoiturage", "&#128663;", true},
        {"logement", "Logement", "&#127968;", true},
        {"objet", "Objets perdus et trouvés", "&#128269;", true},
        {"cours", "Ressources de cours", "&#128218;", true},
    };
    return list;
}

const Category* findCategory(const std::string& code) {
    for (const Category& c : categories())
        if (code == c.code)
            return &c;
    return nullptr;
}

namespace {
const char* const kFactKeys[] = {"Annonce", "Sens", "Trajet", "Jours", "Départ", "Retour", "Places", "Participation",
                                 "Rendez-vous", "Type", "Loyer", "Charges", "Chambres", "Surface", "Meublé",
                                 "Distance ENSA", "Disponible", "Profil", "Contact"};
}

Facts parseFacts(const std::string& body) {
    Facts facts;
    const std::string head = body.substr(0, body.find('\n'));
    for (const char* key : kFactKeys) {
        const std::string marker = std::string(key) + " : ";
        std::size_t pos = 0;
        while ((pos = head.find(marker, pos)) != std::string::npos) {
            const bool atStart = pos == 0 || (pos >= 2 && head.compare(pos - 2, 2, ". ") == 0);
            if (!atStart) {
                pos += marker.size();
                continue;
            }
            const std::size_t from = pos + marker.size();
            std::size_t end = from;
            while (end < head.size() && !(head[end] == '.' && (end + 1 == head.size() || head[end + 1] == ' ')))
                ++end;
            facts[key] = head.substr(from, end - from);
            break;
        }
    }
    return facts;
}

std::string freeText(const std::string& body) {
    const std::size_t nl = body.find('\n');
    return nl == std::string::npos ? std::string() : body.substr(nl + 1);
}

std::string cleanFactValue(const std::string& value) {
    std::string out;
    for (std::size_t i = 0; i < value.size(); ++i) {
        const char c = value[i];
        // « . » suivi d'un espace (ou final) sépare les segments ; « mail.ma » reste intact.
        const bool separator = c == '.' && (i + 1 == value.size() || value[i + 1] == ' ' || value[i + 1] == '\n');
        out += (separator || c == '\n' || c == '\r') ? ' ' : c;
    }
    const auto notSpace = [](unsigned char c) { return c != ' ' && c != '\t'; };
    out.erase(out.begin(), std::find_if(out.begin(), out.end(), notSpace));
    out.erase(std::find_if(out.rbegin(), out.rend(), notSpace).base(), out.end());
    return out;
}

const std::vector<std::string>& casablancaAreas() {
    static const std::vector<std::string> list = {
        "Casablanca Maârif",        "Casablanca Oasis",     "Casablanca Gauthier",   "Casablanca Derb Sultan",
        "Casablanca Hay Hassani",   "Casablanca Aïn Chock", "Casablanca Sidi Maârouf", "Casablanca Aïn Sebaâ",
        "Casablanca Sidi Moumen",   "Casablanca Californie", "Casablanca Belvédère", "Casablanca Voyageurs (gare)",
        "Bouskoura",                "Nouaceur"};
    return list;
}

const std::vector<HousingArea>& housingAreas() {
    static const std::vector<HousingArea> list = {
        {"Berrechid près de l'ENSA", "5 min à pied"},
        {"Berrechid gare", "10 min en taxi"},
        {"Berrechid centre-ville", "10 min en taxi"},
        {"Berrechid Taqadom", "15 min en taxi"},
        {"Settat centre", "30 min en grand taxi"},
    };
    return list;
}

const std::vector<Club>& clubs() {
    static const std::vector<Club> list = {
        {"ADEI ENSA Berrechid", "Bureau des étudiants", "ADEI", ""},
        {"Aero Club ENSAB", "Aéronautique et robotique", "Aero Club", "AERO"},
        {"Enactus ENSA Berrechid", "Entrepreneuriat social", "Enactus", ""},
        {"Club Rotaract ENSA Berrechid", "Social et humanitaire", "Rotaract", ""},
        {"Lions Club ENSA Berrechid", "Solidarité et citoyenneté", "Lions", ""},
        {"Club Sportif ENSA Berrechid", "Sport et tournois", "Club Sportif", ""},
    };
    return list;
}

const std::vector<Filiere>& filieres() {
    static const std::vector<Filiere> list = {
        {"CP", "Cycle préparatoire intégré", "Préparatoire"},
        {"ISIBD", "Ingénierie des Systèmes d'Information et Big Data", "Ingénieur"},
        {"GI", "Génie Informatique", "Ingénieur"},
        {"AERO", "Ingénierie de l'Aéronautique", "Ingénieur"},
        {"GEE", "Génie Énergétique et Environnement", "Ingénieur"},
        {"GMSI", "Génie Mécatronique et Systèmes Intelligents", "Ingénieur"},
        {"ASD", "Automobile et Solutions Digitales", "Ingénieur"},
    };
    return list;
}

const Filiere* findFiliere(const std::string& code) {
    for (const Filiere& f : filieres())
        if (code == f.code)
            return &f;
    return nullptr;
}

} // namespace ensab
