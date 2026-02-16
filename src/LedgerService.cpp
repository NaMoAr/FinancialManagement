#include "../header/LedgerService.hpp"

#include <ctime>
#include <fstream>
#include <sstream>

LedgerService::LedgerService(AccountRepository* repository, const std::string& transactionLogPath)
    : repository_(repository), transactionLogPath_(transactionLogPath) {}

ServiceResult LedgerService::CreateAccount(const std::string& type, const std::string& password, double initialBalance, double monthlyHomeRent) {
    ServiceResult result;
    if (type != "checking" && type != "savings") {
        result.message = "account type must be checking or savings";
        return result;
    }
    if (password.empty()) {
        result.message = "password is required";
        return result;
    }
    if (initialBalance < 0.0) {
        result.message = "initial balance must be >= 0";
        return result;
    }

    AccountRecord account;
    account.type = type;
    account.password = password;
    account.balance = initialBalance;
    account.monthlyHomeRent = (type == "checking") ? monthlyHomeRent : 0.0;

    int id = repository_->CreateAccount(account);
    if (id <= 0) {
        result.message = "failed to persist account";
        return result;
    }

    account.id = id;
    result.ok = true;
    result.message = "account created";
    result.account = account;

    std::stringstream event;
    event << "ACCOUNT_CREATED id=" << id << " type=" << type << " balance=" << initialBalance;
    AppendTransaction(event.str());

    return result;
}

ServiceResult LedgerService::Authenticate(int id, const std::string& password) {
    ServiceResult result;
    AccountRecord account;
    if (!repository_->GetAccount(id, account)) {
        result.message = "account not found";
        return result;
    }
    if (account.password != password) {
        result.message = "invalid credentials";
        return result;
    }

    result.ok = true;
    result.message = "authenticated";
    result.account = account;
    return result;
}

ServiceResult LedgerService::GetAccount(int id) {
    ServiceResult result;
    AccountRecord account;
    if (!repository_->GetAccount(id, account)) {
        result.message = "account not found";
        return result;
    }

    result.ok = true;
    result.message = "ok";
    result.account = account;
    return result;
}

ServiceResult LedgerService::Deposit(int id, double amount) {
    ServiceResult result;
    if (amount <= 0.0) {
        result.message = "amount must be > 0";
        return result;
    }

    AccountRecord account;
    if (!repository_->GetAccount(id, account)) {
        result.message = "account not found";
        return result;
    }

    account.balance += amount;
    if (!repository_->UpdateAccount(account)) {
        result.message = "failed to persist deposit";
        return result;
    }

    result.ok = true;
    result.message = "deposit applied";
    result.account = account;

    std::stringstream event;
    event << "DEPOSIT id=" << id << " amount=" << amount << " new_balance=" << account.balance;
    AppendTransaction(event.str());
    return result;
}

ServiceResult LedgerService::Withdraw(int id, double amount, bool forceCheckingOverride) {
    ServiceResult result;
    if (amount <= 0.0) {
        result.message = "amount must be > 0";
        return result;
    }

    AccountRecord account;
    if (!repository_->GetAccount(id, account)) {
        result.message = "account not found";
        return result;
    }

    if (amount > account.balance) {
        result.message = "insufficient funds";
        return result;
    }

    double nextBalance = account.balance - amount;
    if (account.type == "checking" && nextBalance < account.monthlyHomeRent && !forceCheckingOverride) {
        result.message = "withdrawal requires force flag because balance falls below monthly home rent";
        return result;
    }

    account.balance = nextBalance;
    if (!repository_->UpdateAccount(account)) {
        result.message = "failed to persist withdrawal";
        return result;
    }

    result.ok = true;
    result.message = "withdrawal applied";
    result.account = account;

    std::stringstream event;
    event << "WITHDRAW id=" << id << " amount=" << amount << " new_balance=" << account.balance;
    AppendTransaction(event.str());

    return result;
}

void LedgerService::AppendTransaction(const std::string& eventLine) {
    std::ofstream out(transactionLogPath_.c_str(), std::ios::app);
    if (!out.is_open()) {
        return;
    }

    std::time_t now = std::time(0);
    out << now << " " << eventLine << "\n";
}
