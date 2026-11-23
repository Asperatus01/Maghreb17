#pragma once
#include <string>

class StringUtils {
public:
    // Статические методы — вызываются без создания объекта
    static std::wstring utf8_to_wstring(const std::string& utf8);
    static std::string  wstring_to_utf8(const std::wstring& wstr);
    // Новая функция: заменяет текстовую последовательность "\n" на реальный символ перевода строки,
    // корректно обрабатывая UTF‑8
    static std::wstring unescapeNewlinesUtf8(const std::string& input);
    static std::string trimAndClean(const std::string& s);
    static void normalizeDescription(std::wstring& description);
};