// Html.hpp — Petites fonctions pour écrire du HTML depuis le C++.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace ensab::html {

/// Remplace < > & " ' par leurs entités : sinon le navigateur les prendrait pour du code.
std::string escape(std::string_view text);

/// Échappe le texte et entoure de <mark> chaque mot présent dans `terms`
/// (comparaison après normalisation : « Élevée » correspond à « elevee »).
std::string highlight(std::string_view text, const std::vector<std::string>& terms);

/// Début du texte (au plus `maxBytes` octets), coupé sur un espace, avec « … ».
std::string snippet(std::string_view text, std::size_t maxBytes);

/// 12345 -> "12 345" (espace fine insécable).
std::string number(long long value);
/// 3.14159, 2 -> "3,14"
std::string decimal(double value, int digits);
/// Durée lisible : 0.004 -> "4,0 µs", 0.07 -> "0,070 ms", 36.4 -> "36,4 ms".
std::string duration(double ms);
/// "2026-11-14" -> "14 nov. 2026"
std::string frenchDate(const std::string& iso);

} // namespace ensab::html
