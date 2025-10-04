#pragma once
#include <fstream>
#include <vector>
#include <unordered_set>
#include <thread>
#include <deque>
#include <iterator>
#include <string>
#include <Server.h>
#include <Client.h>
#include <boost/process.hpp>
#include <iostream>

enum class ServerVisibility {
    PUBLIC,
    PRIVATE
};

class ServerAdministrator {
public:
    void printJsonFile() noexcept;

    void setServerLink(std::string) noexcept;
    const std::string& getServerLink() const noexcept;
    bool startServer(const std::string &, const std::string &, const ServerVisibility &);
    bool closeServer(const int &);
    bool setServerVisibility(const int &, const ServerVisibility &) noexcept;
    ServerVisibility getServerVisibility(const int &) const noexcept;

    std::vector<unique_ptr<boost::process::child>> getServers() const noexcept;
    std::vector<unique_ptr<boost::process::child>> getPublicServers() const noexcept;
    std::vector<unique_ptr<boost::process::child>> getPrivateServers() const noexcept;


    void setConfigFile(const std::string& path) noexcept;

    ServerAdministrator();
    explicit ServerAdministrator(std::string, const std::string& path);
    ~ServerAdministrator();
   
private:
    std::string serverLink;   
    std::ifstream configFile;
    std::vector<std::pair<unique_ptr<boost::process::child>, ServerVisibility>> servers;
};