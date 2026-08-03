#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handlePart(int clientFd,Client &client,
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
                nickname,"PART :Not enough parameters")));
        return (result);
    }

    const std::string &channelName = message.params[0];

    Channel *channel = _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric( "ircserver", "403", 
                nickname, channelName + " :No such channel")));
        return (result);
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","442",
                nickname,channelName + " :You're not on that channel")));
        return (result);
    }

    std::string reason = client.getNickname();
    if (message.params.size() > 1 && !message.params[1].empty())
    {
        reason = message.params[1];
    }

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost PART "
        + channelName
        + " :" + reason
        + "\r\n";

    const std::set<int> &members = channel->getMembers();
    std::set<int>::const_iterator it;

    for (it = members.begin(); it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }
    channel->removeMember(clientFd);
    channel->removeOperator(clientFd);
    channel->removeInvitation(clientFd);

    if (channel->isEmpty())
        _state.removeChannel(channelName);
    return (result);
}
