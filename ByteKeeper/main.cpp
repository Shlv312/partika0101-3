#include "Database.h"
#include "Logger.h"
#include "Validator.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <windows.h>
#include <vector>

using namespace std;

// Установка цвета консоли
void setColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

// Функция для вывода ошибок
void showError(const wstring& message) {
    setColor(12);
    wcout << L"[ОШИБКА] " << message << L"\n";
    setColor(7);
}

// Функция для вывода успеха
void showSuccess(const wstring& message) {
    setColor(10);
    wcout << L"[УСПЕХ] " << message << L"\n";
    setColor(7);
}

// Функция для вывода информации
void showInfo(const wstring& message) {
    setColor(11);
    wcout << L"[ИНФО] " << message << L"\n";
    setColor(7);
}

// Получение списка доступных серверов
vector<wstring> getPossibleServers() {
    vector<wstring> servers;

    // Добавляем стандартные имена серверов
    servers.push_back(L"localhost");
    servers.push_back(L".\\SQLEXPRESS");
    servers.push_back(L"(local)");
    servers.push_back(L".");
    servers.push_back(L"localhost\\SQLEXPRESS");
    servers.push_back(L"127.0.0.1");
    servers.push_back(L"(localdb)\\MSSQLLocalDB");

    // Получаем имя компьютера
    WCHAR computerName[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD size = MAX_COMPUTERNAME_LENGTH + 1;
    if (GetComputerNameW(computerName, &size)) {
        servers.push_back(computerName);
        servers.push_back(wstring(computerName) + L"\\SQLEXPRESS");
    }

    return servers;
}

// Тест подключения с подробной диагностикой
bool testDatabaseConnection(Database& db, const wstring& server, const wstring& database) {
    showInfo(L"Попытка подключения к серверу: " + server);
    showInfo(L"База данных: " + database);

    bool result = db.connect(server, database);

    if (result) {
        showSuccess(L"Подключение успешно!");

        // Проверяем существование таблиц
        wstring query = L"SELECT COUNT(*) FROM Categories";
        Database::Statement stmt(db);

        if (stmt.prepare(query) && stmt.execute()) {
            SQLHSTMT hStmt = stmt.getHandle();
            int count = 0;
            SQLLEN cbCount = 0;

            if (SQLFetch(hStmt) == SQL_SUCCESS) {
                SQLGetData(hStmt, 1, SQL_C_LONG, &count, sizeof(count), &cbCount);
                showSuccess(L"Таблица Categories найдена, записей: " + to_wstring(count));
                return true;
            }
        }
        else {
            showError(L"Таблица Categories не найдена!");
        }
    }
    else {
        showError(L"Не удалось подключиться");
    }

    return false;
}

// Создание базы данных, если её нет
void createDatabaseIfNotExists(Database& db, const wstring& server) {
    showInfo(L"Проверка существования базы данных ByteKeeperDB...");

    // Подключаемся к master базе
    Database tempDb;
    if (tempDb.connect(server, L"master")) {
        showSuccess(L"Подключение к master базе успешно");

        // Проверяем существование базы
        wstring checkQuery = L"SELECT COUNT(*) FROM sys.databases WHERE name = 'ByteKeeperDB'";
        Database::Statement checkStmt(tempDb);

        if (checkStmt.prepare(checkQuery) && checkStmt.execute()) {
            SQLHSTMT hStmt = checkStmt.getHandle();
            int count = 0;
            SQLLEN cbCount = 0;

            if (SQLFetch(hStmt) == SQL_SUCCESS) {
                SQLGetData(hStmt, 1, SQL_C_LONG, &count, sizeof(count), &cbCount);

                if (count == 0) {
                    showInfo(L"База данных не найдена. Создаем...");

                    // Создаем базу данных
                    wstring createDbQuery = L"CREATE DATABASE ByteKeeperDB";
                    Database::Statement createStmt(tempDb);

                    if (createStmt.prepare(createDbQuery) && createStmt.execute()) {
                        showSuccess(L"База данных ByteKeeperDB создана");
                    }
                    else {
                        showError(L"Не удалось создать базу данных");
                    }
                }
                else {
                    showSuccess(L"База данных ByteKeeperDB уже существует");
                }
            }
        }

        tempDb.disconnect();
    }
    else {
        showError(L"Не удалось подключиться к master базе");
    }
}

// Создание таблиц
bool createTables(Database& db) {
    showInfo(L"Создание таблиц...");

    // Создание таблицы Categories
    wstring createCategories = L"IF NOT EXISTS (SELECT * FROM sysobjects WHERE name='Categories' AND xtype='U') "
        L"CREATE TABLE Categories ("
        L"CategoryID INT IDENTITY(1,1) PRIMARY KEY,"
        L"CategoryName NVARCHAR(100) NOT NULL UNIQUE)";

    // Создание таблицы Users
    wstring createUsers = L"IF NOT EXISTS (SELECT * FROM sysobjects WHERE name='Users' AND xtype='U') "
        L"CREATE TABLE Users ("
        L"UserID INT IDENTITY(1,1) PRIMARY KEY,"
        L"UserName NVARCHAR(100) NOT NULL UNIQUE)";

    // Создание таблицы Resources
    wstring createResources = L"IF NOT EXISTS (SELECT * FROM sysobjects WHERE name='Resources' AND xtype='U') "
        L"CREATE TABLE Resources ("
        L"ResourceID INT IDENTITY(1,1) PRIMARY KEY,"
        L"Name NVARCHAR(255) NOT NULL,"
        L"Size BIGINT NOT NULL,"
        L"Extension NVARCHAR(10) NOT NULL,"
        L"CategoryID INT FOREIGN KEY REFERENCES Categories(CategoryID),"
        L"OwnerID INT FOREIGN KEY REFERENCES Users(UserID),"
        L"CreatedDate DATETIME DEFAULT GETDATE(),"
        L"isDeleted BIT DEFAULT 0)";

    // Создание таблицы Logs
    wstring createLogs = L"IF NOT EXISTS (SELECT * FROM sysobjects WHERE name='Logs' AND xtype='U') "
        L"CREATE TABLE Logs ("
        L"LogID INT IDENTITY(1,1) PRIMARY KEY,"
        L"ActionType NVARCHAR(50) NOT NULL,"
        L"Description NVARCHAR(500) NOT NULL,"
        L"ActionDate DATETIME DEFAULT GETDATE())";

    // Выполняем создание таблиц
    vector<wstring> queries = { createCategories, createUsers, createResources, createLogs };

    for (const auto& query : queries) {
        Database::Statement stmt(db);
        if (!stmt.prepare(query) || !stmt.execute()) {
            showError(L"Ошибка при создании таблицы");
            return false;
        }
    }

    showSuccess(L"Таблицы созданы успешно");
    return true;
}

// Заполнение начальными данными
void insertInitialData(Database& db) {
    showInfo(L"Проверка начальных данных...");

    // Проверяем и добавляем категории
    wstring checkCategories = L"SELECT COUNT(*) FROM Categories";
    Database::Statement checkStmt(db);

    if (checkStmt.prepare(checkCategories) && checkStmt.execute()) {
        SQLHSTMT hStmt = checkStmt.getHandle();
        int count = 0;
        SQLLEN cbCount = 0;

        if (SQLFetch(hStmt) == SQL_SUCCESS) {
            SQLGetData(hStmt, 1, SQL_C_LONG, &count, sizeof(count), &cbCount);

            if (count == 0) {
                showInfo(L"Добавление категорий...");
                vector<wstring> categories = { L"Документы", L"Медиа", L"Архивы", L"Исполняемые файлы", L"Прочее" };

                for (const auto& cat : categories) {
                    wstring insertQuery = L"INSERT INTO Categories (CategoryName) VALUES (?)";
                    Database::Statement insertStmt(db);

                    if (insertStmt.prepare(insertQuery)) {
                        SQLHSTMT hInsert = insertStmt.getHandle();
                        SQLWCHAR name[101];
                        wcsncpy_s(name, 101, cat.c_str(), _TRUNCATE);
                        SQLLEN nameLen = SQL_NTS;

                        SQLBindParameter(hInsert, 1, SQL_PARAM_INPUT, SQL_C_WCHAR,
                            SQL_WVARCHAR, 100, 0, name, 0, &nameLen);
                        insertStmt.execute();
                    }
                }
                showSuccess(L"Категории добавлены");
            }
        }
    }

    // Проверяем и добавляем пользователей
    wstring checkUsers = L"SELECT COUNT(*) FROM Users";
    Database::Statement checkUsersStmt(db);

    if (checkUsersStmt.prepare(checkUsers) && checkUsersStmt.execute()) {
        SQLHSTMT hStmt = checkUsersStmt.getHandle();
        int count = 0;
        SQLLEN cbCount = 0;

        if (SQLFetch(hStmt) == SQL_SUCCESS) {
            SQLGetData(hStmt, 1, SQL_C_LONG, &count, sizeof(count), &cbCount);

            if (count == 0) {
                showInfo(L"Добавление пользователей...");
                vector<wstring> users = { L"Администратор", L"Иванов Иван", L"Петров Петр", L"Сидорова Анна" };

                for (const auto& user : users) {
                    wstring insertQuery = L"INSERT INTO Users (UserName) VALUES (?)";
                    Database::Statement insertStmt(db);

                    if (insertStmt.prepare(insertQuery)) {
                        SQLHSTMT hInsert = insertStmt.getHandle();
                        SQLWCHAR name[101];
                        wcsncpy_s(name, 101, user.c_str(), _TRUNCATE);
                        SQLLEN nameLen = SQL_NTS;

                        SQLBindParameter(hInsert, 1, SQL_PARAM_INPUT, SQL_C_WCHAR,
                            SQL_WVARCHAR, 100, 0, name, 0, &nameLen);
                        insertStmt.execute();
                    }
                }
                showSuccess(L"Пользователи добавлены");
            }
        }
    }
}

int main() {
    // Настройка консоли для работы с русским языком
    setlocale(LC_ALL, "Russian");
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    setColor(11);
    wcout << L"========================================\n";
    wcout << L"    Управление цифровыми активами\n";
    wcout << L"         Диагностическая версия\n";
    wcout << L"========================================\n\n";
    setColor(7);

    // Получаем список возможных серверов
    vector<wstring> servers = getPossibleServers();

    showInfo(L"Поиск доступных серверов SQL Server...\n");

    Database db;
    bool connected = false;
    wstring connectedServer;

    // Пробуем подключиться к каждому серверу
    for (const auto& server : servers) {
        if (testDatabaseConnection(db, server, L"ByteKeeperDB")) {
            connected = true;
            connectedServer = server;
            break;
        }
    }

    if (!connected) {
        showError(L"\nНе удалось подключиться ни к одному серверу!");
        showInfo(L"\nВозможные решения:");
        showInfo(L"1. Убедитесь, что SQL Server запущен (services.msc)");
        showInfo(L"2. Проверьте имя сервера в SQL Server Management Studio");
        showInfo(L"3. Включите TCP/IP протокол в SQL Server Configuration Manager");
        showInfo(L"4. Разрешите входящие подключения в брандмауэре Windows");
        showInfo(L"5. Попробуйте перезапустить службу SQL Server");

        wcout << L"\nНажмите Enter для выхода...";
        cin.get();
        return 1;
    }

    showSuccess(L"\nПодключение установлено к серверу: " + connectedServer);

    // Создаем таблицы, если их нет
    if (!createTables(db)) {
        showError(L"Не удалось создать таблицы");
        wcout << L"\nНажмите Enter для выхода...";
        cin.get();
        return 1;
    }

    // Добавляем начальные данные
    insertInitialData(db);

    setColor(10);
    wcout << L"\n========================================\n";
    wcout << L"    Система готова к работе!\n";
    wcout << L"========================================\n";
    setColor(7);

    wcout << L"\nНажмите Enter для выхода...";
    cin.get();

    return 0;
}