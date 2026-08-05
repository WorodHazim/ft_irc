#include "CommandRouter.hpp"

CommandResult CommandRouter::handleNotice(int clientFd,
                                          Client &client,
                                          const Message &message)
{
    CommandResult result;

    if (!client.isRegistered() ||
        message.params.size() < 2 ||
        message.params[0].empty() ||
        message.params[1].empty())
        return result;

    const std::string &target = message.params[0];
    const std::string &text = message.params[1];
    const std::string outgoing =
        ":" + client.getNickname() + "!" + client.getUsername() +
        "@localhost NOTICE " + target + " :" + text + "\r\n";

    if (target[0] == '#')
    {
        Channel *channel = _state.findChannel(target);
        if (channel == NULL || !channel->hasMember(clientFd))
            return result;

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
    if (targetFd != -1)
        result.push_back(OutgoingMessage(targetFd, outgoing));

    return result;
}
