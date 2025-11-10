#pragma once
#include "../repo/InMemoryRepository.h"
#include "../models/Account.h"
#include "../exceptions/BankingExceptions.h"
#include <unordered_map>
#include <memory>
#include <mutex>
#include <algorithm>

class AccountService {
private:
    InMemoryRepository<std::shared_ptr<Account>>& repo;
    std::unordered_map<int, std::shared_ptr<std::mutex>> locks;
    std::mutex locksMapMutex;

    std::shared_ptr<std::mutex> getMutexFor(int accountId) {
        std::lock_guard<std::mutex> g(locksMapMutex);
        auto it = locks.find(accountId);
        if (it != locks.end()) return it->second;
        auto mtx = std::make_shared<std::mutex>();
        locks[accountId] = mtx;
        return mtx;
    }

public:
    AccountService(InMemoryRepository<std::shared_ptr<Account>>& r) : repo(r) {}

    void deposit(int accountId, const Money& amt) {
        auto accOpt = repo.findById(accountId);
        if (!accOpt) throw InvalidAccountException("Account not found");
        auto acc = *accOpt;
        auto m = getMutexFor(accountId);
        std::lock_guard<std::mutex> g(*m);
        acc->deposit(amt);
        repo.save(acc);
    }

    void withdraw(int accountId, const Money& amt) {
        auto accOpt = repo.findById(accountId);
        if (!accOpt) throw InvalidAccountException("Account not found");
        auto acc = *accOpt;
        auto m = getMutexFor(accountId);
        std::lock_guard<std::mutex> g(*m);
        if (acc->getBalance() < amt) throw InsufficientFundsException("Insufficient funds");
        acc->withdraw(amt);
        repo.save(acc);
    }

    void transfer(int fromId, int toId, const Money& amt) {
        if (fromId == toId) throw BankingException("Cannot transfer to same account");
        int a = std::min(fromId,toId);
        int b = std::max(fromId,toId);
        auto mtxA = getMutexFor(a);
        auto mtxB = getMutexFor(b);
        std::scoped_lock lock(*mtxA, *mtxB);
        auto fromOpt = repo.findById(fromId);
        auto toOpt   = repo.findById(toId);
        if (!fromOpt || !toOpt) throw InvalidAccountException("Account not found for transfer");
        auto fromAcc = *fromOpt;
        auto toAcc = *toOpt;
        if (fromAcc->getBalance() < amt) throw InsufficientFundsException("Insufficient funds for transfer");
        fromAcc->withdraw(amt);
        toAcc->deposit(amt);
        repo.save(fromAcc);
        repo.save(toAcc);
    }
};
