#include "Tokenizer.hpp"

#include "HashTable.hpp"

namespace ensab {

namespace {

/// Les mots vides sont rangés dans... notre propre table de hachage.
const HashTable<std::string, bool>& stopwords() {
    static const HashTable<std::string, bool> table = [] {
        HashTable<std::string, bool> t(128);
        const char* const words[] = {
            "au", "aux", "avec", "ce", "ces", "cette", "comment", "dans", "de", "des", "du",
            "elle", "en", "est", "et", "il", "ils", "je", "la", "le", "les", "leur", "lui",
            "ma", "mais", "me", "mes", "mon", "ne", "nos", "notre", "on", "ou", "par", "pas",
            "pour", "qu", "que", "qui", "quoi", "sa", "se", "ses", "son", "sur", "ta", "te",
            "tes", "ton", "tu", "un", "une", "vos", "votre", "vous"};
        for (const char* w : words)
            t.getOrInsert(w) = true;
        return t;
    }();
    return table;
}

/// Lettre de base d'un caractère accentué Latin-1 (code 0xC0..0xFF), ou 0.
/// En UTF-8, ces caractères s'écrivent 0xC3 suivi de (code - 0x40).
char foldLatin1(unsigned char code) {
    code = static_cast<unsigned char>(code | 0x20); // majuscule accentuée -> minuscule
    switch (code) {
    case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: return 'a';
    case 0xE7: return 'c';
    case 0xE8: case 0xE9: case 0xEA: case 0xEB: return 'e';
    case 0xEC: case 0xED: case 0xEE: case 0xEF: return 'i';
    case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: return 'o';
    case 0xF9: case 0xFA: case 0xFB: case 0xFC: return 'u';
    default: return 0;
    }
}

bool isContinuation(unsigned char c) { return c >= 0x80 && c <= 0xBF; }

} // namespace

bool Tokenizer::isStopword(const std::string& word) {
    return stopwords().contains(word);
}

std::vector<std::string> Tokenizer::tokenize(std::string_view text) {
    std::vector<std::string> terms;
    std::string current;

    auto flush = [&] {
        if (current.size() >= 2 && !isStopword(current))
            terms.push_back(current);
        current.clear();
    };
    auto append = [&](char c) {
        if (current.size() < kMaxTermLength)
            current.push_back(c);
    };

    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        const unsigned char next = i + 1 < text.size() ? static_cast<unsigned char>(text[i + 1]) : 0;

        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            append(static_cast<char>(c));
        } else if (c >= 'A' && c <= 'Z') {
            append(static_cast<char>(c - 'A' + 'a'));
        } else if (c == 0xC3 && isContinuation(next)) {         // UTF-8 : é = C3 A9
            char base = foldLatin1(static_cast<unsigned char>(next + 0x40));
            ++i;
            if (base) append(base); else flush();
        } else if (c == 0xC5 && (next == 0x92 || next == 0x93)) { // UTF-8 : œ / Œ
            append('o');
            append('e');
            ++i;
        } else if (c >= 0xC0 && !isContinuation(next)) {         // Windows-1252 : é = E9
            char base = foldLatin1(c);
            if (base) append(base); else flush();
        } else {
            flush(); // espace, ponctuation, autre caractère : fin du mot
        }
    }
    flush();
    return terms;
}

} // namespace ensab
