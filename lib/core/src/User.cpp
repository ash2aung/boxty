#include "User.h"

// 10-15-25 - tga
// Decoupling Networking::Connection from User

User::User(std::string_view name) : name_(name) {}

User::User(networking::Connection c, std::string_view name) : connection_(c), name_(name) {}
