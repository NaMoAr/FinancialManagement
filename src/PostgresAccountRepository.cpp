#include "../header/PostgresAccountRepository.hpp"

#include <cstdlib>

#include <libpq-fe.h>

namespace {

AccountRecord RowToAccount(PGresult* res, int row) {
    AccountRecord account;
    account.id = std::atoi(PQgetvalue(res, row, 0));
    account.type = PQgetvalue(res, row, 1);
    account.password = PQgetvalue(res, row, 2);
    account.balance = std::atof(PQgetvalue(res, row, 3));
    account.monthlyHomeRent = std::atof(PQgetvalue(res, row, 4));
    account.stockNum = std::atoi(PQgetvalue(res, row, 5));
    account.stockPrice = std::atof(PQgetvalue(res, row, 6));
    return account;
}

} // namespace

PostgresAccountRepository::PostgresAccountRepository(const std::string& connectionString)
    : connectionString_(connectionString) {
    EnsureSchema();
}

std::vector<AccountRecord> PostgresAccountRepository::ListAccounts() {
    std::vector<AccountRecord> out;

    PGconn* conn = PQconnectdb(connectionString_.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        PQfinish(conn);
        return out;
    }

    PGresult* res = PQexec(conn, "SELECT id, type, password, balance, monthly_home_rent, stock_num, stock_price FROM accounts ORDER BY id;");
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        PQclear(res);
        PQfinish(conn);
        return out;
    }

    int rows = PQntuples(res);
    for (int i = 0; i < rows; ++i) {
        out.push_back(RowToAccount(res, i));
    }

    PQclear(res);
    PQfinish(conn);
    return out;
}

bool PostgresAccountRepository::GetAccount(int id, AccountRecord& out) {
    PGconn* conn = PQconnectdb(connectionString_.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        PQfinish(conn);
        return false;
    }

    const std::string idParam = std::to_string(id);
    const char* values[1] = {idParam.c_str()};

    PGresult* res = PQexecParams(
        conn,
        "SELECT id, type, password, balance, monthly_home_rent, stock_num, stock_price FROM accounts WHERE id=$1;",
        1,
        0,
        values,
        0,
        0,
        0
    );

    if (PQresultStatus(res) != PGRES_TUPLES_OK || PQntuples(res) == 0) {
        PQclear(res);
        PQfinish(conn);
        return false;
    }

    out = RowToAccount(res, 0);
    PQclear(res);
    PQfinish(conn);
    return true;
}

int PostgresAccountRepository::CreateAccount(const AccountRecord& account) {
    PGconn* conn = PQconnectdb(connectionString_.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        PQfinish(conn);
        return 0;
    }

    const std::string balance = std::to_string(account.balance);
    const std::string monthlyHomeRent = std::to_string(account.monthlyHomeRent);
    const std::string stockNum = std::to_string(account.stockNum);
    const std::string stockPrice = std::to_string(account.stockPrice);

    const char* values[6] = {
        account.type.c_str(),
        account.password.c_str(),
        balance.c_str(),
        monthlyHomeRent.c_str(),
        stockNum.c_str(),
        stockPrice.c_str()
    };

    PGresult* res = PQexecParams(
        conn,
        "INSERT INTO accounts(type, password, balance, monthly_home_rent, stock_num, stock_price) VALUES($1,$2,$3,$4,$5,$6) RETURNING id;",
        6,
        0,
        values,
        0,
        0,
        0
    );

    if (PQresultStatus(res) != PGRES_TUPLES_OK || PQntuples(res) == 0) {
        PQclear(res);
        PQfinish(conn);
        return 0;
    }

    int id = std::atoi(PQgetvalue(res, 0, 0));
    PQclear(res);
    PQfinish(conn);
    return id;
}

bool PostgresAccountRepository::UpdateAccount(const AccountRecord& account) {
    PGconn* conn = PQconnectdb(connectionString_.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        PQfinish(conn);
        return false;
    }

    const std::string id = std::to_string(account.id);
    const std::string balance = std::to_string(account.balance);
    const std::string monthlyHomeRent = std::to_string(account.monthlyHomeRent);
    const std::string stockNum = std::to_string(account.stockNum);
    const std::string stockPrice = std::to_string(account.stockPrice);

    const char* values[7] = {
        account.type.c_str(),
        account.password.c_str(),
        balance.c_str(),
        monthlyHomeRent.c_str(),
        stockNum.c_str(),
        stockPrice.c_str(),
        id.c_str()
    };

    PGresult* res = PQexecParams(
        conn,
        "UPDATE accounts SET type=$1, password=$2, balance=$3, monthly_home_rent=$4, stock_num=$5, stock_price=$6 WHERE id=$7;",
        7,
        0,
        values,
        0,
        0,
        0
    );

    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        PQclear(res);
        PQfinish(conn);
        return false;
    }

    int updatedRows = std::atoi(PQcmdTuples(res));
    PQclear(res);
    PQfinish(conn);
    return updatedRows == 1;
}

bool PostgresAccountRepository::EnsureSchema() {
    PGconn* conn = PQconnectdb(connectionString_.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        PQfinish(conn);
        return false;
    }

    PGresult* res = PQexec(
        conn,
        "CREATE TABLE IF NOT EXISTS accounts ("
        "id SERIAL PRIMARY KEY,"
        "type TEXT NOT NULL CHECK (type IN ('checking','savings')),"
        "password TEXT NOT NULL,"
        "balance DOUBLE PRECISION NOT NULL DEFAULT 0,"
        "monthly_home_rent DOUBLE PRECISION NOT NULL DEFAULT 0,"
        "stock_num INTEGER NOT NULL DEFAULT 0,"
        "stock_price DOUBLE PRECISION NOT NULL DEFAULT 0"
        ");"
    );

    bool ok = PQresultStatus(res) == PGRES_COMMAND_OK;
    PQclear(res);
    PQfinish(conn);
    return ok;
}
