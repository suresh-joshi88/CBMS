#pragma once
#include "Account.h"

class SavingsAccount : public Account {
    double rate;
public:
    SavingsAccount(int id, int owner, Money bal = Money(), double r = 0.03) : Account(id, owner, bal), rate(r) {}
    double interestRate() const override { return rate; }
};
