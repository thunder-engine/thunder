/*
    This file is part of Thunder Next.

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
#include "astring.h"

namespace NextSuite {
    TEST(TStringTest, ReplaceAllAndEmptyReplacement) {
        TString value("a-b-a");
        value.replace("a", "");
        EXPECT_EQ(value, TString("-b-"));

        value = TString("a-b-a");
        value.replace("a", "x");
        EXPECT_EQ(value, TString("x-b-x"));

        value = TString("a-b");
        value.replace(TString(), "x");
        EXPECT_EQ(value, TString("a-b"));
    }

    TEST(TStringTest, SplitWithEmptySeparator) {
        TString value("abc");
        StringList parts = value.split(TString());
        ASSERT_EQ(parts.size(), 1);
        EXPECT_EQ(parts.front(), TString("abc"));
    }
}
