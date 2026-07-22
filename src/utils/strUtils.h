#pragma once

#include <memory>
#include <string>

std::string UCS2ToUTF8(std::wstring ucs2);

std::string UCS2ToUTF8(const wchar_t *ucs2);

std::shared_ptr<const char[]> UCS2ToUTF8Ptr(std::wstring ucs2);

std::shared_ptr<const char[]> UCS2ToUTF8Ptr(const wchar_t *ucs2);

std::wstring UTF8ToUCS2(const char *utf8);

std::string UCS2ToUCS1(const std::wstring& ucs2_string);

std::wstring UCS1ToUCS2(const std::string& ucs1_string);

std::u32string UTF8ToUTF32(const std::string& utf8Str);

std::string UTF32ToUTF8(const std::u32string& utf32Str);