#include "DataGenerator.hpp"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>

namespace ensab {

namespace {

// ---------------------------------------------------------------------------
// Générateur pseudo-aléatoire reproductible (xorshift32) : la même graine
// donne toujours la même suite de nombres.
// ---------------------------------------------------------------------------
class Rng {
public:
    explicit Rng(unsigned seed) : state_(seed ? seed : 42u) {}
    std::uint32_t next() {
        std::uint32_t x = state_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        return state_ = x;
    }
    int between(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint32_t>(hi - lo + 1)); }
    template <class T, std::size_t N>
    const T& pick(const T (&arr)[N]) { return arr[next() % N]; }

private:
    std::uint32_t state_;
};

std::string format(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
std::string format(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return buf;
}

/// Date de publication : `offset` jours après le 1er septembre 2025.
std::string dateFromOffset(int offset) {
    static const int monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int year = 2025, month = 9, day = 1 + offset;
    while (day > monthDays[month - 1]) {
        day -= monthDays[month - 1];
        if (++month > 12) {
            month = 1;
            ++year;
        }
    }
    return format("%04d-%02d-%02d", year, month, day);
}

std::string frenchDate(int offset) {
    static const char* const months[] = {"janvier", "février", "mars", "avril", "mai", "juin",
                                         "juillet", "août", "septembre", "octobre", "novembre", "décembre"};
    const std::string iso = dateFromOffset(offset);
    const int m = std::stoi(iso.substr(5, 2)), d = std::stoi(iso.substr(8, 2));
    return format("%d %s", d, months[m - 1]);
}

// ---------------------------------------------------------------------------
// 1. Questions fréquentes écrites à la main
// ---------------------------------------------------------------------------
struct Faq {
    const char* title;
    const char* body;
    const char* filiere;
    const char* place;
};

const Faq kFaqs[] = {
    {"Comment se passe le choix de filière après le cycle préparatoire ?",
     "À la fin du cycle préparatoire, chaque étudiant classe toutes les filières ouvertes par ordre de préférence "
     "sur la plateforme de l'école. Pour chaque filière, une moyenne pondérée est calculée à partir des notes des "
     "modules : chaque module a un coefficient qui reflète son importance comme prérequis pour la filière. Les "
     "étudiants sont classés par ordre de mérite selon cette moyenne et affectés à leur premier vœu tant qu'il reste "
     "des places, puis au vœu suivant, et ainsi de suite. En cas d'égalité, le classement général départage.",
     "CP", "Plateforme de choix de filière"},
    {"Quelles sont les filières du cycle ingénieur ?",
     "Le cycle ingénieur commence en 3e année. Filières : Ingénierie des Systèmes d'Information et Big Data (ISIBD), "
     "Génie Informatique (GI), Ingénierie de l'Aéronautique, Génie Énergétique et Environnement, Génie Mécatronique "
     "et Systèmes Intelligents, Automobile et Solutions Digitales. Les places ouvertes peuvent changer chaque année : "
     "vérifie la liste affichée par l'école avant de faire tes vœux.",
     "CP", "Scolarité"},
    {"Comment obtenir un certificat de scolarité ?",
     "Fais la demande au guichet du service de scolarité avec ta carte d'étudiant. Pense à demander plusieurs "
     "exemplaires si tu en as besoin pour la bourse, la banque, une demande de visa ou une réduction de transport.",
     "", "Service de scolarité"},
    {"Comment obtenir mon relevé de notes ?",
     "Les relevés de notes sont délivrés par le service de scolarité après les délibérations du semestre. "
     "Si une note te semble erronée, signale-le rapidement à ton responsable de filière.",
     "", "Service de scolarité"},
    {"Comment justifier une absence à un examen ?",
     "Dépose ton justificatif (certificat médical, convocation officielle...) au service de scolarité le plus tôt "
     "possible après l'examen, en respectant le délai fixé par le règlement des études. Garde une copie.",
     "", "Service de scolarité"},
    {"Comment se passent les rattrapages ?",
     "Après la session normale, les étudiants qui n'ont pas validé un module peuvent passer la session de rattrapage. "
     "Le calendrier et la liste des étudiants concernés sont affichés après les délibérations. Les règles de "
     "validation et de compensation sont fixées par le règlement pédagogique.",
     "", "Tableau d'affichage"},
    {"Comment consulter ma copie d'examen ?",
     "Après l'affichage des notes, une séance de consultation des copies est en général organisée par l'enseignant. "
     "Si tu as un doute sur une note, demande une consultation pendant cette séance.",
     "", "Salle de cours"},
    {"Où trouver mon emploi du temps ?",
     "Les emplois du temps sont affichés sur les tableaux de chaque niveau et partagés par les délégués de classe. "
     "Les changements de salle ou de créneau sont annoncés au même endroit : vérifie avant de venir.",
     "", "Tableau d'affichage"},
    {"Comment demander la bourse d'études ?",
     "La demande de bourse se fait en ligne sur la plateforme nationale Minhaty, pendant la période annoncée chaque "
     "année. Prépare tes documents à l'avance et garde le récépissé de ta demande.",
     "", "En ligne"},
    {"Comment aller de Casablanca à l'ENSA Berrechid ?",
     "Plusieurs solutions : le train jusqu'à la gare de Berrechid puis un petit trajet jusqu'à l'école, les grands "
     "taxis depuis Casablanca, ou le covoiturage entre étudiants (voir la rubrique Covoiturage de ENSAB Student). "
     "Prévois de la marge les jours d'examen.",
     "", "Berrechid"},
    {"J'ai perdu ma carte d'étudiant, que faire ?",
     "Regarde d'abord la rubrique Objets perdus et trouvés. Sinon, demande un duplicata au service de scolarité ; "
     "une photo d'identité et une déclaration de perte peuvent être demandées.",
     "", "Service de scolarité"},
    {"Comment obtenir une convention de stage ?",
     "Une fois le stage accepté par l'entreprise, demande la convention de stage au service des stages. Elle doit "
     "être signée par l'entreprise, l'école et toi AVANT le premier jour du stage.",
     "", "Service des stages"},
    {"Comment trouver un stage d'été ?",
     "Commence tôt : prépare un CV d'une page, une courte lettre de motivation, et consulte la rubrique Stages de "
     "ENSAB Student. Pense aussi aux anciens élèves, aux forums entreprises et à LinkedIn.",
     "", "Service des stages"},
    {"Comment se déroule le projet de fin d'études (PFE) ?",
     "En dernière année, le PFE est un stage de plusieurs mois en entreprise ou en laboratoire, encadré par un "
     "enseignant de l'école et un tuteur. Il se termine par un rapport et une soutenance devant un jury.",
     "", "Service des stages"},
    {"Comment emprunter un livre à la bibliothèque ?",
     "Présente ta carte d'étudiant au comptoir de la bibliothèque. Respecte la durée de prêt ; en période "
     "d'examens, les ouvrages très demandés peuvent être consultés sur place uniquement.",
     "", "Bibliothèque"},
    {"Comment rejoindre un club étudiant ?",
     "L'école compte plusieurs clubs : l'ADEI (bureau des étudiants), l'Aero Club ENSAB (aéronautique et robotique), "
     "Enactus (entrepreneuriat social), le Club Rotaract (social et humanitaire), le Lions Club (solidarité et "
     "citoyenneté) et le Club Sportif. Ils recrutent surtout en début d'année, mais tu peux les contacter à tout "
     "moment. Leurs activités sont publiées dans la rubrique Clubs et événements.",
     "", "Hall principal"},
    {"Comment créer un nouveau club ?",
     "Réunis une petite équipe, rédige le projet du club (objectifs, activités, membres du bureau) et présente-le à "
     "l'administration pour validation. Un enseignant peut parrainer le club.",
     "", "Administration"},
    {"Où imprimer ou photocopier mes documents ?",
     "Des services d'impression et de photocopie existent à proximité de l'école. Pense à imprimer tes rapports "
     "à l'avance les jours de rendu, il y a souvent la queue.",
     "", "Berrechid"},
    {"Comment se réinscrire chaque année ?",
     "La réinscription se fait au début de chaque année universitaire selon le calendrier publié par l'école. "
     "Vérifie que tu as bien validé ton année et prépare les documents demandés.",
     "", "Service de scolarité"},
    {"Où se loger près de l'ENSA Berrechid ?",
     "Beaucoup d'étudiants partagent un appartement à Berrechid ou font le trajet depuis Casablanca ou Settat. "
     "Consulte la rubrique Logement pour les colocations proposées par d'autres étudiants.",
     "", "Berrechid"},
    {"Comment me connecter au Wi-Fi de l'école ?",
     "Les identifiants du réseau sont communiqués en début d'année. En cas de problème de connexion, adresse-toi "
     "au service informatique de l'école.",
     "", "Service informatique"},
    {"Comment bien préparer les examens du semestre ?",
     "Révise par petites séances régulières, refais les TD et les examens des années précédentes (voir la rubrique "
     "Ressources de cours), et forme un groupe de révision avec ta classe.",
     "", "Bibliothèque"},
    {"Comment obtenir une attestation de réussite ?",
     "Après la validation de l'année ou du diplôme, l'attestation de réussite est délivrée par le service de "
     "scolarité. Le diplôme définitif peut prendre plus de temps.",
     "", "Service de scolarité"},
    {"Que faire si je n'ai pas eu la filière que je voulais ?",
     "L'affectation suit le classement par mérite et l'ordre de tes vœux. Parles-en avec ton responsable de cycle ; "
     "chaque filière ouvre aussi des modules et des projets qui peuvent rejoindre tes centres d'intérêt.",
     "CP", "Administration"},
    {"Comment contacter l'administration de l'école ?",
     "L'ENSA Berrechid (Université Hassan Premier de Settat) se trouve avenue de l'Université, B.P. 218, Berrechid. "
     "Pour une démarche, passe au guichet du service concerné aux horaires d'ouverture.",
     "", "Administration"},
    {"Comment publier une annonce sur ENSAB Student ?",
     "Clique sur « Publier une annonce », choisis la catégorie (covoiturage, logement, objet perdu...), écris un "
     "titre clair et un texte avec les mots que les autres vont chercher. Ton annonce apparaît immédiatement "
     "dans les recherches.",
     "", "ENSAB Student"},
    {"Que faire en cas de problème de santé sur le campus ?",
     "Préviens immédiatement un enseignant ou l'administration. En cas d'urgence, appelle le 15 (SAMU) ou le 150 "
     "(protection civile).",
     "", "Administration"},
    {"Comment faire un stage ou un échange à l'étranger ?",
     "Renseigne-toi auprès de l'administration sur les partenariats de l'université et les appels à candidatures. "
     "Prépare tôt ton dossier : relevés de notes, lettre de motivation, niveau de langue.",
     "", "Administration"},
    {"Comment s'organiser quand on fait le trajet tous les jours ?",
     "Regroupe tes cours et tes séances de travail les mêmes jours, utilise le temps de trajet pour réviser tes "
     "fiches, et partage les frais avec d'autres étudiants grâce au covoiturage.",
     "", "Berrechid"},
    {"Comment choisir son sujet de PFE ?",
     "Pars de tes modules préférés et de tes stages précédents, parle avec les enseignants de ta filière, et choisis "
     "un sujet qui te donne des compétences recherchées par les entreprises du secteur.",
     "", "Service des stages"},
};

// ---------------------------------------------------------------------------
// 2. Listes pour la génération
// ---------------------------------------------------------------------------
const char* const kFirstNames[] = {
    "Yassine", "Salma", "Omar", "Imane", "Hamza", "Khadija", "Mehdi", "Aya", "Anas", "Fatima-Zahra",
    "Ayoub", "Hiba", "Othmane", "Nour", "Reda", "Meryem", "Ilyas", "Douae", "Zakaria", "Kawtar",
    "Adam", "Rim", "Saad", "Chaimae", "Bilal", "Oumaima", "Amine", "Sara", "Youssef", "Ghita"};
const char* const kInitials[] = {"A.", "B.", "C.", "D.", "E.", "F.", "H.", "K.", "L.", "M.", "N.", "R.", "S.", "T.", "Z."};

const char* const kFiliereCodes[] = {"CP", "ISIBD", "GI", "AERO", "GEE", "GMSI", "ASD"};

const char* const kCampusPlaces[] = {
    "amphithéâtre A", "amphithéâtre B", "salle de conférences", "bibliothèque", "hall principal",
    "terrain de sport", "salle informatique 3", "laboratoire de robotique", "cafétéria", "salle TP électronique"};

std::string level(Rng& rng, const std::string& filiere) {
    if (filiere == "CP")
        return rng.next() % 2 ? "CP1" : "CP2";
    return filiere + " " + std::to_string(rng.between(3, 5));
}

std::string author(Rng& rng, const std::string& filiere) {
    return std::string(rng.pick(kFirstNames)) + " " + rng.pick(kInitials) + " (" + level(rng, filiere) + ")";
}

// --- Clubs et événements (les vrais clubs de l'ENSA Berrechid, activités fictives) ---
struct ClubActivities {
    const char* subject;       // début de phrase : « L'ADEI ENSA Berrechid »
    const char* activities[5]; // chaque activité commence par un article (retiré dans le titre)
};
// Même ordre que clubs() dans Document.cpp.
const ClubActivities kClubActivities[] = {
    {"L'ADEI ENSA Berrechid", {"une soirée d'intégration des nouveaux étudiants", "une journée d'accueil des CP1",
                               "un gala de fin d'année", "un vote pour le nouveau bureau", "une sortie de promo"}},
    {"L'Aero Club ENSAB", {"un atelier de pilotage de drones", "un concours de robots suiveurs de ligne",
                           "un atelier Arduino", "une conférence sur l'industrie aéronautique au Maroc",
                           "un atelier de modélisme"}},
    {"Enactus ENSA Berrechid", {"un concours de pitch de projets sociaux", "un atelier business plan",
                                "une présentation des projets de l'équipe", "une campagne de recrutement de nouveaux membres",
                                "un atelier sur l'entrepreneuriat social"}},
    {"Le Club Rotaract ENSA Berrechid", {"une collecte de vêtements pour l'hiver", "une campagne de don de sang",
                                         "du soutien scolaire bénévole", "une collecte de fournitures scolaires",
                                         "une visite dans une association d'enfants"}},
    {"Le Lions Club ENSA Berrechid", {"une plantation d'arbres sur le campus", "une journée de nettoyage citoyenne",
                                      "une collecte alimentaire", "une campagne de sensibilisation au tri des déchets",
                                      "une conférence sur la citoyenneté"}},
    {"Le Club Sportif ENSA Berrechid", {"un tournoi de football", "un tournoi de basket", "un tournoi de ping-pong",
                                        "une course solidaire", "une sortie randonnée"}},
};

Document makeEvent(Rng& rng, int offset) {
    const std::size_t k = rng.next() % clubs().size();
    const Club& club = clubs()[k];
    const ClubActivities& info = kClubActivities[k];
    const char* activity = info.activities[rng.next() % 5];
    // Le Club Sportif joue sur le terrain de sport ; les autres clubs, n'importe où sur le campus.
    const char* place = k == 5 ? "terrain de sport" : rng.pick(kCampusPlaces);
    const char* const signup[] = {"gratuite, sur place", "par formulaire en ligne", "auprès des membres du bureau",
                                  "obligatoire, places limitées"};
    const char* const extra[] = {"Des attestations de participation seront remises.", "Ambiance conviviale garantie !",
                                 "Viens avec tes amis.", "Plus d'informations sur les réseaux sociaux du club.",
                                 "Les nouveaux membres sont les bienvenus."};
    Document d;
    d.type = "evenement";
    std::string act = activity;
    std::string actTitle = act.substr(act.find(' ') + 1); // retire l'article : « un tournoi » -> « tournoi »
    actTitle[0] = static_cast<char>(actTitle[0] >= 'a' && actTitle[0] <= 'z' ? actTitle[0] - 32 : actTitle[0]);
    d.title = std::string(club.name) + " : " + actTitle;
    d.filiere = club.filiere;
    d.place = place;
    d.author = club.name;
    d.body = format("%s (%s) organise %s le %s à %dh, %s. Ouvert à tous les étudiants. Inscription %s. %s",
                    info.subject, club.domain, activity,
                    frenchDate(offset + rng.between(3, 20)).c_str(), rng.between(10, 18), place,
                    rng.pick(signup), rng.pick(extra));
    return d;
}

// --- Stages ---
const char* const kCompanyA[] = {"Atlas", "Nova", "Anfa", "Oasis", "Argan", "Zenith", "Horizon", "Chaouia", "Médina", "Sahel"};
const char* const kCompanyB[] = {"Data", "Tech", "Aero Services", "Energy", "Mobility", "Systems", "Digital", "Industries"};
const char* const kCities[] = {"Casablanca", "Berrechid", "Settat", "Rabat", "Mohammedia", "Nouaceur", "Tanger", "Kénitra", "Marrakech"};

struct Domain {
    const char* filiere;
    const char* topics[5];
    const char* skills[4];
};
const Domain kDomains[] = {
    {"ISIBD", {"data engineering", "business intelligence", "tableaux de bord Power BI", "pipelines Big Data avec Spark",
               "modélisation d'entrepôt de données"}, {"SQL", "Python", "Spark", "Power BI"}},
    {"GI", {"développement web full-stack", "application mobile Flutter", "DevOps et intégration continue",
            "développement d'API REST", "tests automatisés"}, {"Java", "JavaScript", "Docker", "C++"}},
    {"AERO", {"maintenance aéronautique", "contrôle qualité de pièces composites", "analyse de défaillances",
              "bureau d'études structure", "méthodes de production aéronautique"}, {"CATIA", "Lean", "normes qualité", "mécanique"}},
    {"GEE", {"audit énergétique", "dimensionnement photovoltaïque", "efficacité énergétique des bâtiments",
             "traitement des eaux", "bilan carbone"}, {"Excel", "PVsyst", "thermique", "gestion de projet"}},
    {"GMSI", {"conception mécatronique", "programmation d'automates", "vision industrielle", "maintenance prédictive",
              "robotique industrielle"}, {"SolidWorks", "Python", "automates", "électronique"}},
    {"ASD", {"logiciel embarqué automobile", "diagnostic de véhicules connectés", "simulation de systèmes d'aide à la conduite",
             "data automobile", "tests de calculateurs"}, {"C", "MATLAB", "CAN", "AUTOSAR"}},
    {"CP", {"découverte de l'entreprise", "assistance technique", "inventaire et logistique", "support informatique",
            "contrôle qualité"}, {"bureautique", "communication", "rigueur", "travail en équipe"}},
};

Document makeInternship(Rng& rng, int offset) {
    const Domain& dom = rng.pick(kDomains);
    const std::string company = std::string(rng.pick(kCompanyA)) + " " + rng.pick(kCompanyB);
    const char* topic = dom.topics[rng.next() % 5];
    const char* city = rng.pick(kCities);
    const std::string fil = dom.filiere;
    const char* kind;
    if (fil == "CP")
        kind = "Stage d'initiation (1 mois)";
    else {
        const char* const kinds[] = {"Stage PFE (4 à 6 mois)", "Stage d'été (1 à 2 mois)", "Stage technique (2 mois)"};
        kind = rng.pick(kinds);
    }
    Document d;
    d.type = "stage";
    d.filiere = fil;
    d.place = city;
    d.author = company;
    const std::string shortKind = std::string(kind).substr(0, std::string(kind).find(" ("));
    d.title = shortKind + " en " + topic + " – " + company + " (" + city + ")";
    const int pay = rng.between(0, 4);
    const std::uint32_t skill1 = rng.next() % 4;
    d.body = format("%s, basée à %s, recherche un(e) stagiaire en %s. Profil : étudiant(e) en %s. Durée : %s. "
                    "Compétences appréciées : %s et %s. %s Candidature avec CV et lettre de motivation avant le %s.",
                    company.c_str(), city, topic, findFiliere(fil)->name.c_str(), kind,
                    dom.skills[skill1], dom.skills[(skill1 + 1 + rng.next() % 3) % 4], // deux compétences différentes
                    pay == 0 ? "Stage non rémunéré." : format("Gratification de %d DH par mois.", 1000 + 500 * pay).c_str(),
                    frenchDate(offset + rng.between(20, 120)).c_str());
    return d;
}

// --- Covoiturage Casablanca <-> ENSA Berrechid ---
// Le premier paragraphe du texte contient des segments « Clé : valeur. » (voir Document.hpp) ;
// le second est un texte libre.
Document makeCarpool(Rng& rng) {
    const auto& areas = casablancaAreas();
    const std::string area = areas[rng.next() % areas.size()];
    const char* const days[] = {"lundi au vendredi", "lundi, mercredi et vendredi", "mardi et jeudi",
                                "tous les jours de cours", "lundi matin et vendredi soir"};
    const char* const meetGo[] = {"station de tramway la plus proche", "devant la gare routière",
                                  "station-service à la sortie vers l'autoroute", "rond-point principal du quartier",
                                  "devant le café du quartier"};
    const char* const notes[] = {"Non-fumeur, musique calme, ponctualité appréciée.",
                                 "Voiture climatisée, bagages légers uniquement.",
                                 "Départ à l'heure : merci de prévenir en cas de retard.",
                                 "Possibilité de s'arrêter à l'entrée de Berrechid si besoin."};
    const bool back = rng.next() % 10 < 3; // 30 % de retours Berrechid -> Casablanca
    const bool offer = rng.next() % 4 != 0;
    const int hour = back ? rng.between(16, 18) : rng.between(6, 8);
    const int minutes = rng.between(0, 3) * 15;
    const int seats = rng.between(1, 4), price = rng.between(3, 6) * 5;
    const std::string fil = rng.pick(kFiliereCodes);
    const char* when = rng.pick(days);
    Document d;
    d.type = "covoiturage";
    d.filiere = fil;
    d.place = area;
    d.author = author(rng, fil);
    const std::string route = back ? "ENSA Berrechid → " + area : area + " → ENSA Berrechid";
    if (offer) {
        d.title = format("Covoiturage %s (%s, %dh%02d)", route.c_str(), when, hour, minutes);
        d.body = format("Annonce : offre. Sens : %s. Trajet : %s. Jours : %s. Départ : %dh%02d. Places : %d. "
                        "Participation : %d DH. Rendez-vous : %s.\n%s Je fais le trajet Casablanca – Berrechid %s.",
                        back ? "retour" : "aller", route.c_str(), when, hour, minutes, seats, price,
                        back ? "devant l'entrée de l'ENSA" : rng.pick(meetGo), rng.pick(notes), when);
    } else {
        d.title = format("Cherche covoiturage %s", route.c_str());
        d.body = format("Annonce : demande. Sens : %s. Trajet : %s. Jours : %s. Départ : %dh%02d. "
                        "Participation : %d DH.\nJe cherche une place en voiture sur le trajet Casablanca – Berrechid %s. "
                        "Je participe aux frais et je peux attendre %s.",
                        back ? "retour" : "aller", route.c_str(), when, hour, minutes, price, when,
                        back ? "devant l'ENSA" : rng.pick(meetGo));
    }
    return d;
}

// --- Logement autour de l'ENSA Berrechid ---
Document makeHousing(Rng& rng) {
    struct Kind {
        const char* name;
        int rooms;
        int surfaceMin, surfaceMax;
        int priceMin, priceMax; // en centaines de DH
        bool furnished;
    };
    static const Kind kinds[] = {{"Chambre en colocation", 1, 10, 16, 5, 11, true},
                                 {"Studio meublé", 1, 22, 35, 9, 16, true},
                                 {"Appartement à partager", 2, 55, 85, 12, 22, false},
                                 {"Chambre chez l'habitant", 1, 10, 14, 4, 9, true}};
    const char* const features[] = {"Wi-Fi inclus", "cuisine équipée", "eau chaude", "machine à laver", "calme pour réviser",
                                    "proche des commerces", "chauffe-eau solaire", "terrasse"};
    const char* const who[] = {"étudiantes uniquement", "étudiants uniquement", "étudiant(e)s de l'ENSA",
                               "colocataires calmes et sérieux"};
    const Kind& kind = kinds[rng.next() % 4];
    const auto& areas = housingAreas();
    const HousingArea& area = areas[rng.next() % areas.size()];
    const int price = rng.between(kind.priceMin, kind.priceMax) * 100;
    const int surface = rng.between(kind.surfaceMin, kind.surfaceMax);
    const bool charges = rng.next() % 2 != 0;
    const std::string fil = rng.pick(kFiliereCodes);
    Document d;
    d.type = "logement";
    d.filiere = "";
    d.place = area.name;
    d.author = author(rng, fil);
    d.title = format("%s – %s – %d DH/mois", kind.name, area.name, price);
    d.body = format("Type : %s. Loyer : %d DH/mois. Charges : %s. Chambres : %d. Surface : %d m². Meublé : %s. "
                    "Distance ENSA : %s. Disponible : %s. Profil : %s.\n"
                    "Points forts : %s, %s et %s. Visite possible le week-end.",
                    kind.name, price, charges ? "comprises" : "hors charges", kind.rooms, surface,
                    kind.furnished ? "oui" : "non", area.distance, frenchDate(rng.between(0, 120)).c_str(),
                    rng.pick(who), rng.pick(features), rng.pick(features), rng.pick(features));
    return d;
}

// --- Objets perdus / trouvés ---
Document makeLostFound(Rng& rng, int offset) {
    const char* const objects[] = {"Calculatrice Casio", "Clé USB 32 Go", "Carte d'étudiant", "Chargeur de PC portable",
                                   "Écouteurs sans fil", "Trousse", "Lunettes de vue", "Veste en jean", "Gourde",
                                   "Cahier de TD", "Casque audio", "Parapluie", "Clés de voiture", "Portefeuille",
                                   "Blouse de TP", "Souris d'ordinateur"};
    const char* const colors[] = {"noir", "bleu", "rouge", "gris", "blanc", "vert", "marron"};
    const bool found = rng.next() % 2 == 0;
    const char* object = rng.pick(objects);
    const char* place = rng.pick(kCampusPlaces);
    const std::string fil = rng.pick(kFiliereCodes);
    Document d;
    d.type = "objet";
    d.place = place;
    d.author = author(rng, fil);
    d.title = format("Objet %s : %s (%s) – %s", found ? "trouvé" : "perdu", object, rng.pick(colors), place);
    if (found)
        d.body = format("Objet trouvé le %s vers %dh dans : %s. Je l'ai déposé à l'accueil de l'école. "
                        "Pour le récupérer, décris-le précisément.",
                        frenchDate(offset).c_str(), rng.between(9, 17), place);
    else
        d.body = format("Objet perdu le %s vers %dh, probablement dans : %s. Si tu l'as trouvé, merci de le déposer "
                        "à l'accueil ou de me contacter. Récompense possible !",
                        frenchDate(offset).c_str(), rng.between(9, 17), place);
    return d;
}

// --- Ressources de cours ---
struct Modules {
    const char* filiere;
    const char* names[6];
};
const Modules kModules[] = {
    {"CP", {"Analyse 1", "Algèbre 1", "Mécanique du point", "Algorithmique et programmation en C", "Thermodynamique", "Électricité"}},
    {"ISIBD", {"Bases de données avancées", "Big Data et Hadoop", "Machine Learning", "Entrepôts de données",
               "Systèmes distribués", "Visualisation de données"}},
    {"GI", {"Structures de données en C++", "Génie logiciel", "Réseaux informatiques", "Développement web",
            "Systèmes d'exploitation", "Programmation orientée objet"}},
    {"AERO", {"Mécanique des fluides", "Aérodynamique", "Matériaux composites", "Propulsion", "Structures aéronautiques",
              "Maintenance aéronautique"}},
    {"GEE", {"Thermique du bâtiment", "Énergies renouvelables", "Transferts thermiques", "Gestion de l'environnement",
             "Hydraulique", "Audit énergétique"}},
    {"GMSI", {"Automatique", "Électronique de puissance", "Robotique", "Systèmes embarqués", "Capteurs et actionneurs",
              "Vision par ordinateur"}},
    {"ASD", {"Mécanique automobile", "Électronique embarquée", "Véhicules connectés et IoT", "Diagnostic automobile",
             "Motorisations électriques", "Systèmes d'aide à la conduite"}},
};

Document makeResource(Rng& rng) {
    const Modules& mod = rng.pick(kModules);
    const char* module = mod.names[rng.next() % 6];
    const char* const kinds[] = {"Résumé de cours", "TD corrigé", "Examen de l'an dernier avec correction",
                                 "Fiche de révision", "Série d'exercices", "Compte rendu de TP"};
    const char* const how[] = {"dans le groupe de la classe", "au local du club", "auprès du délégué",
                               "sur le drive partagé de la promo"};
    const char* kind = rng.pick(kinds);
    const std::string fil = mod.filiere;
    const std::string lvl = level(rng, fil);
    Document d;
    d.type = "cours";
    d.filiere = fil;
    d.place = "Bibliothèque";
    d.author = author(rng, fil);
    d.title = format("%s – %s (%s)", kind, module, lvl.c_str());
    d.body = format("Je partage un document « %s » pour le module %s (%s). Document de %d pages, écrit proprement et vérifié "
                    "avec l'enseignant. Disponible %s. Idéal pour réviser avant le contrôle.",
                    kind, module, lvl.c_str(), rng.between(2, 25), rng.pick(how));
    return d;
}

} // namespace

std::size_t handwrittenFaqCount() { return sizeof kFaqs / sizeof kFaqs[0]; }

std::vector<Document> generateDocuments(std::size_t count, unsigned seed) {
    Rng rng(seed);
    std::vector<Document> docs;
    docs.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        // Les dates avancent avec l'identifiant : du 1er septembre 2025 au 14 novembre 2026
        // (toutes dans le passé : ce sont des annonces déjà publiées).
        const int offset = static_cast<int>(i * 439 / (count ? count : 1));
        // Les stages sont tous publiés en 2026 : du 1er janvier (jour 122) au 14 novembre (jour 439).
        const int stageOffset = 122 + static_cast<int>(i * 317 / (count ? count : 1));
        int pubOffset = offset;
        Document d;
        if (i < handwrittenFaqCount()) {
            const Faq& f = kFaqs[i];
            d.type = "faq";
            d.title = f.title;
            d.body = f.body;
            d.filiere = f.filiere;
            d.place = f.place;
            d.author = "Équipe ENSAB Student";
        } else {
            const std::uint32_t r = rng.next() % 100;
            if (r < 22)      d = makeResource(rng);
            else if (r < 40) d = makeCarpool(rng);
            else if (r < 58) { d = makeInternship(rng, stageOffset); pubOffset = stageOffset; }
            else if (r < 74) d = makeEvent(rng, offset);
            else if (r < 86) d = makeHousing(rng);
            else             d = makeLostFound(rng, offset);
        }
        d.id = static_cast<int>(i) + 1;
        d.date = dateFromOffset(pubOffset);
        docs.push_back(std::move(d));
    }
    return docs;
}

} // namespace ensab
