#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include "Database.h"

class Logger {
private:
    Database& db;

    void log(const std::wstring& actionType, const std::wstring& description);

public:
    Logger(Database& database);

    void logAdd(const std::wstring& resourceName);
    void logDelete(const std::wstring& resourceName);
    void logRestore(const std::wstring& resourceName);
};

#endif