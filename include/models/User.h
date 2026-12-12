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

    std::string getUserId();
    std::string getName();
    std::string getUsername();
    virtual std::string getRole();
    bool authenticate(std::string password);
};