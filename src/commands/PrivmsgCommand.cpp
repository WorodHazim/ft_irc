#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handlePrivmsg( int clientFd, 
    Client &client, const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","451",
                nickname,":You have not registered")));
        return (result);
    }

    if (message.params.empty() || message.params[0].empty())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver", "411",
            nickname,":No recipient given (PRIVMSG)")));
        return (result);
    }

    if (message.params.size() < 2 || message.params[1].empty())
    {
        result.push_back(OutgoingMessage( clientFd, 
            ReplyBuilder::numeric( "ircserver", "412",
                    nickname, ":No text to send")));
        return (result);
    }

    const std::string &target = message.params[0];
    const std::string &text = message.params[1];

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost PRIVMSG "
        +  target
        + " :" + text
        + "\r\n";

    if (target[0] == '#')
    {
        Channel *channel = _state.findChannel(target);

        if (channel == 0)
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric( "ircserver", "401",
                    nickname, target + " :No such nick/channel")));
            return (result);
        }

        if (!channel->hasMember(clientFd))
        {
            result.push_back(OutgoingMessage( clientFd,
                ReplyBuilder::numeric("ircserver", "404",
                    nickname, target + " :Cannot send to channel")));
        return(result);
       }

       const std::set<int> &members =channel->getMembers();
        std::set<int>::const_iterator it;
        for (it = members.begin(); it != members.end(); ++it)
        {
            if (*it != clientFd)
            {
                result.push_back(OutgoingMessage(*it, outgoing));
            }
        }
        return (result);
    }

    int targetFd = _state.findClientFdByNickname(target);
    if (targetFd == -1)
    {
        result.push_back( OutgoingMessage( clientFd,
            ReplyBuilder::numeric("ircserver", "401",
                nickname, target + " :No such nick/channel")));
        return (result);
    }
    result.push_back(OutgoingMessage(targetFd, outgoing));
    return(result);
}
