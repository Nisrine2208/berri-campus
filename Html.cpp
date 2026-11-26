#include "Html.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "Tokenizer.hpp"

namespace ensab::html {

std::string escape(std::string_view text) {
    std::string out;
    out.reserve(text.size() + 16);
    for (char c : text) {
        switch (c) {
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '&': out += "&amp;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&#39;"; break;
        default: out += c;
        }
    }
    return out;
}

namespace {
bool isWordByte(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c >= 0x80;
}
} // namespace

std::string highlight(std::string_view text, const std::vector<std::string>& terms) {
    std::string out;
    std::size_t i = 0;
    while (i < text.size()) {
        if (!isWordByte(static_cast<unsigned char>(text[i]))) {
            out += escape(text.substr(i, 1));
            ++i;
            continue;
        }
        std::size_t j = i;
        while (j < text.size() && isWordByte(static_cast<unsigned char>(text[j])))
            ++j;
        const std::string_view word = text.substr(i, j - i);
        bool match = false;
        if (!terms.empty())
            for (const std::string& t : Tokenizer::tokenize(word))
                if (std::find(terms.begin(), terms.end(), t) != terms.end())
                    match = true;
        if (match)
            out += "<mark>" + escape(word) + "</mark>";
        else
            out += escape(word);
        i = j;
    }
    return out;
}

std::string snippet(std::string_view text, std::size_t maxBytes) {
    if (text.size() <= maxBytes)
        return std::string(text);
    std::size_t cut = maxBytes;
    while (cut > 0 && text[cut] != ' ')
        --cut;
    return std::string(text.substr(0, cut)) + "…";
}

std::string number(long long value) {
    const std::string digits = std::to_string(value < 0 ? -value : value);
    std::string out = value < 0 ? "-" : "";
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i > 0 && (digits.size() - i) % 3 == 0)
            out += "&#8239;";
        out += digits[i];
    }
    return out;
}

std::string decimal(double value, int digits) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", digits, value);
    std::string s = buf;
    std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

std::string duration(double ms) {
    if (ms < 0.01)
        return decimal(ms * 1000.0, 1) + "&nbsp;&micro;s";
    if (ms < 10)
        return decimal(ms, 3) + "&nbsp;ms";
    return decimal(ms, 1) + "&nbsp;ms";
}

std::string frenchDate(const std::string& iso) {
    static const char* const months[] = {"janv.", "févr.", "mars", "avr.", "mai", "juin",
                                         "juil.", "août", "sept.", "oct.", "nov.", "déc."};
    if (iso.size() < 10)
        return iso;
    const int m = std::atoi(iso.substr(5, 2).c_str());
    const int d = std::atoi(iso.substr(8, 2).c_str());
    if (m < 1 || m > 12)
        return iso;
    return std::to_string(d) + " " + months[m - 1] + " " + iso.substr(0, 4);
}

} // namespace ensab::html
