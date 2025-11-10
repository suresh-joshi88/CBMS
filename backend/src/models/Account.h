#pragma once
#include "Money.h"
#include <memory>

class Account {
protected:
    int accountId;
    int ownerId;
    Money balance;
public:
    Account(int accId=0, int owner=0, Money bal = Money()) : accountId(accId), ownerId(owner), balance(bal) {}
    virtual ~Account() = default;

    virtual void deposit(const Money& amt) {
        balance += amt;
    }
    virtual void withdraw(const Money& amt) {
        if (balance < amt) throw std::runtime_error("Insufficient funds");
        balance -= amt;
    }
    Money getBalance() const { return balance; }
    int getId() const { return accountId; }
    int getOwner() const { return ownerId; }
    virtual double interestRate() const = 0;
};
using AccountPtr = std::shared_ptr<Account>;
