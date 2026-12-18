#include "Pronunciation.hpp"

#include <gtest/gtest.h>

namespace chatty::test {

namespace {

struct Example {
    std::string written;
    std::string spoken;
};

class RussianPronunciationTest : public testing::TestWithParam<Example> {};

}    // namespace

TEST_P(RussianPronunciationTest, SpellsOut) {
    EXPECT_EQ(spellOut(GetParam().written, Language::Russian), GetParam().spoken);
}

INSTANTIATE_TEST_SUITE_P(Examples, RussianPronunciationTest,
                         testing::Values(Example {"Осталось 0 попыток.", "Осталось ноль попыток."},
                                         Example {"Мне 12 лет, ему 40.", "Мне двенадцать лет, ему сорок."},
                                         Example {"На карте 345 городов.", "На карте триста сорок пять городов."},
                                         Example {"Встреча в 18:05.", "Встреча в восемнадцать пять."},
                                         Example {"Это 1-й, 23-й и 40-й дом.",
                                                  "Это первый, двадцать третий и сороковой дом."},
                                         Example {"Ждем 3 мая и 30 июня.", "Ждем третьего мая и тридцатого июня."},
                                         Example {"Рост 1,2 метра, вес 38,5.",
                                                  "Рост один и две десятых метра, вес тридцать восемь и пять десятых."},
                                         Example {"Буквы «Р» и «А».", "Буквы «Эр» и «А»."},
                                         Example {"Я Chatty, т. е. робот.", "Я Чатти, то есть робот."},
                                         Example {"Обычная фраза, без чисел!", "Обычная фраза, без чисел!"}));

TEST(PronunciationTest, LeavesEnglishToTheModel) {
    EXPECT_EQ(spellOut("It's 3:45, Chatty.", Language::English), "It's 3:45, Chatty.");
}

}    // namespace chatty::test
