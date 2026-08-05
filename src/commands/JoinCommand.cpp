#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleJoin(int clientFd,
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
                                  "JOIN :Not enough parameters")));
        return result;
    }

    const std::string &requestedName = message.params[0];
    if (requestedName[0] != '#')
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "403",
                                  nickname,
                                  requestedName + " :No such channel")));
        return result;
    }

    Channel *channel = _state.findChannel(requestedName);
    if (channel == NULL)
    {
        _state.addChannel(requestedName);
        channel = _state.findChannel(requestedName);
    }
    if (channel == NULL || channel->hasMember(clientFd))
        return result;

    const std::string &channelName = channel->getName();

    if (channel->isInviteOnly() && !channel->isInvited(clientFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "473",
                                  nickname,
                                  channelName +
                                      " :Cannot join channel (+i)")));
        return result;
    }

    if (channel->hasKey())
    {
        const std::string givenKey =
            message.params.size() > 1 ? message.params[1] : "";
        if (givenKey != channel->getKey())
        {
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric("ircserver",
                                      "475",
                                      nickname,
                                      channelName +
                                          " :Cannot join channel (+k)")));
            return result;
        }
    }

    if (channel->hasUserLimit() &&
        channel->getMemberCount() >= channel->getUserLimit())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "471",
                                  nickname,
                                  channelName +
                                      " :Cannot join channel (+l)")));
        return result;
    }

    const bool firstMember = channel->isEmpty();
    channel->addMember(clientFd);
    if (firstMember)
        channel->addOperator(clientFd);
    channel->removeInvitation(clientFd);

    const std::string joinMessage =
        ":" + client.getPrefix() + " JOIN :" + channelName + "\r\n";
    const std::set<int> &members = channel->getMembers();

    for (std::set<int>::const_iterator it = members.begin();
         it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, joinMessage));
    }

    if (channel->getTopic().empty())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "331",
                                  nickname,
                                  channelName + " :No topic is set")));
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

    std::string names;
    for (std::set<int>::const_iterator it = members.begin();
         it != members.end(); ++it)
    {
        Client *member = _state.findClient(*it);
        if (member == NULL)
            continue;
        if (!names.empty())
            names += " ";
        if (channel->isOperator(*it))
            names += "@";
        names += member->getNickname();
    }

    result.push_back(OutgoingMessage(
        clientFd,
        ReplyBuilder::numeric("ircserver",
                              "353",
                              nickname,
                              "= " + channelName + " :" + names)));
    result.push_back(OutgoingMessage(
        clientFd,
        ReplyBuilder::numeric("ircserver",
                              "366",
                              nickname,
                              channelName + " :End of /NAMES list")));

    return result;
}
