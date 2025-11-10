#pragma once
#include ""Money.h""
#include <string>
#include <chrono>

class Transaction {
public:
    long long txnId;
    int fromAccount;
    int toAccount;
    Money amount;
    std::string txnType;
    std::string status;
    std::chrono::system_clock::time_point ts;

    Transaction(long long id=0,int f=0,int t=0,Money a=Money(), std::string type="""") :
       txnId(id), fromAccount(f), toAccount(t), amount(a), txnType(std::move(type)), status(""PENDING""), ts(std::chrono::system_clock::now()) {}
};
