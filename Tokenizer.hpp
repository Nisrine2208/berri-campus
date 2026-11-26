// Tokenizer.hpp — Découpe un texte en termes normalisés.
//
// Normalisation de chaque mot :
//   - minuscules,
//   - accents retirés (é -> e, ç -> c, œ -> oe), en UTF-8 comme en Windows-1252,
//   - mots vides retirés (le, de, et, comment...), mots d'une lettre ignorés,
//   - mots tronqués à 63 caractères.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace ensab {

class Tokenizer {
public:
    static constexpr std::size_t kMaxTermLength = 63;

    /// "Comment justifier une ABSENCE ?" -> {"justifier", "absence"}
    static std::vector<std::string> tokenize(std::string_view text);

    /// Vrai si `word` (déjà normalisé) est un mot vide.
    static bool isStopword(const std::string& word);
};

} // namespace ensab
