#include "models/Admin.h"

Admin::Admin(std::string userId, std::string name, std::string username, std::string password)
:User(userId, name, username, password) {}

std::string Admin::getRole() const {
    return "Admin";
}
