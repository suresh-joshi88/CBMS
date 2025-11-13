// server_crow.cpp — stable version that builds JSON strings manually
#define CROW_MAIN
#include <crow.h>               // or "crow_all.h" if using single-header
#include "repo/MySQLRepository.h"
#include <memory>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

// simple JSON string escaper (handles quotes, backslash, control chars)
static std::string escape_json(const std::string &s) {
    std::ostringstream o;
    for (unsigned char c : s) {
        switch (c) {
        case '"':  o << "\\\""; break;
        case '\\': o << "\\\\"; break;
        case '\b': o << "\\b";  break;
        case '\f': o << "\\f";  break;
        case '\n': o << "\\n";  break;
        case '\r': o << "\\r";  break;
        case '\t': o << "\\t";  break;
        default:
            if (c < 0x20) {
                o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << (int)c << std::dec;
            } else {
                o << c;
            }
        }
    }
    return o.str();
}

// build JSON array of account objects
static std::string accounts_to_json(const std::vector<AccountDTO> &accounts) {
    std::ostringstream o;
    o << '[';
    bool first = true;
    for (const auto &a : accounts) {
        if (!first) o << ',';
        first = false;
        o << '{';
        o << "\"id\":" << a.id << ',';
        o << "\"user_id\":" << a.user_id << ',';
        o << "\"type\":\"" << escape_json(a.type) << "\",";
        o << "\"balance_paise\":" << a.balance_paise << ',';
        o << "\"balance_rupees\":" << (static_cast<double>(a.balance_paise) / 100.0) << ',';
        o << "\"interest_rate\":" << a.interest_rate;
        if (a.opened_at) {
            o << ",\"opened_at\":\"" << escape_json(*a.opened_at) << '"';
        }
        o << '}';
    }
    o << ']';
    return o.str();
}

// build JSON array of transaction objects
static std::string transactions_to_json(const std::vector<TransactionDTO> &txs) {
    std::ostringstream o;
    o << '[';
    bool first = true;
    for (const auto &t : txs) {
        if (!first) o << ',';
        first = false;
        o << '{';
        o << "\"id\":" << t.id << ',';
        o << "\"from_account\":" << (t.from_account ? *t.from_account : 0) << ',';
        o << "\"to_account\":"   << (t.to_account   ? *t.to_account   : 0) << ',';
        o << "\"amount_paise\":" << t.amount_paise << ',';
        o << "\"amount_rupees\":" << (static_cast<double>(t.amount_paise) / 100.0) << ',';
        o << "\"txn_type\":\"" << escape_json(t.txn_type) << "\",";
        o << "\"status\":\"" << escape_json(t.status) << "\"";
        if (t.created_at) {
            o << ",\"created_at\":\"" << escape_json(*t.created_at) << '"';
        }
        o << '}';
    }
    o << ']';
    return o.str();
}

// helper to return JSON response with proper header
static crow::response json_response(const std::string &body, int status = 200) {
    crow::response resp(body);
    resp.code = status;
    resp.set_header("Content-Type", "application/json; charset=utf-8");
    return resp;
}

int main() {
    // DB config - update if needed
    const std::string DB_HOST = "localhost";
    const unsigned DB_PORT = 33060; // or 3306 depending on your setup
    const std::string DB_USER = "root";
    const std::string DB_PASS = "OOPS@123proJECT#05";
    const std::string DB_SCHEMA = "cbms";

    auto repo = std::make_shared<MySQLRepository>(DB_HOST, DB_PORT, DB_USER, DB_PASS, DB_SCHEMA);

    crow::SimpleApp app;

    // Health
    CROW_ROUTE(app, "/api/health").methods("GET"_method)([](){
        return json_response("{\"ok\": true}");
    });

    // GET /api/accounts
    CROW_ROUTE(app, "/api/accounts").methods("GET"_method)([repo](){
        try {
            auto accounts = repo->findAllAccounts();
            return json_response(accounts_to_json(accounts));
        } catch (const std::exception &ex) {
            std::string err = "{\"error\":\"" + escape_json(ex.what()) + "\"}";
            return json_response(err, 500);
        }
    });

    // GET /api/transactions
    CROW_ROUTE(app, "/api/transactions").methods("GET"_method)([repo](){
        try {
            auto txs = repo->findAllTransactions(100);
            return json_response(transactions_to_json(txs));
        } catch (const std::exception &ex) {
            std::string err = "{\"error\":\"" + escape_json(ex.what()) + "\"}";
            return json_response(err, 500);
        }
    });

    // GET /api/accounts/<id>/transactions
    CROW_ROUTE(app, "/api/accounts/<int>/transactions").methods("GET"_method)(
        [repo](const crow::request& /*req*/, int accountId){
        try {
            auto txs = repo->findTransactionsForAccount(accountId, 100);
            return json_response(transactions_to_json(txs));
        } catch (const std::exception &ex) {
            std::string err = "{\"error\":\"" + escape_json(ex.what()) + "\"}";
            return json_response(err, 500);
        }
    });

    // POST /api/transfer
    CROW_ROUTE(app, "/api/transfer").methods("POST"_method)([repo](const crow::request& req){
        try {
            auto body = req.body;
            // quick parse using Crow JSON loader to validate input (safe)
            auto j = crow::json::load(body);
            if (!j || !j.has("from") || !j.has("to") || !j.has("amount_paise")) {
                return json_response("{\"success\":false,\"error\":\"invalid payload\"}", 400);
            }
            int from = j["from"].i();
            int to = j["to"].i();
            long long amount = (long long)j["amount_paise"].i();

            std::string err;
            bool ok = repo->transferAtomic(from, to, amount, err);
            if (!ok) {
                std::string r = "{\"success\":false,\"error\":\"" + escape_json(err) + "\"}";
                return json_response(r, 400);
            }
            return json_response("{\"success\":true,\"message\":\"transfer completed\"}", 200);
        } catch (const std::exception &ex) {
            std::string e = "{\"success\":false,\"error\":\"" + escape_json(ex.what()) + "\"}";
            return json_response(e, 500);
        }
    });

    // POST /api/deposit
    CROW_ROUTE(app, "/api/deposit").methods("POST"_method)([repo](const crow::request& req){
        try {
            auto j = crow::json::load(req.body);
            if (!j || !j.has("account_id") || !j.has("amount_paise")) {
                return json_response("{\"success\":false,\"error\":\"invalid payload\"}", 400);
            }
            int acc = j["account_id"].i();
            long long amount = (long long)j["amount_paise"].i();
            std::string err;
            bool ok = repo->deposit(acc, amount, err);
            if (!ok) {
                std::string r = "{\"success\":false,\"error\":\"" + escape_json(err) + "\"}";
                return json_response(r, 400);
            }
            return json_response("{\"success\":true,\"message\":\"deposit completed\"}", 200);
        } catch (const std::exception &ex) {
            std::string e = "{\"success\":false,\"error\":\"" + escape_json(ex.what()) + "\"}";
            return json_response(e, 500);
        }
    });

    // POST /api/withdraw
    CROW_ROUTE(app, "/api/withdraw").methods("POST"_method)([repo](const crow::request& req){
        try {
            auto j = crow::json::load(req.body);
            if (!j || !j.has("account_id") || !j.has("amount_paise")) {
                return json_response("{\"success\":false,\"error\":\"invalid payload\"}", 400);
            }
            int acc = j["account_id"].i();
            long long amount = (long long)j["amount_paise"].i();
            std::string err;
            bool ok = repo->withdraw(acc, amount, err);
            if (!ok) {
                std::string r = "{\"success\":false,\"error\":\"" + escape_json(err) + "\"}";
                return json_response(r, 400);
            }
            return json_response("{\"success\":true,\"message\":\"withdraw completed\"}", 200);
        } catch (const std::exception &ex) {
            std::string e = "{\"success\":false,\"error\":\"" + escape_json(ex.what()) + "\"}";
            return json_response(e, 500);
        }
    });

    // Start server
    app.port(8080).multithreaded().run();
    return 0;
}
