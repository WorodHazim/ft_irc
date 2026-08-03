#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"
#include <sstream>

CommandRouter::CommandRouter(const std::string &serverPassword,
    ServerState &state) : _serverPassword(serverPassword),
      _state(state)
{
}

CommandRouter::~CommandRouter()
{
}

CommandResult CommandRouter::route(int clientFd, Client &client,
    const Message &message)
{
    CommandResult result;
    std::string response;
    std::string firstParam;
    bool wasRegistered = client.isRegistered();

    
    if (!message.params.empty())
        firstParam = message.params[0];
    if (message.command == "NICK")
{
    result = handleNick(clientFd, client, firstParam);

    if (!wasRegistered && client.isRegistered())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","001",
                client.getNickname(),":Welcome to the IRC server")));
    }
    return (result);
}

    if (message.command == "JOIN")
        return (handleJoin(clientFd, client, message));
    if (message.command == "PRIVMSG")
        return (handlePrivmsg( clientFd, client, message));
    if (message.command == "TOPIC")
        return (handleTopic(clientFd, client, message));
    if (message.command == "INVITE")
        return (handleInvite(clientFd, client, message));
    if (message.command == "KICK")
        return (handleKick(clientFd, client, message));
    if (message.command == "MODE")
        return (handleMode(clientFd, client, message));
    if (message.command == "PART")
         return (handlePart(clientFd, client, message));
    if (message.command == "QUIT")
        return (handleQuit(clientFd, client, message));
    
    if (message.command == "PING")
        response = handlePing(firstParam);
    else if (message.command == "PASS")
        response = handlePass(client, firstParam);
    else if (message.command == "USER")
        response = handleUser(client, message);
    
    if(!response.empty())
    {
        result.push_back(OutgoingMessage(clientFd, response));
    }
    else if (!wasRegistered && client.isRegistered())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","001",
                client.getNickname(),":Welcome to the IRC server")));
    }
    return (result);
}
