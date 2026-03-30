#include "Database.h"
#include <iostream>

void Database::checkError(SQLRETURN ret, SQLHANDLE handle, SQLSMALLINT type) {
    if (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) return;

    SQLWCHAR sqlState[6];
    SQLINTEGER nativeError;
    SQLWCHAR message[256];
    SQLSMALLINT messageLen;

    SQLGetDiagRec(type, handle, 1, sqlState, &nativeError,
        message, sizeof(message) / sizeof(SQLWCHAR), &messageLen);

    std::wcerr << L"SQL Error: " << message << std::endl;
}

Database::Database() : hEnv(nullptr), hDbc(nullptr), connected(false) {
    SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        std::wcerr << L"Failed to allocate environment handle" << std::endl;
        return;
    }

    ret = SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (void*)SQL_OV_ODBC3, 0);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        std::wcerr << L"Failed to set ODBC version" << std::endl;
        return;
    }

    ret = SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        std::wcerr << L"Failed to allocate connection handle" << std::endl;
    }
}

Database::~Database() {
    disconnect();
    if (hDbc) {
        SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
        hDbc = nullptr;
    }
    if (hEnv) {
        SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
        hEnv = nullptr;
    }
}

bool Database::connect(const std::wstring& server, const std::wstring& database) {
    std::wstring connStr = L"DRIVER={SQL Server};SERVER=" + server +
        L";DATABASE=" + database + L";Trusted_Connection=yes;";

    SQLWCHAR outConnStr[1024];
    SQLSMALLINT outConnStrLen;

    SQLRETURN ret = SQLDriverConnect(hDbc, NULL,
        (SQLWCHAR*)connStr.c_str(), SQL_NTS,
        outConnStr, 1024, &outConnStrLen,
        SQL_DRIVER_COMPLETE);

    if (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) {
        connected = true;
        return true;
    }

    checkError(ret, hDbc, SQL_HANDLE_DBC);
    return false;
}

void Database::disconnect() {
    if (hDbc && connected) {
        SQLDisconnect(hDbc);
        connected = false;
    }
}

bool Database::executeDirect(const std::wstring& query) {
    Statement stmt(*this);
    if (!stmt.prepare(query)) return false;
    return stmt.execute();
}

Database::Statement::Statement(Database& db) : db(db), hStmt(nullptr), prepared(false) {
    SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, db.hDbc, &hStmt);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        db.checkError(ret, hStmt, SQL_HANDLE_STMT);
    }
}

Database::Statement::~Statement() {
    close();
}

bool Database::Statement::prepare(const std::wstring& query) {
    if (!hStmt) return false;

    SQLRETURN ret = SQLPrepare(hStmt, (SQLWCHAR*)query.c_str(), SQL_NTS);
    if (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) {
        prepared = true;
        return true;
    }

    db.checkError(ret, hStmt, SQL_HANDLE_STMT);
    return false;
}

bool Database::Statement::execute() {
    if (!prepared || !hStmt) return false;
    SQLRETURN ret = SQLExecute(hStmt);
    return (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
}

void Database::Statement::close() {
    if (hStmt) {
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        hStmt = nullptr;
        prepared = false;
    }
}