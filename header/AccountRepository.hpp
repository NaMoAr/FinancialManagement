#ifndef ACCOUNT_REPOSITORY_HPP
#define ACCOUNT_REPOSITORY_HPP

#include <vector>
#include "LedgerModels.hpp"

class AccountRepository {
public:
    virtual ~AccountRepository() {}
    virtual std::vector<AccountRecord> ListAccounts() = 0;
    virtual bool GetAccount(int id, AccountRecord& out) = 0;
    virtual int CreateAccount(const AccountRecord& account) = 0;
    virtual bool UpdateAccount(const AccountRecord& account) = 0;
};

#endif
