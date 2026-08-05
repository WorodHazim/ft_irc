#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleKick(int clientFd,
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
                                  "KICK :Not enough parameters")));
        return result;
    }

    Channel *channel = _state.findChannel(message.params[0]);
    if (channel == NULL)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "403",
                                  nickname,
                                  message.params[0] + " :No such channel")));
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

    const std::string &targetNickname = message.params[1];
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
    if (!channel->hasMember(targetFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "441",
                                  nickname,
                                  targetNickname + " " + channelName +
                                      " :They aren't on that channel")));
        return result;
    }

    Client *targetClient = _state.findClient(targetFd);
    const std::string canonicalTarget =
        targetClient != NULL ? targetClient->getNickname() : targetNickname;
    const std::string reason =
        message.params.size() > 2 && !message.params[2].empty()
            ? message.params[2]
            : client.getNickname();
    const std::string outgoing =
        ":" + client.getPrefix() + " KICK " + channelName + " " +
        canonicalTarget + " :" + reason + "\r\n";

    const std::set<int> members = channel->getMembers();
    for (std::set<int>::const_iterator it = members.begin();
         it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    channel->removeMember(targetFd);
    if (channel->isEmpty())
        _state.removeChannel(channelName);

    return result;
}
