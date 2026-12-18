#include "Text.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace chatty {

namespace {

constexpr std::array<std::pair<std::string_view, std::string_view>, 7> KEYWORDS {{
        {"стоп", "стоп"},
        {"стой", "стой"},
        {"хватит", "хватит"},
        {"stop", "stop"},
        {"chatty", "chatty"},
        {"чатти", "chatty"},
        {"чати", "chatty"},
}};

constexpr unsigned char CYRILLIC_D0 = 0xD0;
constexpr unsigned char CYRILLIC_D1 = 0xD1;

bool isLatin(const char symbol) {
    return (symbol >= 'a' && symbol <= 'z') || (symbol >= 'A' && symbol <= 'Z');
}

//! Splits UTF-8 text into lower-case words of Latin and Cyrillic letters.
std::vector<std::string> words(const std::string_view text) {
    std::vector<std::string> result(1);
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto lead = static_cast<unsigned char>(text[i]);
        if (isLatin(text[i])) {
            result.back() += static_cast<char>(lead | 0x20U);
        } else if ((lead == CYRILLIC_D0 || lead == CYRILLIC_D1) && i + 1 < text.size()) {
            const auto trail = static_cast<unsigned char>(text[++i]);
            if (lead == CYRILLIC_D0 && trail >= 0x90 && trail < 0xA0) {           // А-П
                result.back() += {static_cast<char>(lead), static_cast<char>(trail + 0x20)};
            } else if (lead == CYRILLIC_D0 && trail >= 0xA0 && trail < 0xB0) {    // Р-Я
                result.back() += {static_cast<char>(CYRILLIC_D1), static_cast<char>(trail - 0x20)};
            } else {
                result.back() += {static_cast<char>(lead), static_cast<char>(trail)};
            }
        } else if (!result.back().empty()) {
            result.emplace_back();
        }
    }
    return result;
}

}    // namespace

std::string_view languageCode(const Language language) {
    switch (language) {
        case Language::Russian:
            return "ru";
        case Language::English:
            return "en";
        case Language::None:
            break;
    }
    return "none";
}

Language detectLanguage(const std::string_view text) {
    const auto latin = std::ranges::count_if(text, isLatin);
    const auto cyrillic = std::ranges::count_if(text, [](const char symbol) {
        const auto byte = static_cast<unsigned char>(symbol);
        return byte == CYRILLIC_D0 || byte == CYRILLIC_D1;
    });
    if (latin + cyrillic == 0) {
        return Language::None;
    }
    return latin > cyrillic ? Language::English : Language::Russian;
}

std::vector<std::string> findKeywords(const std::string_view text) {
    std::vector<std::string> found;
    for (const std::string &word : words(text)) {
        const auto *const keyword =
                std::ranges::find(KEYWORDS, word, &std::pair<std::string_view, std::string_view>::first);
        if (keyword != KEYWORDS.end() && !std::ranges::contains(found, keyword->second)) {
            found.emplace_back(keyword->second);
        }
    }
    return found;
}

}    // namespace chatty
