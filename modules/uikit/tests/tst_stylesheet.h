/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "gtest/gtest.h"

#include <button.h>
#include <frame.h>
#include <stylesheet.h>
#include <tabbar.h>
#include <uikit.h>

#include <string>

namespace UikitSuite {

    class StyleSheetTestButton : public Button {
    public:
        std::string styleValueFor(const TString &property, int state = 0) {
            return styleValue(property, state).toStdString();
        }

        int stateIndexFor(const TString &state) {
            return stateIndex(state);
        }
    };

    class StyleSheetTest : public ::testing::Test {
    };

    TEST_F(StyleSheetTest, GroupedPseudoSelectorsApplyToEveryMatchedState) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        TabBar *tabBar = Widget::createWidget<TabBar>("Tabs");
        ASSERT_TRUE(tabBar != nullptr);
        StyleSheetTestButton button;
        button.setName("Tab");
        button.setParent(tabBar);

        StyleSheet styleSheet;
        styleSheet.setData(
            "TabBar > Button:hover , TabBar > Button:pressed { background-color: #7575FF; }"
            "Button:hover { background-color: #FF3F3F; }"
            "Button:pressed { background-color: #41FF41; }");
        styleSheet.resolve(&button);

        EXPECT_EQ(std::string("#7575FF"), button.styleValueFor("background-color", button.stateIndexFor("hover")));
        EXPECT_EQ(std::string("#7575FF"), button.styleValueFor("background-color", button.stateIndexFor("pressed")));
    }

    TEST_F(StyleSheetTest, ChildCombinatorIgnoresSurroundingWhitespace) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        TabBar *tabBar = Widget::createWidget<TabBar>("Tabs");
        ASSERT_TRUE(tabBar != nullptr);
        Frame *nested = Widget::createWidget<Frame>("Nested", tabBar);
        ASSERT_TRUE(nested != nullptr);
        StyleSheetTestButton button;
        button.setParent(nested);

        StyleSheet styleSheet;
        styleSheet.setData("TabBar > Button { background-color: #123456; }");
        styleSheet.resolve(&button);

        EXPECT_TRUE(button.styleValueFor("background-color").empty());
    }

    TEST_F(StyleSheetTest, GeneralSiblingCombinatorMatchesEarlierSiblings) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        Frame *parent = Widget::createWidget<Frame>("Parent");
        ASSERT_TRUE(parent != nullptr);
        StyleSheetTestButton first;
        StyleSheetTestButton second;
        first.setParent(parent);
        second.setParent(parent);

        StyleSheet styleSheet;
        styleSheet.setData("Button ~ Button { background-color: #123456; }");
        styleSheet.resolve(&second);

        EXPECT_EQ(std::string("#123456"), second.styleValueFor("background-color"));
    }

    TEST_F(StyleSheetTest, SelectorSpecificityUsesComponentsAndLaterEqualRulesWin) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        StyleSheetTestButton button;
        button.setName("Tab");
        button.addClass("x");

        StyleSheet styleSheet;
        styleSheet.setData(
            "#Tab { color: #111111; }"
            ".x.x.x.x.x.x.x.x.x.x.x { color: #222222; }"
            ".x { background-color: #111111; }"
            ".x { background-color: #222222; }");
        styleSheet.resolve(&button);

        EXPECT_EQ(std::string("#111111"), button.styleValueFor("color"));
        EXPECT_EQ(std::string("#222222"), button.styleValueFor("background-color"));
    }

    TEST_F(StyleSheetTest, UnsupportedPseudoSelectorDoesNotMatchButton) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        StyleSheetTestButton button;

        StyleSheet styleSheet;
        styleSheet.setData("Button:unknown { background-color: #123456; }");
        styleSheet.resolve(&button);

        EXPECT_TRUE(button.styleValueFor("background-color").empty());
    }

    TEST_F(StyleSheetTest, AttributeOperatorsMatchExactValuesAndWhitespaceTokens) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        StyleSheetTestButton tokensButton;
        StyleSheetTestButton exactButton;
        StyleSheetTestButton suffixButton;
        tokensButton.setText("alpha\tbeta");
        exactButton.setText("alpha");
        suffixButton.setText("ab");
        tokensButton.setName("Tokens");
        exactButton.setName("Exact");
        suffixButton.setName("Suffix");

        StyleSheet styleSheet;
        styleSheet.setData(
            "Button[text~=beta] { color: #111111; }"
            "Button[text|=alpha] { color: #222222; }"
            "Button[text$=abc] { background-color: #333333; }");
        styleSheet.resolve(&tokensButton);
        styleSheet.resolve(&exactButton);
        styleSheet.resolve(&suffixButton);

        EXPECT_EQ(std::string("#111111"), tokensButton.styleValueFor("color"));
        EXPECT_EQ(std::string("#222222"), exactButton.styleValueFor("color"));
        EXPECT_TRUE(suffixButton.styleValueFor("background-color").empty());
    }

    TEST_F(StyleSheetTest, DeclarationSplittingSkipsQuotedAndNestedSeparators) {
        Engine engine;
        engine.addModule(new UiKit(&engine));

        StyleSheetTestButton button;

        StyleSheet styleSheet;
        styleSheet.setData("Button { content: \"alpha;beta:gamma\"; padding: fn(one:two;three); }");
        styleSheet.resolve(&button);

        EXPECT_EQ(std::string("\"alpha;beta:gamma\""), button.styleValueFor("content"));
        EXPECT_EQ(std::string("fn(one:two;three)"), button.styleValueFor("padding"));
    }

}
