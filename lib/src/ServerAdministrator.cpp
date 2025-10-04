#include "ServerAdministrator.h"

ServerAdministrator::ServerAdministrator() {

}

ServerAdministrator::~ServerAdministrator() {
    if (configFile.is_open()) {
        configFile.close();
    }

    for (auto &server : servers) {
        auto &serverPtr = std::get<0>(server);

        if (serverPtr->running()) {
            serverPtr->terminate(); // use kill so the server can first display a message like "shutting down" first?
            serverPtr->wait();
        }
    }
}

ServerAdministrator::ServerAdministrator(std::string svrLink, const std::string& path)
    : serverLink(std::move(svrLink)) {
    setConfigFile(path);

}

void ServerAdministrator::setServerLink(std::string link) noexcept {
    serverLink = std::move(link);
}

const std::string& ServerAdministrator::getServerLink() const noexcept {
    return serverLink;
}

void ServerAdministrator::setConfigFile(const std::string& path) noexcept {
    if (configFile.is_open()) {
        configFile.close();
    }
    configFile.clear();
    configFile.open(path);
    if (!configFile) {
        std::cout << "Failed to open file: " << path << '\n';
    } else {
        configFile.seekg(0, std::ios::beg);
    }
}

void ServerAdministrator::printJsonFile() noexcept {
    if (!configFile.is_open()) {
        std::cout << "No file is open. try again\n";
        return;
    }
    configFile.clear();
    configFile.seekg(0, std::ios::beg);
    std::cout << configFile.rdbuf() << std::flush;
}

// Return the serverID instead of bool?
bool ServerAdministrator::startServer(const std::string &exePath, 
    const std::string &args, ServerVisibility visibility = ServerVisibility::PUBLIC) {
    namespace bp = boost::process;
    try {
        servers.emplace_back(std::make_unique<bp::child>(
            exePath + " " + args,
            bp::std_out > bp::null,
            bp::std_err > bp::null
        ), visibility);
        return true;
    } catch (const std::exception &e) {
        std::cout << "Failed to start server: " << e.what() << std::endl;
        return false;
    } catch (...) {
        std::cout << "Failed to start server: unknown error" << std::endl;
        return false;
    }
}

bool ServerAdministrator::closeServer(const int &serverID) {
    if (serverID < 0 || serverID >= servers.size()) {
        std::cerr << "Server ID given does not exist\n";
        return false;
    }

    try {
        auto& serverPtr = std::get<0>(servers[serverID]);
        if (serverPtr->running()) {
            serverPtr->terminate();
            serverPtr->wait();
        }
        serverPtr->reset();
        servers.erase(servers.begin() + serverID);

    } catch (const boost::process::process_error &e) {
        std::cerr << "Failure in closing a server: " << e.what() << std::endl;
        return false;
    } catch (const std::exception &e) {
        std::cerr << "Unknown standard error in closing a server: " << e.what() << std::endl;
        return false;
    } catch (...) {
        std::cerr << "Unknown error" << std::endl;
        return false;
    }
}

bool ServerAdministrator::setServerVisibility(const int &serverID, const ServerVisibility &visibility) noexcept {
    if (serverID < 0 || serverID >= servers.size()) {
        std::cerr << "serverID provided to setServerVisibility is invalid\n";
        return false;
    }
    servers[serverID].second = visibility;
    return true;
} 

ServerVisibility ServerAdministrator::getServerVisibility(const int &serverID) const noexcept {
    if (serverID < 0 || serverID >= servers.size()) {
        std::cerr << "serverID provided to setServerVisibility is invalid\n";
        return ServerVisibility::UNKNOWN;
    }
    return std::get<1>(servers[serverID]);
}

std::vector<boost::process::child*> ServerAdministrator::getServers() const noexcept {
    std::vector<boost::process::child*> result;
    for (const auto* server : servers) {
        result.push_back(std::get<0>(server).get());
    }
    return result;
}

std::vector<boost::process::child*> ServerAdministrator::getPublicServers() const noexcept {
    std::vector<boost::process::child*> result;
    for (const auto* server : servers) {
        if(std::get<1>(server) == ServerVisibility::PUBLIC) {
            if (std::get<0>(server)) {
                result.push_back(std::get<0>(server).get());
            }
        }
    }
    return result;
}

std::vector<boost::process::child*> ServerAdministrator::getPrivateServers() const noexcept {
    std::vector<boost::process::child*> result;
    for (const auto* server : servers) {
        if(std::get<1>(server) == ServerVisibility::PRIVATE) {
            if (std::get<0>(server)) {
                result.push_back(std::get<0>(server).get());
            }
        }
    }
    return result;
}