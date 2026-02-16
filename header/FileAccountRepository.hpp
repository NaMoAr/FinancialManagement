#ifndef FILE_ACCOUNT_REPOSITORY_HPP
#define FILE_ACCOUNT_REPOSITORY_HPP

#include <string>
#include <vector>
#include "AccountRepository.hpp"

class FileAccountRepository : public AccountRepository {
public:
    explicit FileAccountRepository(const std::string& csvPath);

    std::vector<AccountRecord> ListAccounts();
    bool GetAccount(int id, AccountRecord& out);
    int CreateAccount(const AccountRecord& account);
    bool UpdateAccount(const AccountRecord& account);

private:
    std::string csvPath_;

    std::vector<AccountRecord> LoadAll();
    bool SaveAll(const std::vector<AccountRecord>& accounts);
};

#endif
