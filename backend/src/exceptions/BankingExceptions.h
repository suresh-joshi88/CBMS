#pragma once
#include <stdexcept>

class BankingException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class InsufficientFundsException : public BankingException {
public:
    InsufficientFundsException(const std::string &m) : BankingException(m) {}
};

class InvalidAccountException : public BankingException {
public:
    InvalidAccountException(const std::string &m) : BankingException(m) {}
};
