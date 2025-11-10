<#
  create_backend.ps1
  Creates backend folder and core C++ files for CBMS in-memory demo,
  then runs CMake configure and build (Release).
  Usage:
    1. Open PowerShell
    2. cd C:\Users\lenovo\Desktop\OOPSproject\CBMS
    3. .\create_backend.ps1
#>

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

# Root of project (current folder)
$Root = Get-Location
Write-Host "Project root: $Root"

# Backend folder path
$backend = Join-Path $Root "backend"
$src = Join-Path $backend "src"
$models = Join-Path $src "models"
$exceptions = Join-Path $src "exceptions"
$repo = Join-Path $src "repo"
$service = Join-Path $src "service"

# Create folders
$folders = @($backend, $src, $models, $exceptions, $repo, $service)
foreach ($f in $folders) {
    if (-not (Test-Path $f)) {
        New-Item -ItemType Directory -Path $f | Out-Null
        Write-Host "Created folder: $f"
    } else {
        Write-Host "Folder exists: $f"
    }
}

function Write-File($path, $content) {
    if (-not (Test-Path $path)) {
        $content | Out-File -FilePath $path -Encoding UTF8
        Write-Host "Created file: $path"
    } else {
        Write-Host "Skipped (exists): $path"
    }
}

# --- CMakeLists.txt ---
$cmake = @'
cmake_minimum_required(VERSION 3.15)
project(cbms_backend VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Add executable
file(GLOB_RECURSE SRC_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

add_executable(cbms
    ${SRC_FILES}
)

target_include_directories(cbms PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
'@

Write-File (Join-Path $backend "CMakeLists.txt") $cmake

# --- Money.h ---
$money = @"
#pragma once
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cmath>

class Money {
private:
    long long paise; // store smallest unit (paise/cents)
public:
    Money(long long paise_ = 0) : paise(paise_) {}
    static Money fromRupees(long long rupees, int paisePart = 0) {
        long long p = rupees * 100 + (paisePart >=0 ? paisePart : 0);
        return Money(p);
    }
    long long toPaise() const { return paise; }
    long long rupees() const { return paise / 100; }
    int fraction() const { return static_cast<int>(std::llabs(paise % 100)); }

    Money operator+(const Money& o) const { return Money(paise + o.paise); }
    Money operator-(const Money& o) const { return Money(paise - o.paise); }
    Money& operator+=(const Money& o) { paise += o.paise; return *this; }
    Money& operator-=(const Money& o) { paise -= o.paise; return *this; }

    bool operator==(const Money& o) const { return paise == o.paise; }
    bool operator<(const Money& o) const { return paise < o.paise; }
    bool operator>(const Money& o) const { return paise > o.paise; }

    std::string toString() const {
        std::ostringstream oss;
        long long absPaise = std::llabs(paise);
        oss << (paise < 0 ? "-" : "") << (absPaise / 100) << "." << std::setw(2) << std::setfill('0') << (absPaise % 100);
        return oss.str();
    }
    friend std::ostream& operator<<(std::ostream& os, const Money& m) { os << m.toString(); return os; }
};
"@
Write-File (Join-Path $models "Money.h") $money

# --- User.h ---
$user = @"
#pragma once
#include <string>

class User {
private:
    int userId;
    std::string name;
    std::string email;
    std::string passwordHash;
public:
    User(int id=0, std::string nm=\"\", std::string em=\"\", std::string pw=\"\") :
        userId(id), name(std::move(nm)), email(std::move(em)), passwordHash(std::move(pw)) {}
    int getId() const { return userId; }
    void setId(int id) { userId = id; }
    std::string getName() const { return name; }
    std::string getEmail() const { return email; }
};
"@
Write-File (Join-Path $models "User.h") $user

# --- BankingExceptions.h ---
$exceptionsText = @"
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
"@
Write-File (Join-Path $exceptions "BankingExceptions.h") $exceptionsText

# --- Account.h ---
$account = @"
#pragma once
#include ""Money.h""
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
        if (balance < amt) throw std::runtime_error(""Insufficient funds"");
        balance -= amt;
    }
    Money getBalance() const { return balance; }
    int getId() const { return accountId; }
    int getOwner() const { return ownerId; }
    virtual double interestRate() const = 0;
};
using AccountPtr = std::shared_ptr<Account>;
"@
Write-File (Join-Path $models "Account.h") $account

# --- SavingsAccount.h ---
$savings = @"
#pragma once
#include ""Account.h""

class SavingsAccount : public Account {
    double rate;
public:
    SavingsAccount(int id, int owner, Money bal = Money(), double r = 0.03) : Account(id, owner, bal), rate(r) {}
    double interestRate() const override { return rate; }
};
"@
Write-File (Join-Path $models "SavingsAccount.h") $savings

# --- CurrentAccount.h ---
$current = @"
#pragma once
#include ""Account.h""

class CurrentAccount : public Account {
public:
    CurrentAccount(int id, int owner, Money bal = Money()) : Account(id, owner, bal) {}
    double interestRate() const override { return 0.0; }
};
"@
Write-File (Join-Path $models "CurrentAccount.h") $current

# --- Transaction.h ---
$txn = @"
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
"@
Write-File (Join-Path $models "Transaction.h") $txn

# --- Repository.h ---
$repo = @"
#pragma once
#include <optional>
#include <vector>

template<typename T>
class Repository {
public:
    virtual ~Repository() = default;
    virtual void save(const T& obj) = 0;
    virtual std::optional<T> findById(int id) = 0;
    virtual std::vector<T> findAll() = 0;
};
"@
Write-File (Join-Path $repo "Repository.h") $repo

# --- InMemoryRepository.h (specialized for AccountPtr) ---
$inmem = @"
#pragma once
#include ""Repository.h""
#include <unordered_map>
#include <mutex>
#include <memory>

template<typename T>
class InMemoryRepository; // forward

template<>
class InMemoryRepository<std::shared_ptr<class Account>> : public Repository<std::shared_ptr<Account>> {
private:
    std::unordered_map<int, std::shared_ptr<Account>> store;
    std::mutex m;
public:
    void save(const std::shared_ptr<Account>& acc) override {
        std::lock_guard<std::mutex> g(m);
        store[acc->getId()] = acc;
    }
    std::optional<std::shared_ptr<Account>> findById(int id) override {
        std::lock_guard<std::mutex> g(m);
        auto it = store.find(id);
        if (it == store.end()) return std::nullopt;
        return it->second;
    }
    std::vector<std::shared_ptr<Account>> findAll() override {
        std::lock_guard<std::mutex> g(m);
        std::vector<std::shared_ptr<Account>> out;
        out.reserve(store.size());
        for (auto &p : store) out.push_back(p.second);
        return out;
    }
};
"@
Write-File (Join-Path $repo "InMemoryRepository.h") $inmem

# --- AccountService.h ---
$acctsvc = @"
#pragma once
#include ""../repo/InMemoryRepository.h""
#include ""../models/Account.h""
#include ""../exceptions/BankingExceptions.h""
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
        if (!accOpt) throw InvalidAccountException(""Account not found"");
        auto acc = *accOpt;
        auto m = getMutexFor(accountId);
        std::lock_guard<std::mutex> g(*m);
        acc->deposit(amt);
        repo.save(acc);
    }

    void withdraw(int accountId, const Money& amt) {
        auto accOpt = repo.findById(accountId);
        if (!accOpt) throw InvalidAccountException(""Account not found"");
        auto acc = *accOpt;
        auto m = getMutexFor(accountId);
        std::lock_guard<std::mutex> g(*m);
        if (acc->getBalance() < amt) throw InsufficientFundsException(""Insufficient funds"");
        acc->withdraw(amt);
        repo.save(acc);
    }

    void transfer(int fromId, int toId, const Money& amt) {
        if (fromId == toId) throw BankingException(""Cannot transfer to same account"");
        int a = std::min(fromId,toId);
        int b = std::max(fromId,toId);
        auto mtxA = getMutexFor(a);
        auto mtxB = getMutexFor(b);
        std::scoped_lock lock(*mtxA, *mtxB);
        auto fromOpt = repo.findById(fromId);
        auto toOpt   = repo.findById(toId);
        if (!fromOpt || !toOpt) throw InvalidAccountException(""Account not found for transfer"");
        auto fromAcc = *fromOpt;
        auto toAcc = *toOpt;
        if (fromAcc->getBalance() < amt) throw InsufficientFundsException(""Insufficient funds for transfer"");
        fromAcc->withdraw(amt);
        toAcc->deposit(amt);
        repo.save(fromAcc);
        repo.save(toAcc);
    }
};
"@
Write-File (Join-Path $service "AccountService.h") $acctsvc

# --- main.cpp ---
$main = @"
#include <iostream>
#include <thread>
#include <vector>
#include ""models/Money.h""
#include ""models/SavingsAccount.h""
#include ""models/CurrentAccount.h""
#include ""repo/InMemoryRepository.h""
#include ""service/AccountService.h""

int main() {
    using namespace std::chrono_literals;
    InMemoryRepository<std::shared_ptr<Account>> repo;
    auto a1 = std::make_shared<SavingsAccount>(1, 101, Money::fromRupees(1000));
    auto a2 = std::make_shared<SavingsAccount>(2, 102, Money::fromRupees(1000));
    repo.save(a1);
    repo.save(a2);

    AccountService svc(repo);

    const int N = 200;
    std::vector<std::thread> threads;
    for (int i=0;i<N;i++) {
        if (i % 2 == 0) {
            threads.emplace_back([&svc](){
                try { svc.transfer(1,2, Money::fromRupees(1)); }
                catch (const std::exception &e) { std::cerr << ""err: "" << e.what() << std::endl; }
            });
        } else {
            threads.emplace_back([&svc](){
                try { svc.transfer(2,1, Money::fromRupees(1)); }
                catch (const std::exception &e) { std::cerr << ""err: "" << e.what() << std::endl; }
            });
        }
    }
    for (auto &t: threads) t.join();

    auto f1 = repo.findById(1);
    auto f2 = repo.findById(2);
    std::cout << ""Final balances:\n"";
    if (f1) std::cout << ""A1: "" << (*f1)->getBalance() << std::endl;
    if (f2) std::cout << ""A2: "" << (*f2)->getBalance() << std::endl;
    return 0;
}
"@
Write-File (Join-Path $src "main.cpp") $main

# --- Run CMake configure and build ---
Push-Location $backend
try {
    Write-Host "Configuring CMake..."
    & cmake -S . -B build -A x64
    Write-Host "Building project (Release)..."
    & cmake --build build --config Release
    Write-Host "Build finished."
} catch {
    Write-Host "Build failed: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "You can build manually: cmake -S . -B build -A x64 ; cmake --build build --config Release"
}
Pop-Location

Write-Host "Done. Try running: .\backend\build\Release\cbms.exe" -ForegroundColor Green
