#include "models/User.h"


User::User(std::string userId, std::string name, std::string username, std::string password) { // constructor
    this->userId = userId;
    this-> name = name;
    this->username = username;
    this->password = password;
}

// getters
std::string User::getUserId() const {return userId;}
std::string User::getName() const { return name; }
std::string User::getUsername() const { return username; }
std::string User::getRole() const { return "User"; }
std::string User::getPassword() const { return password; }
bool User::authenticate(std::string password) {
    return (this->password == password); // if entered password == the real password return 1 else return 0
}

