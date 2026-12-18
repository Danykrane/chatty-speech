#ifndef CHATTY_PRONUNCIATION_HPP
#define CHATTY_PRONUNCIATION_HPP

#include <string>
#include <string_view>

#include "Text.hpp"

namespace chatty {

//! Rewrites what is written one way and said another: numbers, time, single letters, abbreviations, the robot's name.
[[nodiscard]] std::string spellOut(std::string_view text, Language language);

}    // namespace chatty

#endif    // CHATTY_PRONUNCIATION_HPP
