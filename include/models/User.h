#pragma once

#include <string>

class User {
protected:
    std::string userId;
    std::string name;
    std::string username;
    std::string password;

public:
    User(std::string userId, std::string name, std::string username, std::string password);

    std::string getUserId() const;
    std::string getName() const;
    std::string getUsername() const;
    virtual std::string getRole() const;
    bool authenticate(std::string password);
    std::string getPassword() const;
};