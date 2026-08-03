#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleInvite(int clientFd,Client &client,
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
                nickname,"INVITE :Not enough parameters")));
        return (result);
    }

    const std::string &targetNickname =
        message.params[0];
    const std::string &channelName =
        message.params[1];
    int targetFd = _state.findClientFdByNickname(targetNickname);

    if (targetFd == -1)
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","401",
                nickname,targetNickname + " :No such nick")));
        return (result);
    }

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
    if (channel->hasMember(targetFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","443",
                nickname,targetNickname + " "+ channelName+ 
                    " :is already on channel")));
        return (result);
    }

    channel->addInvitation(targetFd);

    result.push_back(OutgoingMessage(clientFd,
        ReplyBuilder::numeric("ircserver","341",
            nickname,targetNickname + " " + channelName)));

    std::string inviteMessage =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost INVITE "
        + targetNickname
        + " :" + channelName
        + "\r\n";
    result.push_back(OutgoingMessage(targetFd, inviteMessage));
    return (result);
}
