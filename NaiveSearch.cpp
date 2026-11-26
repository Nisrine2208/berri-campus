#include "NaiveSearch.hpp"

#include <algorithm>

#include "Tokenizer.hpp"

namespace ensab {

std::size_t naiveSearch(const std::vector<std::string>& texts, std::string_view query,
                        const std::function<bool(std::size_t)>& keep) {
    std::vector<std::string> wanted = Tokenizer::tokenize(query);
    std::sort(wanted.begin(), wanted.end());
    wanted.erase(std::unique(wanted.begin(), wanted.end()), wanted.end());
    if (wanted.empty())
        return 0;

    std::size_t count = 0;
    std::vector<bool> found(wanted.size());
    for (std::size_t i = 0; i < texts.size(); ++i) {
        if (keep && !keep(i))
            continue;
        std::fill(found.begin(), found.end(), false);
        for (const std::string& term : Tokenizer::tokenize(texts[i])) { // relit tout le texte
            for (std::size_t k = 0; k < wanted.size(); ++k)
                if (!found[k] && wanted[k] == term)
                    found[k] = true;
        }
        if (std::all_of(found.begin(), found.end(), [](bool b) { return b; }))
            ++count;
    }
    return count;
}

} // namespace ensab
