#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleKick(int clientFd,Client &client,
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

    if (message.params.size() < 2)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","461",
                nickname,"KICK :Not enough parameters")));
        return (result);
    }

    const std::string &channelName = message.params[0];
    const std::string &targetNickname = message.params[1];
    Channel *channel = _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","403",
                nickname,channelName + " :No such channel")));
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

    int targetFd = _state.findClientFdByNickname(targetNickname);
    if (targetFd == -1)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","401",
                nickname,targetNickname + " :No such nick")));
        return (result);
    }

    if (!channel->hasMember(targetFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","441",
                nickname,targetNickname + " "+ channelName+
                 " :They aren't on that channel")));
        return (result);
    }

    std::string reason = client.getNickname();
    if (message.params.size() > 2 && !message.params[2].empty())
    {
        reason = message.params[2];
    }

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost KICK "
        + channelName + " "
        + targetNickname
        + " :" + reason
        + "\r\n";

    const std::set<int> &members =
        channel->getMembers();
    std::set<int>::const_iterator it;
    for (it = members.begin(); it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    channel->removeMember(targetFd);
    channel->removeOperator(targetFd);
    channel->removeInvitation(targetFd);

    if (channel->isEmpty())
        _state.removeChannel(channelName);
    return (result);
}
