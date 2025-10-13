#include "ServerAdministrator.h"
#include <gtest/gtest.h>

//////////////////////////
// Unit tests for ServerAdministrator
//////////////////////////

class ServerAdministratorTest {
    ServerAdministrator admin;
    std::string testExe = "/bin/true";
};

TEST(ServerAdministratorTest, StartPublicServerTest) {
    bool serverStarted = admin.startServer(testExe, "", ServerVisibility::PUBLIC);
    EXPECT_TRUE(serverStarted);
    auto servers = admin.getServers();
    EXPECT_EQ(servers.size(), 1);
    EXPECT_EQ(admin.getServerVisibility(0), ServerVisibility::PUBLIC);
}

TEST(ServerAdministratorTest, StartPrivateServerTest) {
    bool serverStarted = admin.startServer(testExe, "", ServerVisibility::PRIVATE);
    EXPECT_TRUE(serverStarted);
    EXPECT_EQ(admin.getServerVisibility(0), ServerVisibility::PRIVATE);   
}

TEST(ServerAdministratorTest, SetAndGetVisibilityTest) {
    admin.startServer(testExe, "", ServerVisibility::PUBLIC);
    EXPECT_EQ(admin.getServerVisibility(0), ServerVisibility::PUBLIC);
    bool changedVisibility = admin.setServerVisibility(0, ServerVisibility::PRIVATE);
    EXPECT_TRUE(changedVisibility);
    EXPECT_EQ(admin.getServerVisibility(0), ServerVisibility::PRIVATE);
    EXPECT_EQ(admin.getServerVisibility(1), ServerVisibility::UNKNOWN);
}

TEST(ServerAdministratorTest, CloseServerTest) {
    admin.startServer(testExe, "", ServerVisibility::PUBLIC);
    bool closed = admin.closeServer(0);
    EXPECT_TRUE(closed);
    EXPECT_EQ(admin.getServers().size(), 0);
}

TEST(ServerAdministratorTest, GetServersTest) {
    admin.startServer(testExe, "", ServerVisibility::PUBLIC);
    admin.startServer(testExe, "", ServerVisibility::PUBLIC);

    auto publicServers = admin.getPublicServers();
    auto servers = admin.getServers();

    EXPECT_EQ(publicServers.size(), servers.size());
    EXPECT_EQ(servers.size(), 2);

    admin.startServer(testExe, "", ServerVisibility::PRIVATE);

    auto privateServers = admin.getPrivateServers();
    servers = admin.getServers();

    EXPECT_EQ(servers.size(), 3);
    EXPECT_EQ(privateServers.size(), 1);
}