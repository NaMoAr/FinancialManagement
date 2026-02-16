#include "../header/FileAccountRepository.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {

std::vector<std::string> SplitCsvLine(const std::string& line) {
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string cell;
    while (std::getline(ss, cell, ',')) {
        out.push_back(cell);
    }
    return out;
}

} // namespace

FileAccountRepository::FileAccountRepository(const std::string& csvPath)
    : csvPath_(csvPath) {}

std::vector<AccountRecord> FileAccountRepository::ListAccounts() {
    return LoadAll();
}

bool FileAccountRepository::GetAccount(int id, AccountRecord& out) {
    std::vector<AccountRecord> accounts = LoadAll();
    for (size_t i = 0; i < accounts.size(); ++i) {
        if (accounts[i].id == id) {
            out = accounts[i];
            return true;
        }
    }
    return false;
}

int FileAccountRepository::CreateAccount(const AccountRecord& account) {
    std::vector<AccountRecord> accounts = LoadAll();

    int nextId = 1;
    for (size_t i = 0; i < accounts.size(); ++i) {
        if (accounts[i].id >= nextId) {
            nextId = accounts[i].id + 1;
        }
    }

    AccountRecord next = account;
    next.id = nextId;
    accounts.push_back(next);

    if (!SaveAll(accounts)) {
        return 0;
    }
    return nextId;
}

bool FileAccountRepository::UpdateAccount(const AccountRecord& account) {
    std::vector<AccountRecord> accounts = LoadAll();
    bool found = false;
    for (size_t i = 0; i < accounts.size(); ++i) {
        if (accounts[i].id == account.id) {
            accounts[i] = account;
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }

    return SaveAll(accounts);
}

std::vector<AccountRecord> FileAccountRepository::LoadAll() {
    std::ifstream file(csvPath_.c_str());
    if (!file.is_open()) {
        return std::vector<AccountRecord>();
    }

    std::vector<AccountRecord> accounts;
    std::string line;

    if (!std::getline(file, line)) {
        return accounts;
    }

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }
        std::vector<std::string> cells = SplitCsvLine(line);
        if (cells.size() < 7) {
            continue;
        }

        AccountRecord record;
        record.id = std::atoi(cells[0].c_str());
        record.type = cells[1];
        record.password = cells[2];
        record.balance = std::atof(cells[3].c_str());
        record.monthlyHomeRent = std::atof(cells[4].c_str());
        record.stockNum = std::atoi(cells[5].c_str());
        record.stockPrice = std::atof(cells[6].c_str());

        if (record.id > 0 && (record.type == "checking" || record.type == "savings")) {
            accounts.push_back(record);
        }
    }

    return accounts;
}

bool FileAccountRepository::SaveAll(const std::vector<AccountRecord>& accounts) {
    std::ofstream file(csvPath_.c_str(), std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file << "id,type,password,balance,monthly_home_rent,stock_num,stock_price\n";
    for (size_t i = 0; i < accounts.size(); ++i) {
        const AccountRecord& a = accounts[i];
        file << a.id << ","
             << a.type << ","
             << a.password << ","
             << a.balance << ","
             << a.monthlyHomeRent << ","
             << a.stockNum << ","
             << a.stockPrice << "\n";
    }

    return true;
}
