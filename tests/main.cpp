#include "ServerState.hpp"
#include "CommandRouter.hpp"
#include <iostream>

static void runCommand(
    CommandRouter &router,
    ServerState &state,
    int fd,
    const std::string &command,
    const std::string &p1 = "",
    const std::string &p2 = "",
    const std::string &p3 = "",
    const std::string &p4 = "")
{
    Client *client = state.findClient(fd);

    if (client == 0)
        return;

    Message message;
    message.command = command;

    if (!p1.empty())
        message.params.push_back(p1);
    if (!p2.empty())
        message.params.push_back(p2);
    if (!p3.empty())
        message.params.push_back(p3);
    if (!p4.empty())
        message.params.push_back(p4);

    std::cout << "\n>>> fd " << fd
              << " " << command << std::endl;

    CommandResult result =
        router.route(fd, *client, message);

    for (CommandResult::size_type i = 0;
         i < result.size();
         ++i)
    {
        std::cout << "Send to fd "
                  << result[i].targetFd
                  << ": "
                  << result[i].data;
    }
}

int main()
{
    ServerState state;

    state.addClient(5);
    state.addClient(6);
    state.addClient(7);

    CommandRouter router("1234", state);

    // Registration: Maram
    runCommand(router, state, 5, "PASS", "1234");
    runCommand(router, state, 5, "NICK", "maram");
    runCommand(router, state, 5, "USER",
        "maram", "0", "*", "Maram");

    // Registration: Hiba + duplicate nickname test
    runCommand(router, state, 6, "PASS", "1234");
    runCommand(router, state, 6, "USER",
        "hiba", "0", "*", "Hiba");
    runCommand(router, state, 6, "NICK", "maram");
    runCommand(router, state, 6, "NICK", "hiba");

    // Registration: Worod
    runCommand(router, state, 7, "PASS", "1234");
    runCommand(router, state, 7, "NICK", "worod");
    runCommand(router, state, 7, "USER",
        "worod", "0", "*", "Worod");

    runCommand(router, state, 5, "PING", "hello");

    // Channel
    runCommand(router, state, 5, "JOIN", "#team");
    runCommand(router, state, 6, "JOIN", "#team");

    // Messages
    runCommand(router, state, 5,
        "PRIVMSG", "hiba", "hello hiba");

    runCommand(router, state, 5,
        "PRIVMSG", "#team", "hello team");

    // Modes
    runCommand(router, state, 5, "MODE", "#team", "+i");
    runCommand(router, state, 5, "MODE", "#team", "+t");
    runCommand(router, state, 5, "MODE", "#team", "+k", "secret");
    runCommand(router, state, 5, "MODE", "#team", "+l", "3");
    runCommand(router, state, 5, "MODE", "#team", "+o", "hiba");

    // Topic
    runCommand(router, state, 5,
        "TOPIC", "#team", "ft_irc project");

    // Invite and join with key
    runCommand(router, state, 5,
        "INVITE", "worod", "#team");

    runCommand(router, state, 7,
        "JOIN", "#team", "secret");

    // Kick
    runCommand(router, state, 5,
        "KICK", "#team", "worod", "testing");

    // Remove modes
    runCommand(router, state, 5, "MODE", "#team", "-o", "hiba");
    runCommand(router, state, 5, "MODE", "#team", "-l");
    runCommand(router, state, 5, "MODE", "#team", "-k");
    runCommand(router, state, 5, "MODE", "#team", "-t");
    runCommand(router, state, 5, "MODE", "#team", "-i");

    // Leave
    runCommand(router, state, 6, "PART", "#team", "bye");
    runCommand(router, state, 5, "QUIT", "goodbye");

    std::cout << "\n=== FINAL STATE ===" << std::endl;

    std::cout << "Maram exists: "
              << (state.findClient(5) != 0)
              << std::endl;

    std::cout << "#team exists: "
              << state.channelExists("#team")
              << std::endl;

    return (0);
}