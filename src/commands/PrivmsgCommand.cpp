#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handlePrivmsg(int clientFd,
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
                                  "411",
                                  nickname,
                                  ":No recipient given (PRIVMSG)")));
        return result;
    }

    if (message.params.size() < 2 || message.params[1].empty())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "412",
                                  nickname,
                                  ":No text to send")));
        return result;
    }

    const std::string &target = message.params[0];
    const std::string &text = message.params[1];

    if (target[0] == '#')
    {
        Channel *channel = _state.findChannel(target);
        if (channel == NULL)
        {
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::noSuchNick("ircserver", nickname, target)));
            return result;
        }
        if (!channel->hasMember(clientFd))
        {
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric("ircserver",
                                      "404",
                                      nickname,
                                      channel->getName() +
                                          " :Cannot send to channel")));
            return result;
        }

        const std::string outgoing =
            ":" + client.getPrefix() + " PRIVMSG " +
            channel->getName() + " :" + text + "\r\n";
        const std::set<int> &members = channel->getMembers();

        for (std::set<int>::const_iterator it = members.begin();
             it != members.end(); ++it)
        {
            if (*it != clientFd)
                result.push_back(OutgoingMessage(*it, outgoing));
        }
        return result;
    }

    const int targetFd = _state.findClientFdByNickname(target);
    if (targetFd == -1)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::noSuchNick("ircserver", nickname, target)));
        return result;
    }

    Client *targetClient = _state.findClient(targetFd);
    const std::string targetName =
        targetClient != NULL ? targetClient->getNickname() : target;
    const std::string outgoing =
        ":" + client.getPrefix() + " PRIVMSG " + targetName +
        " :" + text + "\r\n";

    result.push_back(OutgoingMessage(targetFd, outgoing));
    return result;
}
