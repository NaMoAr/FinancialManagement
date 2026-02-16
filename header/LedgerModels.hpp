#ifndef LEDGER_MODELS_HPP
#define LEDGER_MODELS_HPP

#include <string>

struct AccountRecord {
    int id = 0;
    std::string type; // checking | savings
    std::string password;
    double balance = 0.0;
    double monthlyHomeRent = 0.0;
    int stockNum = 0;
    double stockPrice = 0.0;
};

#endif
