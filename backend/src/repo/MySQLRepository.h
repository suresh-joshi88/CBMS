#pragma once

// MySQLRepository.h - safe header-only repository (no debug prints)
// Requires: mysql-connector-cpp (X DevAPI) installed via vcpkg

#include <mysqlx/xdevapi.h>
#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <stdexcept>

struct AccountDTO {
    int id{0};
    int user_id{0};
    std::string type;
    long long balance_paise{0};
    double interest_rate{0.0};
    std::optional<std::string> opened_at;
};

struct TransactionDTO {
    long long id{0};
    std::optional<int> from_account;
    std::optional<int> to_account;
    long long amount_paise{0};
    std::string txn_type;
    std::string status;
    std::optional<std::string> created_at;
};

class MySQLRepository {
public:
    MySQLRepository(std::string host,
                    unsigned port,
                    std::string user,
                    std::string pass,
                    std::string schema)
        : host_(std::move(host)),
          port_(port),
          user_(std::move(user)),
          pass_(std::move(pass)),
          schema_(std::move(schema)) {}

    // Fetch all accounts (safe iterator pattern)
    std::vector<AccountDTO> findAllAccounts() const {
        auto sess = makeSession_();
        sess.sql("USE " + schema_).execute();

        auto result = sess.sql(
            "SELECT id, user_id, type, balance_paise, interest_rate, opened_at FROM accounts"
        ).execute();

        std::vector<AccountDTO> out;
        for (auto row : result) {
            AccountDTO a;
            a.id = row[0].isNull() ? 0 : row[0].get<int>();
            a.user_id = row[1].isNull() ? 0 : row[1].get<int>();
            a.type = row[2].isNull() ? std::string() : row[2].get<std::string>();
            a.balance_paise = row[3].isNull() ? 0LL : row[3].get<long long>();
            a.interest_rate = row[4].isNull() ? 0.0 : row[4].get<double>();
            if (!row[5].isNull()) a.opened_at = row[5].get<std::string>();
            out.push_back(std::move(a));
        }
        return out;
    }

    // Fetch recent transactions (safe iterator pattern)
    std::vector<TransactionDTO> findAllTransactions(int limit = 100) const {
        if (limit <= 0) limit = 100;
        auto sess = makeSession_();
        sess.sql("USE " + schema_).execute();

        auto result = sess.sql(
            "SELECT id, from_account, to_account, amount_paise, txn_type, status, created_at "
            "FROM transactions ORDER BY created_at DESC LIMIT ?"
        ).bind(limit).execute();

        std::vector<TransactionDTO> out;
        for (auto row : result) {
            TransactionDTO t;
            t.id = row[0].isNull() ? 0LL : row[0].get<long long>();
            if (!row[1].isNull()) t.from_account = row[1].get<int>();
            if (!row[2].isNull()) t.to_account = row[2].get<int>();
            t.amount_paise = row[3].isNull() ? 0LL : row[3].get<long long>();
            t.txn_type = row[4].isNull() ? std::string() : row[4].get<std::string>();
            t.status = row[5].isNull() ? std::string() : row[5].get<std::string>();
            if (!row[6].isNull()) t.created_at = row[6].get<std::string>();
            out.push_back(std::move(t));
        }
        return out;
    }

    // Atomic transfer: safe, iterator-checked implementation
    // Returns true on success; on failure sets 'err' and returns false.
    // Atomic transfer implemented with conditional UPDATEs (no SELECT ... FOR UPDATE)
bool transferAtomic(int fromId, int toId, long long amountPaise, std::string& err) const {
    err.clear();
    if (fromId == toId) {
        err = "source and destination accounts must differ";
        return false;
    }
    if (amountPaise <= 0) {
        err = "amount must be > 0";
        return false;
    }

    try {
        auto sess = makeSession_();
        sess.sql("USE " + schema_).execute();
        sess.sql("START TRANSACTION").execute();

        // 1) Try to debit the 'from' account only if it has enough balance.
        //    The WHERE clause guarantees we only succeed if balance >= amount.
        {
            mysqlx::SqlResult debitRes = sess.sql(
                "UPDATE accounts SET balance_paise = balance_paise - ? WHERE id = ? AND balance_paise >= ?"
            ).bind(amountPaise).bind(fromId).bind(amountPaise).execute();

            long long affected = debitRes.getAffectedItemsCount();
            if (affected != 1) {
                sess.sql("ROLLBACK").execute();
                err = "insufficient funds or source account not found";
                return false;
            }
        }

        // 2) Credit the 'to' account
        {
            mysqlx::SqlResult creditRes = sess.sql(
                "UPDATE accounts SET balance_paise = balance_paise + ? WHERE id = ?"
            ).bind(amountPaise).bind(toId).execute();

            long long affected = creditRes.getAffectedItemsCount();
            if (affected != 1) {
                // credit failed (destination missing) -> revert debit and rollback
                sess.sql("ROLLBACK").execute();
                err = "destination account not found";
                return false;
            }
        }

        // 3) Insert transaction record
        sess.sql(
            "INSERT INTO transactions (from_account, to_account, amount_paise, txn_type, status) "
            "VALUES (?, ?, ?, 'TRANSFER', 'COMPLETED')"
        ).bind(fromId).bind(toId).bind(amountPaise).execute();

        // 4) Commit
        sess.sql("COMMIT").execute();
        return true;
    } catch (const mysqlx::Error &e) {
        // best-effort rollback
        try {
            auto s = makeSession_();
            s.sql("USE " + schema_).execute();
            s.sql("ROLLBACK").execute();
        } catch (...) {}
        err = std::string("mysqlx error: ") + e.what();
        return false;
    } catch (const std::exception &e) {
        try {
            auto s = makeSession_();
            s.sql("USE " + schema_).execute();
            s.sql("ROLLBACK").execute();
        } catch (...) {}
        err = e.what();
        return false;
    }
}
// deposit: add amountPaise to account id
bool deposit(int accountId, long long amountPaise, std::string &err) const {
    if (amountPaise <= 0) { err = "amount must be > 0"; return false; }
    try {
        auto sess = makeSession_();
        sess.sql("USE " + schema_).execute();
        sess.sql("START TRANSACTION").execute();

        mysqlx::SqlResult res = sess.sql(
            "UPDATE accounts SET balance_paise = balance_paise + ? WHERE id = ?"
        ).bind(amountPaise).bind(accountId).execute();

        if (res.getAffectedItemsCount() != 1) {
            sess.sql("ROLLBACK").execute();
            err = "account not found";
            return false;
        }

        sess.sql("INSERT INTO transactions (from_account, to_account, amount_paise, txn_type, status) "
                 "VALUES (NULL, ?, ?, 'DEPOSIT', 'COMPLETED')").bind(accountId).bind(amountPaise).execute();

        sess.sql("COMMIT").execute();
        return true;
    } catch (const mysqlx::Error &e) {
        try { auto s = makeSession_(); s.sql("USE " + schema_).execute(); s.sql("ROLLBACK").execute(); } catch(...) {}
        err = std::string("mysqlx error: ") + e.what();
        return false;
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

// withdraw: subtract only if enough balance
bool withdraw(int accountId, long long amountPaise, std::string &err) const {
    if (amountPaise <= 0) { err = "amount must be > 0"; return false; }
    try {
        auto sess = makeSession_();
        sess.sql("USE " + schema_).execute();
        sess.sql("START TRANSACTION").execute();

        // conditional debit
        mysqlx::SqlResult debitRes = sess.sql(
            "UPDATE accounts SET balance_paise = balance_paise - ? WHERE id = ? AND balance_paise >= ?"
        ).bind(amountPaise).bind(accountId).bind(amountPaise).execute();

        if (debitRes.getAffectedItemsCount() != 1) {
            sess.sql("ROLLBACK").execute();
            err = "insufficient funds or account not found";
            return false;
        }

        sess.sql("INSERT INTO transactions (from_account, to_account, amount_paise, txn_type, status) "
                 "VALUES (?, NULL, ?, 'WITHDRAW', 'COMPLETED')").bind(accountId).bind(amountPaise).execute();

        sess.sql("COMMIT").execute();
        return true;
    } catch (const mysqlx::Error &e) {
        try { auto s = makeSession_(); s.sql("USE " + schema_).execute(); s.sql("ROLLBACK").execute(); } catch(...) {}
        err = std::string("mysqlx error: ") + e.what();
        return false;
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

// fetch transactions for one account (from or to)
std::vector<TransactionDTO> findTransactionsForAccount(int accountId, int limit = 100) const {
    if (limit <= 0) limit = 100;
    auto sess = makeSession_();
    sess.sql("USE " + schema_).execute();

    auto result = sess.sql(
        "SELECT id, from_account, to_account, amount_paise, txn_type, status, created_at "
        "FROM transactions WHERE from_account = ? OR to_account = ? "
        "ORDER BY created_at DESC LIMIT ?"
    ).bind(accountId).bind(accountId).bind(limit).execute();

    std::vector<TransactionDTO> out;
    for (auto row : result) {
        TransactionDTO t;
        t.id = row[0].isNull() ? 0LL : row[0].get<long long>();
        if (!row[1].isNull()) t.from_account = row[1].get<int>();
        if (!row[2].isNull()) t.to_account = row[2].get<int>();
        t.amount_paise = row[3].isNull() ? 0LL : row[3].get<long long>();
        t.txn_type = row[4].isNull() ? std::string() : row[4].get<std::string>();
        t.status = row[5].isNull() ? std::string() : row[5].get<std::string>();
        if (!row[6].isNull()) t.created_at = row[6].get<std::string>();
        out.push_back(std::move(t));
    }
    return out;
}



private:
    mysqlx::Session makeSession_() const {
        return mysqlx::Session(host_, port_, user_, pass_);
    }

    std::string host_;
    unsigned port_;
    std::string user_;
    std::string pass_;
    std::string schema_;
};
