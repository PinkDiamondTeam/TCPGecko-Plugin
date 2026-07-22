#include "strUtils.h"

static void UCS2_to_UTF8(const wchar_t *src, char *dst)
{
    while (*src) {
        wchar_t ch = *(wchar_t*)src++;
        if (ch <= 0x7F) {
            *dst++ = (char) ch;
        } else if (ch <= 0x7FF) {
            *dst++ = 0xC0 | (char) ((ch >> 6) & 0x1F);
            *dst++ = 0x80 | (char) (ch & 0x3F);
        } else {
            *dst++ = 0xE0 | (char) ((ch >> 12) & 0x0F);
            *dst++ = 0x80 | (char) ((ch >> 6) & 0x3F);
            *dst++ = 0x80 | (char) (ch & 0x3F);
        }
    }
    *dst = '\0';
}

std::string UCS2ToUTF8(std::wstring ucs2)
{
    std::string utf8;
    char *tmp = new char[(ucs2.length() * 3) + 1];

    UCS2_to_UTF8(ucs2.c_str(), tmp);
    utf8 = tmp;
    delete[] tmp;
    return utf8;
}

std::string UCS2ToUTF8(const wchar_t *ucs2)
{
    int tsize = 0;

    for( ; ucs2[tsize]; tsize++);

    std::string utf8;
    char *tmp = new char[(tsize * 3) + 1];

    UCS2_to_UTF8(ucs2, tmp);
    utf8 = tmp;
    delete[] tmp;
    return utf8;
}

std::shared_ptr<const char[]> UCS2ToUTF8Ptr(std::wstring ucs2)
{
    char *result = new char[(ucs2.length() * 3) + 1];

    UCS2_to_UTF8(ucs2.c_str(), result);
    return std::shared_ptr<const char[]>(result);
}

std::shared_ptr<const char[]> UCS2ToUTF8Ptr(const wchar_t *ucs2)
{
    if(!ucs2) return nullptr;

    int tsize = 0; for( ; ucs2[tsize]; tsize++);
    char *result = new char[(tsize * 3) + 1];

    UCS2_to_UTF8(ucs2, result);
    return std::shared_ptr<const char[]>(result);
}

std::wstring UTF8ToUCS2(const char *utf8)
{
    std::wstring ucs2;
    wchar_t ch = 0;

    while (*utf8) {
        unsigned char byte = (unsigned char) *utf8++;

        if ((byte & 0x80) == 0) {
            // Single-byte UTF-8 sequence
            ch = (wchar_t) byte;
        } else if ((byte & 0xE0) == 0xC0) {
            // Two-byte UTF-8 sequence
            ch = (wchar_t) ((byte & 0x1F) << 6);
            byte = (unsigned char) *utf8++;
            ch |= (wchar_t) (byte & 0x3F);
        } else if ((byte & 0xF0) == 0xE0) {
            // Three-byte UTF-8 sequence
            ch = (wchar_t) ((byte & 0x0F) << 12);
            byte = (unsigned char) *utf8++;
            ch |= (wchar_t) ((byte & 0x3F) << 6);
            byte = (unsigned char) *utf8++;
            ch |= (wchar_t) (byte & 0x3F);
        }

        ucs2 += ch;
    }

    return ucs2;
}

std::string UCS2ToUCS1(const std::wstring& ucs2_string)
{
    std::string ucs1_string;

    for(wchar_t wchar : ucs2_string)
    {
        char byte = (wchar >> 8) ? '?' : (char)((wchar << 8) >> 8);

        ucs1_string.push_back(byte);
    }
    return ucs1_string;
}

std::wstring UCS1ToUCS2(const std::string& ucs1_string)
{
    std::wstring ucs2_string;

    for(char byte : ucs1_string)
    {
        wchar_t wchar = static_cast<wchar_t>(0x00) | static_cast<wchar_t>(byte);
        
        ucs2_string.push_back(wchar);
    }
    return ucs2_string;
}

std::u32string UTF8ToUTF32(const std::string& utf8Str)
{
    std::u32string utf32Str;

    for (std::size_t i = 0; i < utf8Str.size();) {
        char32_t codePoint = 0;
        std::size_t codePointSize = 0;

        // UTF-8文字列からコードポイントを抽出
        if ((utf8Str[i] & 0b10000000) == 0b00000000) {
            // 1バイト文字
            codePoint = utf8Str[i] & 0b01111111;
            codePointSize = 1;
        } else if ((utf8Str[i] & 0b11100000) == 0b11000000) {
            // 2バイト文字
            codePoint = utf8Str[i] & 0b00011111;
            codePointSize = 2;
        } else if ((utf8Str[i] & 0b11110000) == 0b11100000) {
            // 3バイト文字
            codePoint = utf8Str[i] & 0b00001111;
            codePointSize = 3;
        } else if ((utf8Str[i] & 0b11111000) == 0b11110000) {
            // 4バイト文字
            codePoint = utf8Str[i] & 0b00000111;
            codePointSize = 4;
        }

        for (std::size_t j = 1; j < codePointSize; ++j) {
            codePoint <<= 6;
            codePoint |= utf8Str[i + j] & 0b00111111;
        }

        utf32Str.push_back(codePoint);
        i += codePointSize;
    }

    return utf32Str;
}

std::string UTF32ToUTF8(const std::u32string& utf32Str)
{
    std::string utf8Str;

    for (char32_t codePoint : utf32Str) {
        if (codePoint <= 0x7F) {
            // 1バイト文字
            utf8Str.push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FF) {
            // 2バイト文字
            utf8Str.push_back(static_cast<char>((codePoint >> 6) | 0xC0));
            utf8Str.push_back(static_cast<char>((codePoint & 0x3F) | 0x80));
        } else if (codePoint <= 0xFFFF) {
            // 3バイト文字
            utf8Str.push_back(static_cast<char>((codePoint >> 12) | 0xE0));
            utf8Str.push_back(static_cast<char>(((codePoint >> 6) & 0x3F) | 0x80));
            utf8Str.push_back(static_cast<char>((codePoint & 0x3F) | 0x80));
        } else {
            // 4バイト文字
            utf8Str.push_back(static_cast<char>((codePoint >> 18) | 0xF0));
            utf8Str.push_back(static_cast<char>(((codePoint >> 12) & 0x3F) | 0x80));
            utf8Str.push_back(static_cast<char>(((codePoint >> 6) & 0x3F) | 0x80));
            utf8Str.push_back(static_cast<char>((codePoint & 0x3F) | 0x80));
        }
    }

    return utf8Str;
}