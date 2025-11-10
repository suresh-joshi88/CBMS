#pragma once
#include "Account.h"

class CurrentAccount : public Account {
public:
    CurrentAccount(int id, int owner, Money bal = Money()) : Account(id, owner, bal) {}
    double interestRate() const override { return 0.0; }
};
