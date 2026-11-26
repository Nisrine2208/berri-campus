// NaiveSearch.hpp — Recherche par balayage complet (méthode de référence).
//
// Relit et redécoupe TOUS les textes à chaque requête : O(taille totale du texte).
// Sert à comparer les temps avec l'index inversé et à vérifier qu'ils trouvent
// exactement les mêmes documents.
#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace ensab {

/// Nombre de textes contenant tous les termes de `query`.
/// `keep(i)` (facultatif) filtre les textes par position.
std::size_t naiveSearch(const std::vector<std::string>& texts, std::string_view query,
                        const std::function<bool(std::size_t)>& keep = nullptr);

} // namespace ensab
