#ifndef POSTGRES_ACCOUNT_REPOSITORY_HPP
#define POSTGRES_ACCOUNT_REPOSITORY_HPP

#include <string>
#include <vector>

#include "AccountRepository.hpp"

class PostgresAccountRepository : public AccountRepository {
public:
    explicit PostgresAccountRepository(const std::string& connectionString);

    std::vector<AccountRecord> ListAccounts();
    bool GetAccount(int id, AccountRecord& out);
    int CreateAccount(const AccountRecord& account);
    bool UpdateAccount(const AccountRecord& account);

private:
    std::string connectionString_;

    bool EnsureSchema();
};

#endif
