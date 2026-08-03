#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"
#include <sstream>

CommandResult CommandRouter::handleMode( int clientFd, Client &client,
     const Message &message)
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
            ReplyBuilder::numeric("ircserver","461",
                nickname,"MODE :Not enough parameters")));
        return (result);
    }

    const std::string &channelName = message.params[0];

    Channel *channel =
        _state.findChannel(channelName);
    if (channel == 0)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","403",
                nickname,channelName + " :No such channel")));
        return (result);
    }

    if (message.params.size() < 2 || message.params[1].empty())
    {
        std::string modes = "+";
        if (channel->isInviteOnly())
            modes += "i";
        if (channel->isTopicRestricted())
            modes += "t";
        if (channel->hasKey())
            modes += "k";
        if (channel->hasUserLimit())
            modes += "l";
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","324",
                nickname,channelName + " " + modes)));
        return (result);
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","442",
                nickname,channelName+ " :You're not on that channel")));
        return (result);
    }

    if (!channel->isOperator(clientFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","482",
                nickname,channelName+ " :You're not channel operator")));
        return (result);
    }

    const std::string &mode = message.params[1];
    std::string modeArgument;
    if (mode == "+i")
    {
        channel->setInviteOnly(true);
    }
    else if (mode == "-i")
    {
        channel->setInviteOnly(false);
    }
    else if (mode == "+t")
    {
        channel->setTopicRestricted(true);
    }
    else if (mode == "-t")
    {
        channel->setTopicRestricted(false);
    }
    else if (mode == "+k")
    {
        if (message.params.size() < 3 || message.params[2].empty())
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric("ircserver","461",
                    nickname,"MODE +k :Not enough parameters")));
            return (result);
        }
        channel->setKey(message.params[2]);
        modeArgument = " " + message.params[2];
    }
    else if (mode == "-k")
    {
        channel->clearKey();
    }
    else if (mode == "+l")
    {
        if (message.params.size() < 3 || message.params[2].empty())
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric("ircserver","461",
                    nickname,"MODE +l :Not enough parameters")));
            return (result);
        }

    std::istringstream stream(message.params[2]);
    long limit;
    char extra;

    if (!(stream >> limit) || (stream >> extra) || limit <= 0)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","696",
                nickname,channelName + " l " + 
                message.params[2] + " :Invalid mode parameter")));
        return (result);
    }

    channel->setUserLimit(static_cast<std::size_t>(limit));
    modeArgument = " " + message.params[2];
}
    else if (mode == "-l")
    {
        channel->clearUserLimit();
    }
    else if (mode == "+o" || mode == "-o")
    {
        if (message.params.size() < 3
            || message.params[2].empty())
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric("ircserver","461",
                    nickname,"MODE " + mode + " :Not enough parameters")));
            return (result);
        }

        const std::string &targetNickname = message.params[2];
        int targetFd = _state.findClientFdByNickname(targetNickname);

        if (targetFd == -1)
        {
            result.push_back(
                OutgoingMessage(clientFd,
                    ReplyBuilder::numeric( "ircserver", 
                        "401", nickname, targetNickname + " :No such nick")));
            return (result);
        }

        if (!channel->hasMember(targetFd))
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric("ircserver","441",
                    nickname,targetNickname + " " + channelName + 
                    " :They aren't on that channel")));
            return (result);
        }
        if (mode == "+o")
            channel->addOperator(targetFd);
        else
            channel->removeOperator(targetFd);
        modeArgument = " " + targetNickname;
    }

    else
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","472",
                nickname,mode + " :is unknown mode char to me")));
        return (result);
    }

    std::string outgoing =
    ":" + client.getNickname()
    + "!" + client.getUsername()
    + "@localhost MODE "
    + channelName
    + " " + mode
    + modeArgument
    + "\r\n";

    const std::set<int> &members = channel->getMembers();
    std::set<int>::const_iterator it;

    for (it = members.begin(); it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }
    return (result);
}
