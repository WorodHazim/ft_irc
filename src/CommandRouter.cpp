#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandRouter::CommandRouter(const std::string &serverPassword,
                             ServerState &state)
    : _serverPassword(serverPassword), _state(state)
{
}

CommandRouter::~CommandRouter()
{
}

std::string CommandRouter::handleCap(const Message &message) const
{
    if (!message.params.empty() && message.params[0] == "LS")
        return ":ircserver CAP * LS :\r\n";
    return "";
}

CommandResult CommandRouter::route(int clientFd,
                                   Client &client,
                                   const Message &message)
{
    CommandResult result;
    std::string response;
    std::string firstParam;
    const bool wasRegistered = client.isRegistered();
    const std::string nickname =
        client.hasNickname() ? client.getNickname() : "*";

    if (!message.params.empty())
        firstParam = message.params[0];

    if (message.command == "CAP")
        response = handleCap(message);
    else if (message.command == "PING")
        response = handlePing(firstParam);
    else if (message.command == "PONG")
        return result;
    else if (message.command == "PASS")
        response = handlePass(client, firstParam);
    else if (message.command == "NICK")
        result = handleNick(clientFd, client, firstParam);
    else if (message.command == "USER")
        response = handleUser(client, message);
    else if (message.command == "QUIT")
        return handleQuit(clientFd, client, message);
    else if (!client.isRegistered())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "451",
                                  nickname,
                                  ":You have not registered")));
        return result;
    }
    else if (message.command == "JOIN")
        return handleJoin(clientFd, client, message);
    else if (message.command == "PART")
        return handlePart(clientFd, client, message);
    else if (message.command == "PRIVMSG")
        return handlePrivmsg(clientFd, client, message);
    else if (message.command == "NOTICE")
        return handleNotice(clientFd, client, message);
    else if (message.command == "TOPIC")
        return handleTopic(clientFd, client, message);
    else if (message.command == "INVITE")
        return handleInvite(clientFd, client, message);
    else if (message.command == "KICK")
        return handleKick(clientFd, client, message);
    else if (message.command == "MODE")
        return handleMode(clientFd, client, message);
    else
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "421",
                                  nickname,
                                  message.command + " :Unknown command")));
        return result;
    }

    if (!response.empty())
        result.push_back(OutgoingMessage(clientFd, response));

    if (!wasRegistered && client.isRegistered())
    {
        const std::string &registeredNick = client.getNickname();

        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "001",
                                  registeredNick,
                                  ":Welcome to the IRC server")));
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "002",
                                  registeredNick,
                                  ":Your host is ircserver")));
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "003",
                                  registeredNick,
                                  ":This server was created for ft_irc")));
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "004",
                                  registeredNick,
                                  "ircserver 1.0 iotkl")));
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "375",
                                  registeredNick,
                                  ":- ircserver Message of the Day -")));
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "372",
                                  registeredNick,
                                  ":Welcome to the ft_irc server")));
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "376",
                                  registeredNick,
                                  ":End of /MOTD command")));
    }

    return result;
}
