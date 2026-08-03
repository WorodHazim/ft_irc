#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleTopic(int clientFd,Client &client,const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric( "ircserver", "451",
                 nickname, ":You have not registered")));
        return (result);
    }

    if (message.params.empty()|| message.params[0].empty())
    {
        result.push_back(OutgoingMessage(clientFd, 
            ReplyBuilder::numeric( "ircserver", "461", 
                nickname, "TOPIC :Not enough parameters")));
        return (result);
    }

    const std::string &channelName =message.params[0];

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
        result.push_back(
            OutgoingMessage(clientFd,
                ReplyBuilder::numeric("ircserver","442", 
                    nickname, channelName + " :You're not on that channel")));
        return (result);
    }

    if (message.params.size() == 1)
    {
        if (channel->getTopic().empty())
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric( "ircserver", "331",
                    nickname, channelName + " :No topic is set")));
        }
        else
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric( "ircserver", "332", 
                    nickname, channelName + " :" + 
                    channel->getTopic())));
        }
        return (result);
    }

    if (channel->isTopicRestricted() && !channel->isOperator(clientFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","482",
                nickname,channelName + " :You're not channel operator")));
        return (result);
    }

    const std::string &newTopic = message.params[1];
    channel->setTopic(newTopic);

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost TOPIC "
        + channelName
        + " :" + newTopic
        + "\r\n";

    const std::set<int> &members = channel->getMembers();
    std::set<int>::const_iterator it;

    for (it = members.begin();it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }
    return (result);
}