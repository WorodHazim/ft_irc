#include "CommandRouter.hpp"

CommandResult CommandRouter::handleQuit(int clientFd,
                                        Client &client,
                                        const Message &message)
{
    CommandResult result;
    const std::string reason =
        !message.params.empty() && !message.params[0].empty()
            ? message.params[0]
            : "Client Quit";
    const std::string outgoing =
        ":" + client.getPrefix() + " QUIT :" + reason + "\r\n";

    const std::set<int> recipients =
        _state.removeClientFromAllChannels(clientFd);
    for (std::set<int>::const_iterator it = recipients.begin();
         it != recipients.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    _state.removeClient(clientFd);
    return result;
}
