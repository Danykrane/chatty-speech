#include "Text.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace chatty::test {

TEST(TextTest, DetectsLanguageByLetters) {
    EXPECT_EQ(detectLanguage("Нижний Новгород."), Language::Russian);
    EXPECT_EQ(detectLanguage("I think it's Rome."), Language::English);
    EXPECT_EQ(detectLanguage("Chatty, расскажи сказку"), Language::Russian);
    EXPECT_EQ(detectLanguage("... 15!"), Language::None);
}

TEST(TextTest, FindsKeywordsInAnyCaseOnce) {
    EXPECT_THAT(findKeywords("СТОП, стоп! Чатти, хватит."), testing::ElementsAre("стоп", "chatty", "хватит"));
    EXPECT_THAT(findKeywords("Stop it, Chatty"), testing::ElementsAre("stop", "chatty"));
}

TEST(TextTest, IgnoresWordsThatOnlyContainKeyword) {
    EXPECT_THAT(findKeywords("Остановка стоп-кран? Нет, стопка. Unstoppable."), testing::ElementsAre("стоп"));
    EXPECT_THAT(findKeywords(""), testing::IsEmpty());
}

}    // namespace chatty::test
