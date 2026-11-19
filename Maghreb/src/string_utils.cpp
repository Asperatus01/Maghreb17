#include "utils/string_utils.hpp"
#include <windows.h>  // тут живёт MultiByteToWideChar

std::wstring StringUtils::utf8_to_wstring(const std::string& utf8) {
    if (utf8.empty()) return L"";

    int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (len == 0) return L"";

    std::wstring wstr(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wstr[0], len);
    return wstr;
}

std::string StringUtils::wstring_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";

    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return "";

    std::string utf8(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &utf8[0], len, nullptr, nullptr);
    return utf8;
}

std::wstring StringUtils::unescapeNewlinesUtf8(const std::string& input) {
    std::wstring result;
    result.reserve(input.size());

    size_t i = 0;
    while (i < input.size()) {
        // Если встретили "\n" как текст — превращаем в реальный перевод строки
        if (input[i] == '\\' && i + 1 < input.size() && input[i + 1] == 'n') {
            result += L'\n';
            i += 2;
            continue;
        }

        // Иначе считаем длину одного UTF‑8 символа (1–4 байта)
        size_t charLen = 1;
        unsigned char c = static_cast<unsigned char>(input[i]);

        if ((c & 0xE0) == 0xC0) {
            charLen = 2;
        }
        else if ((c & 0xF0) == 0xE0) {
            charLen = 3;
        }
        else if ((c & 0xF8) == 0xF0) {
            charLen = 4;
        }

        // Берем фрагмент ровно на один символ и конвертируем через существующую функцию
        std::string fragment = input.substr(i, charLen);
        result += utf8_to_wstring(fragment);

        i += charLen;
    }

    return result;
}

// Простая очистка: убирает пробелы, табы и кавычки по краям строки
std::string StringUtils::trimAndClean(const std::string& s) {
    size_t start = 0;
    size_t end = s.size();

    // 1. Убираем пробелы и табы слева
    while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }

    // 2. Убираем пробелы и табы справа
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }

    // 3. Если после обрезки по краям остались кавычки (из-за формата CSV "{"key":...}"), убираем их
    // Это нужно, если в файле ячейка была в кавычках: "{"key":1}"
    std::string trimmed = s.substr(start, end - start);
    if (!trimmed.empty() && trimmed.front() == '"' && trimmed.back() == '"') {
        return trimmed.substr(1, trimmed.size() - 2);
    }

    return trimmed;
}

