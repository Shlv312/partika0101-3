#include "Logger.h"
#include <ctime>
#include <sstream>
#include <windows.h>

Logger::Logger(Database& database) : db(database) {}

void Logger::log(const std::wstring& actionType, const std::wstring& description) {
    std::wstring query = L"INSERT INTO Logs (ActionType, Description) VALUES (?, ?)";
    Database::Statement stmt(db);

    if (stmt.prepare(query)) {
        SQLHSTMT hStmt = stmt.getHandle();

        // Подготовка параметров
        SQLWCHAR action[51];
        SQLWCHAR desc[501];

        // Копирование строк с проверкой границ
        wcsncpy_s(action, 51, actionType.c_str(), _TRUNCATE);
        wcsncpy_s(desc, 501, description.c_str(), _TRUNCATE);

        // Используем SQLLEN вместо SQLINTEGER
        SQLLEN actionLen = SQL_NTS;
        SQLLEN descLen = SQL_NTS;

        // Привязка параметров
        SQLRETURN ret = SQLBindParameter(hStmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR,
            SQL_WVARCHAR, 50, 0, action, 0, &actionLen);

        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
            return;
        }

        ret = SQLBindParameter(hStmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR,
            SQL_WVARCHAR, 500, 0, desc, 0, &descLen);

        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
            return;
        }

        stmt.execute();
    }
}

void Logger::logAdd(const std::wstring& resourceName) {
    log(L"ADD", L"Added resource: " + resourceName);
}

void Logger::logDelete(const std::wstring& resourceName) {
    log(L"DELETE", L"Deleted resource: " + resourceName);
}

void Logger::logRestore(const std::wstring& resourceName) {
    log(L"RESTORE", L"Restored resource: " + resourceName);
}