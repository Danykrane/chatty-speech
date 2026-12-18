#ifndef CHATTY_TEXT_HPP
#define CHATTY_TEXT_HPP

#include <string>
#include <string_view>
#include <vector>

namespace chatty {

enum class Language {
    None,
    Russian,
    English
};

//! "ru", "en" or "none".
[[nodiscard]] std::string_view languageCode(Language language);

//! The language most letters belong to.
[[nodiscard]] Language detectLanguage(std::string_view text);

//! Command words of the robot found in the text, lower case, without repetitions: стоп, стой, хватит, stop, chatty.
[[nodiscard]] std::vector<std::string> findKeywords(std::string_view text);

}    // namespace chatty

#endif    // CHATTY_TEXT_HPP
