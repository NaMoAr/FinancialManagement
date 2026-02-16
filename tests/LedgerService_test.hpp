#ifndef LEDGER_SERVICE_TEST_HPP
#define LEDGER_SERVICE_TEST_HPP

#include "../header/LedgerService.hpp"

#include "gtest/gtest.h"

class InMemoryRepository : public AccountRepository {
public:
    std::vector<AccountRecord> ListAccounts() {
        return accounts;
    }

    bool GetAccount(int id, AccountRecord& out) {
        for (size_t i = 0; i < accounts.size(); ++i) {
            if (accounts[i].id == id) {
                out = accounts[i];
                return true;
            }
        }
        return false;
    }

    int CreateAccount(const AccountRecord& account) {
        AccountRecord next = account;
        next.id = static_cast<int>(accounts.size()) + 1;
        accounts.push_back(next);
        return next.id;
    }

    bool UpdateAccount(const AccountRecord& account) {
        for (size_t i = 0; i < accounts.size(); ++i) {
            if (accounts[i].id == account.id) {
                accounts[i] = account;
                return true;
            }
        }
        return false;
    }

private:
    std::vector<AccountRecord> accounts;
};

TEST(LedgerServiceTests, CreateAndAuthenticateAccount) {
    InMemoryRepository repository;
    LedgerService service(&repository, "/tmp/ledger_service_test.log");

    ServiceResult created = service.CreateAccount("checking", "pw", 200.0, 100.0);
    EXPECT_TRUE(created.ok);
    EXPECT_EQ(created.account.id, 1);

    ServiceResult authOk = service.Authenticate(1, "pw");
    EXPECT_TRUE(authOk.ok);

    ServiceResult authFail = service.Authenticate(1, "wrong");
    EXPECT_FALSE(authFail.ok);
}

TEST(LedgerServiceTests, DepositAndWithdrawRules) {
    InMemoryRepository repository;
    LedgerService service(&repository, "/tmp/ledger_service_test.log");

    ServiceResult created = service.CreateAccount("checking", "pw", 500.0, 300.0);
    ASSERT_TRUE(created.ok);

    ServiceResult deposit = service.Deposit(created.account.id, 100.0);
    EXPECT_TRUE(deposit.ok);
    EXPECT_DOUBLE_EQ(deposit.account.balance, 600.0);

    ServiceResult blockedWithdraw = service.Withdraw(created.account.id, 350.0, false);
    EXPECT_FALSE(blockedWithdraw.ok);

    ServiceResult forcedWithdraw = service.Withdraw(created.account.id, 350.0, true);
    EXPECT_TRUE(forcedWithdraw.ok);
    EXPECT_DOUBLE_EQ(forcedWithdraw.account.balance, 250.0);
}

#endif
