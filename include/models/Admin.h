#pragma once

#include "models/User.h"

class Admin : public User {
public:
    Admin(std::string userId, std::string name, std::string username, std::string password);
    std::string getRole() const override;

    Admin* next = nullptr;
   
};