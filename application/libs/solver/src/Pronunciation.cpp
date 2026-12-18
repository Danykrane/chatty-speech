#include "Pronunciation.hpp"

#include <array>
#include <format>
#include <functional>
#include <regex>
#include <utility>
#include <vector>

namespace chatty {

namespace {

constexpr std::array<std::string_view, 20> UNITS {
        "ноль",         "один",       "два",         "три",        "четыре",       "пять",        "шесть",
        "семь",         "восемь",     "девять",      "десять",     "одиннадцать",  "двенадцать",  "тринадцать",
        "четырнадцать", "пятнадцать", "шестнадцать", "семнадцать", "восемнадцать", "девятнадцать"};
constexpr std::array<std::string_view, 10> TENS {
        "", "", "двадцать", "тридцать", "сорок", "пятьдесят", "шестьдесят", "семьдесят", "восемьдесят", "девяносто"};
constexpr std::array<std::string_view, 10> HUNDREDS {
        "", "сто", "двести", "триста", "четыреста", "пятьсот", "шестьсот", "семьсот", "восемьсот", "девятьсот"};

// Stems and nominative endings of ordinals; the genitive differs only in the ending.
constexpr std::array<std::pair<std::string_view, std::string_view>, 20> ORDINAL_UNITS {{
        {"нулев", "ой"},     {"перв", "ый"},       {"втор", "ой"},      {"трет", "ий"},        {"четверт", "ый"},
        {"пят", "ый"},       {"шест", "ой"},       {"седьм", "ой"},     {"восьм", "ой"},       {"девят", "ый"},
        {"десят", "ый"},     {"одиннадцат", "ый"}, {"двенадцат", "ый"}, {"тринадцат", "ый"},   {"четырнадцат", "ый"},
        {"пятнадцат", "ый"}, {"шестнадцат", "ый"}, {"семнадцат", "ый"}, {"восемнадцат", "ый"}, {"девятнадцат", "ый"},
}};
constexpr std::array<std::string_view, 10> ORDINAL_TENS {
        "", "", "двадцат", "тридцат", "сороков", "пятидесят", "шестидесят", "семидесят", "восьмидесят", "девяност"};

constexpr std::array<std::pair<std::string_view, std::string_view>, 25> LETTERS {{
        {"Б", "Бэ"}, {"В", "Вэ"},           {"Г", "Гэ"},          {"Д", "Дэ"},  {"Ж", "Жэ"},
        {"З", "Зэ"}, {"Й", "И краткое"},    {"К", "Ка"},          {"Л", "Эль"}, {"М", "Эм"},
        {"Н", "Эн"}, {"П", "Пэ"},           {"Р", "Эр"},          {"С", "Эс"},  {"Т", "Тэ"},
        {"Ф", "Эф"}, {"Х", "Ха"},           {"Ц", "Цэ"},          {"Ч", "Че"},  {"Ш", "Ша"},
        {"Щ", "Ща"}, {"Ъ", "Твердый знак"}, {"Ь", "Мягкий знак"}, {"Ы", "Ы"},   {"Э", "Э"},
}};

// ponytail: masculine nominative up to 999, enough for a lesson; full agreement needs a morphological dictionary.
std::string cardinal(const int number) {
    std::string words;
    const auto append = [&words](const std::string_view word) {
        words += std::format("{}{}", words.empty() ? "" : " ", word);
    };
    if (number >= 100) {
        append(HUNDREDS[static_cast<std::size_t>(number / 100)]);
    }
    const auto rest = static_cast<std::size_t>(number % 100);
    if (rest >= 20) {
        append(TENS[rest / 10]);
    }
    if (const std::size_t unit = rest < 20 ? rest : rest % 10; unit != 0 || number == 0) {
        append(UNITS[unit]);
    }
    return words;
}

enum class Case {
    Nominative,
    Genitive
};

//! 1-99.
std::string ordinal(const int number, const Case grammatical_case) {
    const auto value = static_cast<std::size_t>(number);
    if (value >= 20 && value % 10 == 0) {
        return std::format("{}{}",
                           ORDINAL_TENS[value / 10],
                           grammatical_case == Case::Genitive ? "ого"
                           : value == 40                      ? "ой"
                                                              : "ый");
    }
    const std::string prefix = value > 20 ? std::format("{} ", TENS[value / 10]) : "";
    const auto &[stem, ending] = ORDINAL_UNITS[value < 20 ? value : value % 10];
    if (grammatical_case == Case::Nominative) {
        return std::format("{}{}{}", prefix, stem, ending);
    }
    return std::format("{}{}{}", prefix, stem, stem == "трет" ? "ьего" : "ого");
}

std::string replace(const std::string &text, const std::regex &pattern,
                    const std::function<std::string(const std::smatch &)> &spell) {
    std::string result;
    auto rest = text.cbegin();
    for (std::sregex_iterator match(text.begin(), text.end(), pattern), end; match != end; ++match) {
        result.append(rest, (*match)[0].first);
        result += spell(*match);
        rest = (*match)[0].second;
    }
    return result.append(rest, text.cend());
}

std::string spellOutRussian(std::string text) {
    static const std::regex name("Chatty");
    static const std::regex that_is("(Т|т)\\. ?е\\.");
    static const std::regex letter("«([^\\x00-\\x7F]{2})»");    // A Cyrillic letter takes two bytes.
    static const std::regex ordinal_number("\\b(\\d{1,2})-й");
    static const std::regex date(
            "\\b(\\d{1,2}) (января|февраля|марта|апреля|мая|июня|июля|августа|сентября|октября|ноября|декабря)");
    static const std::regex decimal("\\b(\\d{1,3}),(\\d)\\b");
    static const std::regex time("\\b(\\d{1,2}):(\\d{2})\\b");
    static const std::regex number("\\b\\d{1,3}\\b");

    text = std::regex_replace(text, name, "Чатти");
    text = std::regex_replace(text, that_is, "$1о есть");
    text = replace(text, letter, [](const std::smatch &match) {
        for (const auto &[symbol, spelling] : LETTERS) {
            if (match.str(1) == symbol) {
                return std::format("«{}»", spelling);
            }
        }
        return match.str();
    });
    text = replace(text, ordinal_number, [](const std::smatch &match) {
        return ordinal(std::stoi(match[1]), Case::Nominative);
    });
    text = replace(text, date, [](const std::smatch &match) {
        return std::format("{} {}", ordinal(std::stoi(match[1]), Case::Genitive), match[2].str());
    });
    text = std::regex_replace(text, time, "$1 $2");
    text = replace(text, decimal, [](const std::smatch &match) {
        const int tenths = std::stoi(match[2]);
        const std::string fraction = tenths == 1   ? "одна десятая"
                                     : tenths == 2 ? "две десятых"
                                                   : cardinal(tenths) + " десятых";
        return std::format("{} и {}", cardinal(std::stoi(match[1])), fraction);
    });
    return replace(text, number, [](const std::smatch &match) { return cardinal(std::stoi(match.str())); });
}

}    // namespace

std::string spellOut(const std::string_view text, const Language language) {
    return language == Language::Russian ? spellOutRussian(std::string(text)) : std::string(text);
}

}    // namespace chatty
