#pragma once
#include "../repo/MySQLRepository.h"
#include <string>
#include <memory>

class TransactionService {
    std::shared_ptr<MySQLRepository> repo;
public:
    TransactionService(std::shared_ptr<MySQLRepository> r) : repo(r) {}

    bool transfer(int fromId, int toId, long long amountPaise, std::string &err) {
        return repo->transferAtomic(fromId, toId, amountPaise, err);
    }
};
