#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

CommandResult CommandRouter::handleQuit(int clientFd,Client &client,
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";
    std::string username = "unknown";
    std::string reason = "Client Quit";

    if (client.hasNickname())
        nickname = client.getNickname();
    if (client.hasUserInfo())
        username = client.getUsername();
    if (!message.params.empty() && !message.params[0].empty())
    {
        reason = message.params[0];
    }

    std::string outgoing =
        ":" + nickname
        + "!" + username
        + "@localhost QUIT :"
        + reason
        + "\r\n";

    std::set<int> recipients = _state.removeClientFromAllChannels(clientFd);

    std::set<int>::const_iterator it;
    for (it = recipients.begin(); it != recipients.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }
    _state.removeClient(clientFd);
    return (result);
}