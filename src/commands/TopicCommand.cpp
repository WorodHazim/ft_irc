#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleTopic(int clientFd,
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
                                  "TOPIC :Not enough parameters")));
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

    if (message.params.size() == 1)
    {
        if (channel->getTopic().empty())
        {
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric("ircserver",
                                      "331",
                                      nickname,
                                      channelName +
                                          " :No topic is set")));
        }
        else
        {
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric("ircserver",
                                      "332",
                                      nickname,
                                      channelName + " :" +
                                          channel->getTopic())));
        }
        return result;
    }

    if (channel->isTopicRestricted() &&
        !channel->isOperator(clientFd))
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

    channel->setTopic(message.params[1]);
    const std::string outgoing =
        ":" + client.getPrefix() + " TOPIC " + channelName +
        " :" + message.params[1] + "\r\n";

    const std::set<int> &members = channel->getMembers();
    for (std::set<int>::const_iterator it = members.begin();
         it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    return result;
}
