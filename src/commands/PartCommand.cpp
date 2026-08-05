#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handlePart(int clientFd,
                                        Client &client,
                                        const Message &message)
{
    CommandResult result;
    const std::string nickname = client.getNickname();

    if (message.params.empty() || message.params[0].empty())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "461",
                                  nickname,
                                  "PART :Not enough parameters")));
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

    const std::string reason =
        message.params.size() > 1 && !message.params[1].empty()
            ? message.params[1]
            : client.getNickname();
    const std::string outgoing =
        ":" + client.getPrefix() + " PART " + channelName +
        " :" + reason + "\r\n";

    const std::set<int> members = channel->getMembers();
    for (std::set<int>::const_iterator it = members.begin();
         it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    channel->removeMember(clientFd);
    if (channel->isEmpty())
        _state.removeChannel(channelName);

    return result;
}
