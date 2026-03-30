#include "Validator.h"
#include <algorithm>
#include <cctype>
#include <string>

// Функция для получения списка разрешенных расширений
std::vector<std::wstring> Validator::getAllowedExtensions() {
    static std::vector<std::wstring> extensions = {
        L".txt", L".pdf", L".doc", L".docx", L".xls", L".xlsx",
        L".jpg", L".jpeg", L".png", L".gif", L".mp3", L".mp4",
        L".zip", L".rar", L".7z", L".exe", L".cpp", L".h", L".c", L".cpp"
    };
    return extensions;
}

// Функция для получения регулярного выражения недопустимых символов
std::wregex Validator::getInvalidPathChars() {
    static std::wregex invalidChars(L"[\\\\/:*?\"<>|]");
    return invalidChars;
}

bool Validator::validateExtension(const std::wstring& filename) {
    size_t dotPos = filename.find_last_of(L".");
    if (dotPos == std::wstring::npos) return false;

    std::wstring ext = filename.substr(dotPos);
    // Преобразование в нижний регистр
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);

    std::vector<std::wstring> extensions = getAllowedExtensions();
    return std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
}

bool Validator::validateName(const std::wstring& name) {
    if (name.empty() || name.length() > 255) return false;
    std::wregex invalidChars = getInvalidPathChars();
    return !std::regex_search(name, invalidChars);
}

bool Validator::isNumeric(const std::wstring& str) {
    if (str.empty()) return false;
    for (wchar_t c : str) {
        if (!iswdigit(c)) return false;
    }
    return true;
}

int Validator::parseId(const std::wstring& input) {
    if (!isNumeric(input)) return -1;
    return std::stoi(input);
}