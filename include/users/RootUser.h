#pragma once
#include "users/User.h"

// Demonstrates: Inheritance (a RootUser IS-A User) + Polymorphism (overrides Role()).
class RootUser : public User {
public:
    RootUser() { SetRoot(true); }

    bool IsPasswordProtected() const { return !GetPass().empty(); }
    std::string Role() const override { return "root"; }
};
