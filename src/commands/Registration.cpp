#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

std::string CommandRouter::handlePing(const std::string &token)
{
    return("PONG :" + token + "\r\n");
}

std::string CommandRouter::handlePass(Client &client,
        const std::string &password)
{
    if(password.empty())
    {
        return(ReplyBuilder::numeric("ircserver", "461",
                "*", "PASS :Not enough parameters"));
    }
    if(password != _serverPassword)
    {
        return(ReplyBuilder::numeric("ircserver", "464",
            "*", ":Password incorrect"));
    }
    client.setPasswordAccepted(true);
        return("");
}

CommandResult CommandRouter::handleNick( int clientFd, Client &client,
    const std::string &nickname)
{
    CommandResult result;
    std::string oldNickname = "*";

    if (client.hasNickname())
        oldNickname = client.getNickname();
    if (nickname.empty())
    {
        result.push_back(OutgoingMessage( clientFd, 
            ReplyBuilder::numeric( "ircserver", "431", 
                oldNickname, ":No nickname given")));
        return (result);
    }

    Client *owner =
        _state.findClientByNickname(nickname);
    if (owner != 0 && owner != &client)
    {
        result.push_back(OutgoingMessage( clientFd, 
            ReplyBuilder::numeric( "ircserver", "433", 
                oldNickname, nickname + " :Nickname is already in use")));
        return (result);
    }

    client.setNickname(nickname);
    if (oldNickname == "*")
        return (result);

    std::string username = "unknown";
    if (client.hasUserInfo())
        username = client.getUsername();

    std::string outgoing =
        ":" + oldNickname
        + "!" + username
        + "@localhost NICK :"
        + nickname
        + "\r\n";

    std::set<int> recipients = _state.getSharedClients(clientFd);

    recipients.insert(clientFd);
    std::set<int>::const_iterator it;

    for (it = recipients.begin(); it != recipients.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }
    return (result);
}

std::string CommandRouter::handleUser( Client &client,
        const Message &message)
{
    std::string nickname = "*";
    if(client.hasNickname())
        nickname = client.getNickname();

    if(message.params.size() < 4)
    {
        return (ReplyBuilder::numeric("ircserver", "461", 
            nickname,"USER :Not enough parameters"));
    }
    if(client.hasUserInfo())
    {
        return (ReplyBuilder::numeric( "ircserver", "462",
            nickname, ":You may not reregister"));
    }
    client.setUsername(message.params[0]);
    client.setRealName(message.params[3]);

   client.setUsername(message.params[0]);
    client.setRealName(message.params[3]);

    return ("");
}