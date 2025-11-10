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
