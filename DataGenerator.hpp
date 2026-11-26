// DataGenerator.hpp — Génère les publications de démonstration de ENSAB Student.
//
// Les ~30 premières fiches sont des questions fréquentes écrites à la main.
// Les suivantes sont générées en combinant des listes (clubs, entreprises,
// villes, modules...) avec un générateur pseudo-aléatoire à graine fixe :
// la même graine donne toujours exactement les mêmes données.
//
// Toutes les données sont FICTIVES (sauf les noms des filières et la
// procédure de choix de filière, tirés du site officiel de l'école).
#pragma once

#include <cstddef>
#include <vector>

#include "Document.hpp"

namespace ensab {

/// Génère `count` documents (identifiants 1..count).
std::vector<Document> generateDocuments(std::size_t count, unsigned seed = 42);

/// Nombre de fiches FAQ écrites à la main.
std::size_t handwrittenFaqCount();

} // namespace ensab
