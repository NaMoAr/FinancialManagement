#ifndef LEDGER_SERVICE_HPP
#define LEDGER_SERVICE_HPP

#include <string>
#include "AccountRepository.hpp"

struct ServiceResult {
    bool ok = false;
    std::string message;
    AccountRecord account;
};

class LedgerService {
public:
    LedgerService(AccountRepository* repository, const std::string& transactionLogPath);

    ServiceResult CreateAccount(const std::string& type, const std::string& password, double initialBalance, double monthlyHomeRent);
    ServiceResult Authenticate(int id, const std::string& password);
    ServiceResult GetAccount(int id);
    ServiceResult Deposit(int id, double amount);
    ServiceResult Withdraw(int id, double amount, bool forceCheckingOverride);

private:
    AccountRepository* repository_;
    std::string transactionLogPath_;

    void AppendTransaction(const std::string& eventLine);
};

#endif
