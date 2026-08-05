#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleInvite(int clientFd,
                                          Client &client,
                                          const Message &message)
{
    CommandResult result;
    const std::string nickname = client.getNickname();

    if (message.params.size() < 2)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "461",
                                  nickname,
                                  "INVITE :Not enough parameters")));
        return result;
    }

    const std::string &targetNickname = message.params[0];
    const int targetFd =
        _state.findClientFdByNickname(targetNickname);
    if (targetFd == -1)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "401",
                                  nickname,
                                  targetNickname + " :No such nick")));
        return result;
    }

    Channel *channel = _state.findChannel(message.params[1]);
    if (channel == NULL)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "403",
                                  nickname,
                                  message.params[1] + " :No such channel")));
        return result;
    }

    const std::string &channelName = channel->getName();
    if (!channel->hasMember(clientFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "442",
                                  nickname,
                                  channelName +
                                      " :You're not on that channel")));
        return result;
    }
    if (!channel->isOperator(clientFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "482",
                                  nickname,
                                  channelName +
                                      " :You're not channel operator")));
        return result;
    }
    if (channel->hasMember(targetFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "443",
                                  nickname,
                                  targetNickname + " " + channelName +
                                      " :is already on channel")));
        return result;
    }

    channel->addInvitation(targetFd);
    result.push_back(OutgoingMessage(
        clientFd,
        ReplyBuilder::numeric("ircserver",
                              "341",
                              nickname,
                              targetNickname + " " + channelName)));

    Client *targetClient = _state.findClient(targetFd);
    const std::string canonicalTarget =
        targetClient != NULL ? targetClient->getNickname() : targetNickname;
    const std::string inviteMessage =
        ":" + client.getPrefix() + " INVITE " + canonicalTarget +
        " :" + channelName + "\r\n";
    result.push_back(OutgoingMessage(targetFd, inviteMessage));

    return result;
}
