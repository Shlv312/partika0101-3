#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <string>
#include <regex>
#include <vector>
#include <algorithm>
#include <cctype>

class Validator {
public:
    static bool validateExtension(const std::wstring& filename);
    static bool validateName(const std::wstring& name);
    static bool isNumeric(const std::wstring& str);
    static int parseId(const std::wstring& input);

private:
    static std::vector<std::wstring> getAllowedExtensions();
    static std::wregex getInvalidPathChars();
};

#endif