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

#include "astring.h"

#include <algorithm>
#include <iostream>
#include <sstream>

/*!
    \class TString
    \brief The TString class provides a Unicode character string.
    \since Next 1.0
    \inmodule Core
*/

/*!
    Constructs an empty string.
*/
TString::TString() {

}
/*!
    Constructs a string from a byte array.
*/
TString::TString(const ByteArray &array) {
    m_data = std::string(array.begin(), array.end());
}
/*!
    Constructs a string from a standard string.
*/
TString::TString(const std::string &str) :
        m_data(str) {

}
/*!
    Constructs a string from a C-style null-terminated string.
*/
TString::TString(const char *str) :
        m_data(str) {

}
/*!
    Constructs a string of the given \a n size with every character set to \a ch.
*/
TString::TString(int n, const char ch) {
    m_data.resize(n);
    std::fill(m_data.begin(), m_data.end(), ch);
}
/*!
    Returns true if this string is equal to \a other; otherwise returns false.

    The comparison is case-sensitive.
*/
bool TString::operator== (const TString &other) const {
    return m_data == other.m_data;
}
/*!
    Returns true if this string is NOT equal to \a other; otherwise returns false.

    The comparison is case-sensitive.
*/
bool TString::operator!= (const TString &other) const {
    return m_data != other.m_data;
}
/*!
    Returns true if this is lexically less than \a other; otherwise returns false.
*/
bool TString::operator< (const TString &other) const {
    return m_data < other.m_data;
}
/*!
    Returns the character at the specified \a position in the string as a modifiable reference.
*/
char &TString::operator[] (int position) {
    return m_data[position];
}
/*!
    Returns a string that is the result of concatenating this string and \a other.
*/
TString TString::operator+ (const TString &other) const {
    return m_data + other.m_data;
}
/*!
    Returns a string that is the result of concatenating this string and \a other standard string.
*/
TString TString::operator+ (const std::string &other) const {
    return m_data + other;
}
/*!
    Returns a string that is the result of concatenating this string and null terminated \a other charcter string.
*/
TString TString::operator+ (const char *other) const {
    return m_data + other;
}
/*!
    Returns a string that is the result of concatenating this string and \a ch character.
*/
TString TString::operator+ (char ch) const {
    return m_data + ch;
}
/*!
    Appends the string \a other onto the end of this string and returns a reference to this string.
*/
TString &TString::operator+= (const TString &other) {
    m_data += other.m_data;
    return *this;
}
/*!
    Appends the standard string \a str to this string.
*/
TString &TString::operator+= (const std::string &str) {
    m_data += str;
    return *this;
}
/*!
    Appends the string \a str to this string. The const char pointer is converted to Unicode using the fromUtf8() function.
*/
TString &TString::operator+= (const char *str) {
    m_data += str;
    return *this;
}
/*!
    Appends the character \a ch to this string.
*/
TString &TString::operator+= (const char ch) {
    m_data += ch;
    return *this;
}
/*!
    Appends the string \a str onto the end of this string.
*/
TString &TString::append(const TString &str) {
    m_data.append(str.data());
    return *this;
}
/*!
    Appends the standard string \a str onto the end of this string.
*/
TString &TString::append(const std::string &str) {
    m_data.append(str);
    return *this;
}
/*!
    Appends the string \a str to this string. The given const char pointer is converted to Unicode.
*/
TString &TString::append(const char *str) {
    m_data.append(str);
    return *this;
}
/*!
    Appends a string of the given \a n size with every character set to \a ch.
*/
TString &TString::append(const char ch, int n) {
    m_data.append(n, ch);
    return *this;
}
/*!
    Returns the character at the given index \a position in the string.
*/
char TString::at(int position) const {
    return m_data.at(position);
}
/*!
    Returns the last character in the string.
*/
char TString::back() const {
    return m_data.back();
}
/*!
    Clears the contents of the string and makes it empty.
*/
void TString::clear() {
    m_data.clear();
}
/*!
    Compares this string with \a other string and returns a negative integer if this is less than \a other, a positive integer if it is greater than \a other, and zero if they are equal.
*/
int TString::compare(const TString &other) const {
    return m_data.compare(other.m_data);
}
/*!
    Returns true if this string contains an occurrence of the string \a str; otherwise returns false.
*/
bool TString::contains(const TString &str) const {
    return m_data.find(str.data()) != std::string::npos;
}
/*!
    Returns a pointer to the data stored in the TString.
*/
const char *TString::data() const {
    return m_data.c_str();
}
/*!
    Joins all the string \a list strings into a single string with each element separated by the given \a separator (which can be an empty string).
*/
TString TString::join(const StringList &list, const char *separator) {
    TString s;

    int i = 0;
    for(auto &it : list) {
        s += it;
        if(i >= (list.size() - 1)) {
            break; // escaping in the last iteration
        }
        i++;
        s += separator; // concatenating string
    }
    return s;
}
/*!
    Returns true if string is empty; otherwise returns false.
*/
bool TString::isEmpty() const {
    return m_data.empty();
}
/*!
    Returns true if this string starts with the string \a str; otherwise returns false.
    The comparison is case-sensitive.
*/
bool TString::startsWith(const TString &str) const {
    if (str.length() > length()) {
        return false;
    }
    return m_data.compare(0, str.length(), str.m_data) == 0;
}
/*!
    Returns the index position of the first occurrence of the string \a str at specific \a offset in this string. Returns -1 if \a str is not found.
*/
int TString::indexOf(const TString &str, uint32_t offset) const {
    const size_t pos = m_data.find(str.m_data, offset);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
}
/*!
    Returns the index position of the first occurrence of the character \a ch in this string. Returns -1 if \a ch is not found.
*/
int TString::indexOf(const char ch, uint32_t offset) const {
    const size_t pos = m_data.find(ch, offset);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
}
/*!
    Returns a string that contains \a n characters of this string, starting at the specified \a position index up to, but not including.
*/
TString TString::mid(int position, int n) const {
    return m_data.substr(position, n);
}
/*!
    Returns the index position of the last occurrence of the string \a str in this string, searching backward from index position from.
*/
int TString::lastIndexOf(const TString &str) const {
    const size_t pos = m_data.rfind(str.m_data);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
}
/*!
    Returns the index position of the last occurrence of the character \a ch in this string, searching backward from index position from.
*/
int TString::lastIndexOf(const char ch) const {
    const size_t pos = m_data.rfind(ch);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
}
/*!
    Returns the number of characters in this string.
*/
int TString::length() const {
    return m_data.length();
}
/*!
    Returns a substring that contains the \a n leftmost characters of this string.
*/
TString TString::left(int n) const {
    return m_data.substr(0, n);
}
/*!
    Returns a string representing the long integer number \a in.
*/
TString TString::number(long long in) {
    std::stringstream stream;
    stream << in;
    return stream.str();
}
/*!
    Returns a string representing the integer number \a in.
*/
TString TString::number(int in) {
    std::stringstream stream;
    stream << in;
    return stream.str();
}
/*!
    Returns a string representing the floating-point number \a in.
*/
TString TString::number(float in) {
    return std::to_string(in);
}
/*!
    Removes every occurrence of the given \a str string in this string, and returns a reference to this string.
*/
TString &TString::remove(const TString &str) {
    if(str.isEmpty()) {
        return *this;
    }
    std::string::size_type i = 0;
    while((i = m_data.find(str.toStdString(), i)) != std::string::npos) {
        m_data.erase(i, str.length());
    }
    return *this;
}
/*!
    Removes every occurrence of the character \a ch in this string, and returns a reference to this string.
*/
TString &TString::remove(const char ch) {
    m_data.erase(std::remove(m_data.begin(), m_data.end(), ch), m_data.end());
    return *this;
}
/*!
    Replaces every occurrence of the string \a before with the string \a after and returns a reference to this string.
*/
TString &TString::replace(const TString &before, const TString &after) {
    if(before.isEmpty()) {
        return *this;
    }
    std::size_t pos = 0;
    while((pos = m_data.find(before.m_data, pos)) != std::string::npos) {
        m_data.replace(pos, before.length(), after.m_data);
        pos += after.length();
    }
    return *this;
}
/*!
    Replaces every occurrence of the character \a before with the character \a after and returns a reference to this string.
*/
TString &TString::replace(const char before, const char after) {
    std::replace(m_data.begin(), m_data.end(), before, after);
    return *this;
}
/*!
    Removes the first character in this string. If the string is empty, this function does nothing.
*/
TString &TString::removeFirst() {
    if(!m_data.empty()) {
        m_data.erase(m_data.begin());
    }
    return *this;
}
/*!
    Removes the last character in this string. If the string is empty, this function does nothing.
*/
TString &TString::removeLast() {
    if(!m_data.empty()) {
        m_data.pop_back();
    }
    return *this;
}
/*!
    Returns a substring that contains the \a n rightmost characters of the string.
*/
TString TString::right(int n) const {
    if(n <= 0) {
        return TString();
    }
    if(n >= static_cast<int>(m_data.size())) {
        return *this;
    }
    return m_data.substr(m_data.size() - n);
}
/*!
    Returns the number of characters in this string.
*/
int TString::size() const {
    return m_data.size();
}
/*!
    Splits the string into substrings wherever \a sep occurs, and returns the list of those strings.
*/
StringList TString::split(const char sep) const {
    std::istringstream stream(m_data);
    std::istringstream &f = stream;

    StringList result;

    std::string str;
    while(std::getline(f, str, sep)) {
        result.push_back(str);
    }
    return result;
}
/*!
    Splits the string into substrings wherever \a sep occurs, and returns the list of those strings.
*/
StringList TString::split(const TString &sep) const {
    StringList result;

    if(sep.isEmpty()) {
        result.push_back(*this);
        return result;
    }

    size_t posEnd;
    size_t posStart = 0;
    size_t delimLen = sep.length();

    while ((posEnd = m_data.find(sep.toStdString(), posStart)) != std::string::npos) {
        result.push_back(m_data.substr(posStart, posEnd - posStart));
        posStart = posEnd + delimLen;
    }

    result.push_back(m_data.substr(posStart));

    return result;
}
/*!
    Returns a std::string object with the data contained in this TString.
*/
const std::string &TString::toStdString() const {
    return m_data;
}
/*!
    Returns a std::wstring object with the data contained in this TString.
*/
std::wstring TString::toStdWString() const {
    return std::wstring(m_data.begin(), m_data.end());
}
/*!
    Returns a lowercase copy of the string.
*/
TString TString::toLower() const {
    std::string ret(m_data);

    std::transform(ret.begin(), ret.end(), ret.begin(), ::tolower);

    return TString(ret);
}
/*!
    Returns an uppercase copy of the string.
*/
TString TString::toUpper() const {
    std::string ret(m_data);

    std::transform(ret.begin(), ret.end(), ret.begin(), ::toupper);

    return TString(ret);
}
/*!
    Returns the string converted to a float value. Returns 0 if the conversion fails.
*/
float TString::toFloat() const {
    try {
        return std::stof(m_data);
    } catch (...) {
        return 0.0f;
    }
}
/*!
    Returns the string converted to an int. Returns 0 if the conversion fails.
*/
int TString::toInt() const {
    try {
        return std::stoi(m_data);
    } catch (...) {
        return 0;
    }
}
/*!
    Returns the string converted to a long. Returns 0 if the conversion fails.
*/
size_t TString::toLong() const {
    try {
        return std::stoull(m_data);
    } catch (...) {
        return 0;
    }
}

// trim from end of string (right)
std::string &rtrim(std::string &s, const char *t) {
    s.erase(s.find_last_not_of(t) + 1);
    return s;
}

// trim from beginning of string (left)
std::string &ltrim(std::string &s, const char *t) {
    s.erase(0, s.find_first_not_of(t));
    return s;
}
/*!
    Returns a string that has whitespace removed from the start and the end.
    This includes the ASCII characters '\\t', '\\n', '\\v', '\\f', '\\r', and ' '.
*/
TString TString::trimmed() const {
    return trim(" \t\n\r\f\v");
}

/*!
    Returns a string that has all characters from \a t removed from the start and the end.
 */
TString TString::trim(const char *t) const {
    std::string ret = m_data;

    if(m_data.empty()) {
        return *this;
    }
    return rtrim(ltrim(ret, t), t);
}

static inline bool isWhitespace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' ||
           ch == '\r' || ch == '\v' || ch == '\f';
}
/*!
    Returns a string that has whitespace removed from the start and the end, and that has each sequence of internal whitespace replaced with a single space.
*/
TString TString::simplified() const {
    if(m_data.empty()) {
        return TString();
    }

    std::string result;
    bool lastWasSpace = true;

    for(char ch : m_data) {
        if(isWhitespace(ch)) {
            if(!lastWasSpace) {
                result.push_back(' ');
                lastWasSpace = true;
            }
        } else {
            result.push_back(ch);
            lastWasSpace = false;
        }
    }

    if(!result.empty() && result.back() == ' ') {
        result.pop_back();
    }

    return TString(result);
}
/*!
    Returns a reference to the first character in the string.
*/
char TString::front() const {
    return m_data.front();
}
/*!
    Returns a TString initialized with the first size characters of the Unicode string \a unicode (encoded as UTF-32).
*/
TString TString::fromWc32(uint32_t unicode) {
    std::string result;
    if(unicode < 0x007F) {
        result += (char)unicode;
    } else if(unicode < 0x07FF) {
        result += (char)(0xC0 + (unicode >> 6));
        result += (char)(0x80 + (unicode & 0x3F));
    } else if(unicode < 0xFFFF) {
        result += (char)(0xE0 + (unicode >> 12));
        result += (char)(0x80 + (unicode >> 6 & 0x3F));
        result += (char)(0x80 + (unicode & 0x3F));
    } else {
        result += (char)(0xF0 + (unicode >> 18));
        result += (char)(0x80 + (unicode >> 12 & 0x3F));
        result += (char)(0x80 + (unicode >> 6 & 0x3F));
        result += (char)(0x80 + (unicode & 0x3F));
    }
    return result;
}
/*!
    Returns a copy of the \a in string. The given string is assumed to be encoded in utf16 if the size of wchar_t is 2 bytes (e.g. on windows).
*/
TString TString::fromWString(const std::wstring &in) {
    TString result;
    for(auto it : in) {
        result += fromWc32(it);
    }
    return result;
}
/*!
    Returns a copy of the \a in string. The given string is assumed to be encoded in UTF-32.
*/
TString TString::fromUtf32(const std::u32string &in) {
    TString result;
    for(auto it : in) {
        result += fromWc32(it);
    }
    return result;
}
/*!
    Returns a std::u32string object with the data contained in this TString.
*/
std::u32string TString::toUtf32() const {
    std::u32string result;

    const char *p = m_data.c_str();
    const char *lim = p + m_data.size();

    uint32_t high;

    uint8_t n = 0;
    for (; p < lim; p += n) {
        // Get number of bytes for one wide character.

        n = 1;	// default: 1 byte. Used when skipping bytes.
        if ((*p & 0x80) == 0) {
            high = (uint32_t)*p;
        } else if ((*p & 0xe0) == 0xc0) {
            n = 2;
            high = (uint32_t)(*p & 0x1f);
        } else if ((*p & 0xf0) == 0xe0) {
            n = 3;
            high = (uint32_t)(*p & 0x0f);
        } else if ((*p & 0xf8) == 0xf0) {
            n = 4;
            high = (uint32_t)(*p & 0x07);
        } else if ((*p & 0xfc) == 0xf8) {
            n = 5;
            high = (uint32_t)(*p & 0x03);
        } else if ((*p & 0xfe) == 0xfc) {
            n = 6;
            high = (uint32_t)(*p & 0x01);
        } else {
            continue;
        }
        // does the sequence header tell us truth about length?
        if(lim - p <= n - 1) {
            n = 1;
            continue;	// skip
        }
        // Validate sequence.
        // All symbols must have higher bits set to 10xxxxxx
        uint32_t i;
        if(n > 1) {
            for(i = 1; i < n; i++) {
                if((p[i] & 0xc0) != 0x80)
                    break;
            }
            if(i != n) {
                n = 1;
                continue;	// skip
            }
        }

        uint32_t out = 0;
        uint32_t n_bits = 0;
        for(i = 1; i < n; i++) {
            out |= (uint32_t)(p[n - i] & 0x3f) << n_bits;
            n_bits += 6;
        }
        out |= high << n_bits;

        result += out;
    }
    return result;
}
/*!
    Encodes a ByteArray \a data into a Base64 string.
    If \a lineBreaks is true, line breaks are added every 76 characters.
    \sa toByteArray()
*/
TString TString::fromByteArray(const ByteArray &data, bool lineBreaks) {
    if(data.empty()) {
        return TString();
    }

    const unsigned char *input = data.data();
    size_t inputLen = data.size();

    size_t outputLen = ((inputLen + 2) / 3) * 4;
    if(lineBreaks) {
        outputLen += (outputLen / 76) * 2; // \r\n
    }

    std::string output;
    output.reserve(outputLen);

    size_t i = 0;
    size_t linePos = 0;

    static const char BASE64_CHARS[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    while(i < inputLen) {
        unsigned char byte1 = input[i];
        unsigned char byte2 = (i + 1 < inputLen) ? input[i + 1] : 0;
        unsigned char byte3 = (i + 2 < inputLen) ? input[i + 2] : 0;

        output.push_back(BASE64_CHARS[byte1 >> 2]);
        output.push_back(BASE64_CHARS[((byte1 & 0x03) << 4) | (byte2 >> 4)]);

        if(i + 1 < inputLen) {
            output.push_back(BASE64_CHARS[((byte2 & 0x0F) << 2) | (byte3 >> 6)]);
        } else {
            output.push_back('=');
        }

        if(i + 2 < inputLen) {
            output.push_back(BASE64_CHARS[byte3 & 0x3F]);
        } else {
            output.push_back('=');
        }

        i += 3;
        linePos += 4;

        if(lineBreaks && linePos >= 76 && i < inputLen) {
            output.push_back('\r');
            output.push_back('\n');
            linePos = 0;
        }
    }

    return TString(output);
}

bool isBase64Char(char ch) {
    return (ch >= 'A' && ch <= 'Z') ||
           (ch >= 'a' && ch <= 'z') ||
           (ch >= '0' && ch <= '9') ||
           ch == '+' || ch == '/' ||
           ch == '=';
}

unsigned char base64DecodeChar(char ch) {
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
    if (ch >= '0' && ch <= '9') return ch - '0' + 52;
    if (ch == '+') return 62;
    if (ch == '/') return 63;
    return 64; // Invalid
}
/*!
    Decodes a Base64 string into a ByteArray.
    \sa fromByteArray()
*/
ByteArray TString::toByteArray() const {
    if (m_data.empty()) {
        return ByteArray();
    }

    std::string clean;
    clean.reserve(m_data.length());

    for(size_t i = 0; i < m_data.length(); ++i) {
        char ch = m_data[i];
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            clean.push_back(ch);
        }
    }

    if(clean.empty()) {
        return ByteArray();
    }

    if(clean.length() % 4 != 0) {
        return ByteArray();
    }

    for(size_t i = 0; i < clean.length(); ++i) {
        char ch = clean[i];
        if (ch != '=' && !isBase64Char(ch)) {
            return ByteArray();
        }
    }

    int padding = 0;
    if(clean.length() >= 2 && clean[clean.length() - 1] == '=') {
        padding++;
    }
    if(clean.length() >= 3 && clean[clean.length() - 2] == '=') {
        padding++;
    }

    size_t outputLen = (clean.length() / 4) * 3 - padding;
    ByteArray output;
    output.reserve(outputLen);

    const char *data = clean.c_str();
    size_t len = clean.length();

    for (size_t i = 0; i < len; i += 4) {
        unsigned char c1 = base64DecodeChar(data[i]);
        unsigned char c2 = base64DecodeChar(data[i + 1]);
        unsigned char c3 = (i + 2 < len && data[i + 2] != '=') ? base64DecodeChar(data[i + 2]) : 0;
        unsigned char c4 = (i + 3 < len && data[i + 3] != '=') ? base64DecodeChar(data[i + 3]) : 0;

        if(c1 > 63 || c2 > 63 || c3 > 63 || c4 > 63) {
            return ByteArray();
        }

        output.push_back((c1 << 2) | (c2 >> 4));

        if(i + 2 < len && data[i + 2] != '=') {
            output.push_back(((c2 & 0x0F) << 4) | (c3 >> 2));
        }

        if(i + 3 < len && data[i + 3] != '=') {
            output.push_back(((c3 & 0x03) << 6) | c4);
        }
    }

    return output;
}
/*!
    Returns a copy of this string with the lowest-numbered place-marker %1 replaced by string \a arg1.
*/
TString TString::arg(const TString &arg1) const {
    TString result(*this);
    return result.replace("%1", arg1);
}
/*!
    Returns a copy of this string with the lowest-numbered place-marker %1, %2 replaced by string \a arg1 and \a arg2.
*/
TString TString::arg(const TString &arg1, const TString &arg2) const {
    TString result(*this);
    return result.replace("%1", arg1).replace("%2", arg2);
}
/*!
    Returns a copy of this string with the lowest-numbered place-marker %1, %2, %3 replaced by string \a arg1, \a arg2 and \a arg3.
*/
TString TString::arg(const TString &arg1, const TString &arg2, const TString &arg3) const {
    TString result(*this);
    return result.replace("%1", arg1).replace("%2", arg2).replace("%3", arg3);
}
/*!
    Returns a copy of this string with the lowest-numbered place-marker %1, %2, %3, %4 replaced by string \a arg1, \a arg2, \a arg3 and \a arg4.
*/
TString TString::arg(const TString &arg1, const TString &arg2, const TString &arg3, const TString &arg4) const {
    TString result(*this);
    return result.replace("%1", arg1).replace("%2", arg2).replace("%3", arg3).replace("%4", arg4);
}
/*!
    Returns a copy of this string with the lowest-numbered place-marker %1, %2, %3, %4, %5 replaced by string \a arg1, \a arg2, \a arg3, \a arg4 and \a arg5.
*/
TString TString::arg(const TString &arg1, const TString &arg2, const TString &arg3, const TString &arg4, const TString &arg5) const {
    TString result(*this);
    return result.replace("%1", arg1).replace("%2", arg2).replace("%3", arg3).replace("%4", arg4).replace("%5", arg5);
}
/*!
    Returns a copy of this string with the lowest-numbered place-marker %1, %2, %3, %4, %5, %6 replaced by string \a arg1, \a arg2, \a arg3, \a arg4, \a arg5 and \a arg6.
*/
TString TString::arg(const TString &arg1, const TString &arg2, const TString &arg3, const TString &arg4, const TString &arg5, const TString &arg6) const {
    TString result(*this);
    return result.replace("%1", arg1).replace("%2", arg2).replace("%3", arg3).replace("%4", arg4).replace("%5", arg5).replace("%6", arg6);
}
