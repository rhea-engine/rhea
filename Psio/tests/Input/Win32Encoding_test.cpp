/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifdef _WIN32

#include <gtest/gtest.h>
#include <stdexcept>
#include "../../src/Platform/Win32/Win32Encoding.h"

using namespace psio;

TEST(Win32Encoding, Utf8Utf16RoundTrip)
{
    const std::string text = "A\xC3\xA4\xC3\xB6\xC3\xBC\xE2\x82\xAC\xF0\x9F\x98\x80";
    const std::wstring expected = L"A\u00E4\u00F6\u00FC\u20AC\U0001F600";
    EXPECT_EQ(utf8ToUtf16(text), expected);
    EXPECT_EQ(utf16ToUtf8(expected), text);
    EXPECT_TRUE(utf8ToUtf16("").empty());
    EXPECT_TRUE(utf16ToUtf8(L"").empty());
}

TEST(Win32Encoding, InvalidSequencesAreRejected)
{
    EXPECT_THROW(utf8ToUtf16("\xC3"), std::runtime_error);
    const wchar_t high = 0xD83D;
    const wchar_t low = 0xDE00;
    EXPECT_THROW(utf16ToUtf8(std::wstring_view(&high, 1)), std::runtime_error);
    EXPECT_THROW(utf16ToUtf8(std::wstring_view(&low, 1)), std::runtime_error);
}

TEST(Win32TextDecoder, DeliversCompleteCharacters)
{
    Win32TextDecoder decoder;
    EXPECT_EQ(decoder.consume(L'A'), "A");
    EXPECT_EQ(decoder.consume(L'\u00E4'), "\xC3\xA4");
    EXPECT_EQ(decoder.consume(L'\u20AC'), "\xE2\x82\xAC");
    EXPECT_TRUE(decoder.consume(0xD83D).empty());
    EXPECT_EQ(decoder.consume(0xDE00), "\xF0\x9F\x98\x80");
    EXPECT_EQ(decoder.consume(L'B'), "B");
}

TEST(Win32TextDecoder, RecoversFromIncompletePairs)
{
    Win32TextDecoder decoder;
    EXPECT_TRUE(decoder.consume(0xDE00).empty());
    EXPECT_TRUE(decoder.consume(0xD83D).empty());
    EXPECT_EQ(decoder.consume(L'A'), "A");
    EXPECT_TRUE(decoder.consume(0xD83D).empty());
    EXPECT_TRUE(decoder.consume(0xD83D).empty());
    EXPECT_EQ(decoder.consume(0xDE00), "\xF0\x9F\x98\x80");
}

TEST(Win32TextDecoder, ResetAndIndependentWindows)
{
    Win32TextDecoder first;
    Win32TextDecoder second;
    EXPECT_TRUE(first.consume(0xD83D).empty());
    EXPECT_TRUE(second.consume(0xDE00).empty());
    first.reset();
    EXPECT_TRUE(first.consume(0xDE00).empty());
    EXPECT_EQ(first.consume(L'\u00F6'), "\xC3\xB6");
}

#endif
