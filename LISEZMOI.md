# ENSAB Student — la plateforme de recherche des étudiants de l'ENSA Berrechid

Projet C++17 : **table de hachage écrite à la main**, **index inversé**, classement **TF-IDF**,
base **SQLite** et **site web** (sans JavaScript) servi par le programme lui-même.

---

## 1. Installer le compilateur C++ (une seule fois)

VS Code est un éditeur : il ne contient pas de compilateur. On installe **g++** avec MSYS2.

1. Télécharge et installe **MSYS2** depuis https://www.msys2.org (garde le dossier proposé : `C:\msys64`).
2. À la fin, une fenêtre **MSYS2 UCRT64** s'ouvre. Tape cette commande puis Entrée :
   ```
   pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain
   ```
   Appuie sur **Entrée** pour tout accepter, puis sur **O** (ou **Y**) pour confirmer.
3. Ajoute le compilateur au PATH de Windows :
   - Menu Démarrer → tape **« variables d'environnement »** → *Modifier les variables d'environnement pour votre compte*.
   - Sélectionne **Path** → **Modifier** → **Nouveau** → colle `C:\msys64\ucrt64\bin` → **OK** partout.
4. Vérifie : ouvre une **nouvelle** invite de commandes (`cmd`) et tape `g++ --version`.
   Une ligne commençant par `g++.exe (Rev...` doit s'afficher.

## 2. Ouvrir le projet dans VS Code

1. Installe **Visual Studio Code** : https://code.visualstudio.com
2. **Extrais** le zip : clic droit → *Extraire tout…* → *Extraire*. (Ne travaille pas *dans* le zip.)
3. Dans VS Code : **Fichier → Ouvrir le dossier…** → choisis le dossier `ensab_student` (s'il y en a deux l'un dans l'autre, prends celui de **l'intérieur**, qui contient `build.bat`).
   ⚠️ Ouvre bien le **dossier**, pas un fichier. Dans le panneau de gauche, tu dois voir directement
   `.vscode`, `src`, `tests`, `build.bat`…
   ⚠️ N'utilise pas le bouton ▷ « Run Code » : il ne compile qu'un seul fichier.
4. VS Code propose d'installer l'extension **C/C++** (Microsoft) : accepte.

## 3. Lancer le site

Appuie sur **Ctrl + Shift + B**. (Autre possibilité : dans le terminal de VS Code, tape `.\build.bat run`.)

- La toute première fois, SQLite est compilé : **1 à 2 minutes**, c'est normal.
- Le terminal affiche `Site prêt : http://127.0.0.1:8080/` et le navigateur s'ouvre tout seul.
- Laisse le terminal ouvert. Pour arrêter : clique dans le terminal puis **Ctrl + C**
  (ou l'icône 🗑️ du terminal).
- Au premier lancement, Windows peut afficher une alerte du pare-feu : *Annuler* suffit,
  le site n'est visible que sur ton ordinateur.

### Interface et services

- Interface retravaillée dans une palette bleu marine / bleu ciel, avec une mise en page plus éditoriale et responsive.
- Rubrique **Covoiturage Casa ⇄ ENSA Berrechid** : offres de places et demandes, filtres par sens, quartier et participation.
- Les libellés des filtres distinguent maintenant correctement les conducteurs qui proposent des places et les passagers qui en cherchent.
- Les trajets, profils et prix préchargés sont des **données fictives de démonstration** : ils servent à tester la recherche et les filtres, pas à contacter de vrais étudiants.

### Nouveautés : covoiturage Casablanca ⇄ Berrechid et logement

| Page | Contenu |
|---|---|
| `/covoiturage` | Trajets Casablanca → ENSA (aller) et ENSA → Casablanca (retour) ; filtres : sens, offre/demande, quartier, participation max. |
| `/covoiturage/proposer` | Formulaire d'un trajet (heure, jours, places, participation, rendez-vous, contact) |
| `/logement` | Chambres, studios, appartements autour de l'ENSA ; filtres : type, secteur, loyer max., meublé ; tri par loyer |
| `/logement/proposer` | Formulaire d'un logement (loyer, charges, surface, disponibilité, profil, contact) |

⚠️ **Si tu avais déjà lancé l'ancienne version**, supprime le fichier `ensab_student.db` avant de relancer :
les anciennes annonces n'ont pas les champs structurés (heure, loyer…) et ne s'afficheraient pas dans ces pages.
Les nouvelles données de démonstration (≈ 900 trajets, ≈ 580 logements) sont régénérées automatiquement.

Autres commandes : **Terminal → Exécuter la tâche…**

| Tâche | Effet |
|---|---|
| ▶ Compiler et lancer le site | (= Ctrl + Shift + B) |
| Lancer les tests | 2937 vérifications : table de hachage, index, SQLite, HTML, annonces structurées |
| Lancer les mesures (benchmark) | écrit `results\bench.csv` (index vs naïf vs SQL LIKE) |
| Compiler seulement | vérifie que tout compile |

Débogueur : onglet **Exécuter et déboguer** (Ctrl + Shift + D) → *Déboguer le site (gdb)* →
pose un point d'arrêt (clic à gauche d'un numéro de ligne, par ex. dans `InvertedIndex::search`).

## 4. Organisation du code

```
src/
  HashTable.hpp       table de hachage générique : djb2, chaînage, rehash à 0,75
  Tokenizer.*         découpe le texte : minuscules, accents, mots vides
  InvertedIndex.*     index inversé : terme -> postings {doc, tf}, recherche ET, TF-IDF, suggestions
  NaiveSearch.*       recherche « bête » (relit tout) pour comparer
  Document.*          une publication + catégories + filières + champs structurés (Facts) des annonces
  Database.*          surcouche RAII de SQLite : Statement, Transaction (ROLLBACK automatique)
  Repository.*        toutes les requêtes SQL (schéma, insertions, statistiques)
  DataGenerator.*     génère les publications de démonstration (>= 105, graine fixe)
  SearchEngine.*      relie SQLite et l'index, chronomètre les recherches
  HttpServer.*        mini serveur web (sockets Winsock)
  Site.* Style.cpp    les pages HTML (accueil, covoiturage, logement, fiches) et la feuille de style (bleu marine, bleu ciel, blanc)
  Html.*              échappement, surlignage, formats
  main.cpp            point d'entrée
tests/test_main.cpp   tests unitaires
bench/bench.cpp       mesures de performance
third_party/          SQLite (sqlite3.c / sqlite3.h, domaine public)
build.bat             script de compilation (utilisé par VS Code)
```

La base `ensab_student.db` est créée à côté, au premier lancement (5 000 publications).
Supprime-la pour repartir de zéro.

## 5. Problèmes fréquents

- **« g++ est introuvable »** : l'étape 1.3 (PATH) n'est pas faite, ou VS Code n'a pas été
  redémarré après. Ferme **toutes** les fenêtres de VS Code et rouvre-le.
- **« Aucun port libre »** : un autre lancement du site tourne encore. Ferme l'ancien terminal (🗑️).
- **Le navigateur ne s'ouvre pas** : ouvre-le toi-même et tape `127.0.0.1:8080`.

> Les publications sont des **données fictives de démonstration**. Seuls les noms des filières et
> la procédure de choix de filière viennent du site officiel de l'école.
