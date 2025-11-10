// server.cpp
// Drogon server using MySQLRepository for CBMS

#include <drogon/drogon.h>
#include <memory>
#include <string>
#include <vector>

#include "repo/MySQLRepository.h"   // path expects your include dirs include backend/src

using namespace drogon;

// DB config - update password if needed
static const std::string DB_HOST = "localhost";
static const unsigned    DB_PORT = 33060; // leave as you had it if it's working
static const std::string DB_USER = "root";
static const std::string DB_PASS = "OOPS@123proJECT#05";
static const std::string DB_SCHEMA = "cbms";

int main() {
    try {
        // create shared repo instance used by handlers
        auto repo = std::make_shared<MySQLRepository>(DB_HOST, DB_PORT, DB_USER, DB_PASS, DB_SCHEMA);

        // Health-check
        app().registerHandler("/api/health",
            [](const HttpRequestPtr &, std::function<void (const HttpResponsePtr &)> &&callback) {
                Json::Value ok;
                ok["ok"] = true;
                callback(HttpResponse::newHttpJsonResponse(ok));
            }, {Get});

        // GET /api/accounts
        app().registerHandler("/api/accounts",
            [repo](const HttpRequestPtr &, std::function<void (const HttpResponsePtr &)> &&callback) {
                try {
                    auto accounts = repo->findAllAccounts();
                    Json::Value arr(Json::arrayValue);
                    for (const auto &a : accounts) {
                        Json::Value o;
                        o["id"] = a.id;
                        o["user_id"] = a.user_id;
                        o["type"] = a.type;
                        o["balance_paise"] = Json::Int64(a.balance_paise);
                        o["interest_rate"] = a.interest_rate;
                        if (a.opened_at) o["opened_at"] = *a.opened_at;
                        arr.append(o);
                    }
                    callback(HttpResponse::newHttpJsonResponse(arr));
                } catch (const std::exception &ex) {
                    Json::Value err; err["error"] = ex.what();
                    auto resp = HttpResponse::newHttpJsonResponse(err);
                    resp->setStatusCode(HttpStatusCode::k500InternalServerError);
                    callback(resp);
                }
            }, {Get});

        // GET /api/transactions
        app().registerHandler("/api/transactions",
            [repo](const HttpRequestPtr &, std::function<void (const HttpResponsePtr &)> &&callback) {
                try {
                    auto txs = repo->findAllTransactions(100);
                    Json::Value arr(Json::arrayValue);
                    for (const auto &t : txs) {
                        Json::Value o;
                        o["id"] = Json::Int64(t.id);
                        if (t.from_account) o["from_account"] = *t.from_account; else o["from_account"] = Json::Int64(0);
                        if (t.to_account)   o["to_account"]   = *t.to_account;   else o["to_account"]   = Json::Int64(0);
                        o["amount_paise"] = Json::Int64(t.amount_paise);
                        o["txn_type"] = t.txn_type;
                        o["status"] = t.status;
                        if (t.created_at) o["created_at"] = *t.created_at;
                        arr.append(o);
                    }
                    callback(HttpResponse::newHttpJsonResponse(arr));
                } catch (const std::exception &ex) {
                    Json::Value err; err["error"] = ex.what();
                    auto resp = HttpResponse::newHttpJsonResponse(err);
                    resp->setStatusCode(HttpStatusCode::k500InternalServerError);
                    callback(resp);
                }
            }, {Get});

        // POST /api/transfer
        app().registerHandler("/api/transfer",
            [repo](const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
                Json::Value respJ;
                try {
                    auto json = req->getJsonObject();
                    if (!json || !(*json)["from"].isInt() || !(*json)["to"].isInt() || !(*json)["amount_paise"].isIntegral()) {
                        respJ["success"] = false;
                        respJ["error"] = "invalid payload";
                        auto resp = HttpResponse::newHttpJsonResponse(respJ);
                        resp->setStatusCode(HttpStatusCode::k400BadRequest);
                        callback(resp);
                        return;
                    }

                    int from = (*json)["from"].asInt();
                    int to = (*json)["to"].asInt();
                    long long amount_paise = (*json)["amount_paise"].asInt64();

                    if (amount_paise <= 0) {
                        respJ["success"] = false;
                        respJ["error"] = "amount must be > 0";
                        auto r = HttpResponse::newHttpJsonResponse(respJ);
                        r->setStatusCode(HttpStatusCode::k400BadRequest);
                        callback(r);
                        return;
                    }

                    std::string err;
                    bool ok = repo->transferAtomic(from, to, amount_paise, err);
                    if (!ok) {
                        respJ["success"] = false;
                        respJ["error"] = err;
                        auto r = HttpResponse::newHttpJsonResponse(respJ);
                        // map some common messages to appropriate status codes
                        if (err.find("insufficient") != std::string::npos) r->setStatusCode(HttpStatusCode::k400BadRequest);
                        else if (err.find("not found") != std::string::npos) r->setStatusCode(HttpStatusCode::k404NotFound);
                        else r->setStatusCode(HttpStatusCode::k500InternalServerError);
                        callback(r);
                        return;
                    }

                    respJ["success"] = true;
                    respJ["message"] = "transfer completed";
                    callback(HttpResponse::newHttpJsonResponse(respJ));
                    return;
                } catch (const std::exception &ex) {
                    respJ["success"] = false;
                    respJ["error"] = ex.what();
                    auto r = HttpResponse::newHttpJsonResponse(respJ);
                    r->setStatusCode(HttpStatusCode::k500InternalServerError);
                    callback(r);
                    return;
                }
            }, {Post});

        // Listen on 0.0.0.0:8080 (matches Vite proxy)
        app().addListener("0.0.0.0", 8080);
        std::cout << "Starting CBMS server on http://localhost:8080\n";
        app().run();
    } catch (const std::exception &ex) {
        std::cerr << "Fatal startup error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
