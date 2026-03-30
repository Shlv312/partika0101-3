#ifndef DATABASE_H
#define DATABASE_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <iostream>

class Database {
private:
    SQLHENV hEnv;
    SQLHDBC hDbc;
    bool connected;

    void checkError(SQLRETURN ret, SQLHANDLE handle, SQLSMALLINT type);

public:
    Database();
    ~Database();

    bool connect(const std::wstring& server, const std::wstring& database);
    void disconnect();
    bool isConnected() const { return connected; }

    SQLHDBC getConnection() const { return hDbc; }

    bool executeDirect(const std::wstring& query);

    class Statement {
    private:
        SQLHSTMT hStmt;
        Database& db;
        bool prepared;

    public:
        Statement(Database& db);
        ~Statement();

        bool prepare(const std::wstring& query);
        bool execute();
        SQLHSTMT getHandle() const { return hStmt; }
        void close();
    };

    friend class Statement;
};

#endif