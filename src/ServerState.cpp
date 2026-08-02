#include "ServerState.hpp"

ServerState::ServerState()
{
}

ServerState::~ServerState()
{
}

bool ServerState::addClient(int clientFd)
{
    if (_clients.find(clientFd) != _clients.end())
        return (false);

    _clients.insert(std::make_pair(clientFd, Client()));
    return (true);
}

bool ServerState::removeClient(int clientFd)
{
    return (_clients.erase(clientFd) > 0);
}

Client *ServerState::findClient(int clientFd)
{
    std::map<int, Client>::iterator it;

    it = _clients.find(clientFd);

    if (it == _clients.end())
        return (0);

    return (&it->second);
}

bool ServerState::nicknameExists(
    const std::string &nickname) const
{
    std::map<int, Client>::const_iterator it;

    for (it = _clients.begin(); it != _clients.end(); ++it)
    {
        if (it->second.getNickname() == nickname)
            return (true);
    }

    return (false);
}

Client *ServerState::findClientByNickname(
    const std::string &nickname)
{
    std::map<int, Client>::iterator it;

    for (it = _clients.begin(); it != _clients.end(); ++it)
    {
        if (it->second.getNickname() == nickname)
            return (&it->second);
    }

    return (0);
}

bool ServerState::addChannel(const std::string &channelName)
{
    if(_channels.find(channelName) != _channels.end())
        return (false);

    _channels.insert(std::make_pair(channelName, Channel(channelName)));
        return(true);
}

bool ServerState::removeChannel(const std::string &channelName)
{
    return(_channels.erase(channelName) > 0);
}

bool ServerState::channelExists(const std::string &channelName) const
{
    return (_channels.find(channelName) != _channels.end());
}

Channel *ServerState::findChannel(const std::string &channelName)
{
    std::map<std::string, Channel>::iterator it;
    it = _channels.find(channelName);
    if(it == _channels.end())
        return(0);
    return(&it->second);
}
int ServerState::findClientFdByNickname(const std::string &nickname) const
{
    std::map<int, Client>::const_iterator it;

    for (it = _clients.begin();it != _clients.end(); ++it)
    {
        if (it->second.getNickname() == nickname)
            return (it->first);
    }
    return (-1);
}
std::set<int> ServerState::removeClientFromAllChannels(int clientFd)
{
    std::set<int> recipients;
    std::map<std::string, Channel>::iterator it;

    it = _channels.begin();

    while (it != _channels.end())
    {
        Channel &channel = it->second;

        if (channel.hasMember(clientFd))
        {
            const std::set<int> &members =
                channel.getMembers();

            std::set<int>::const_iterator memberIt;

            for (memberIt = members.begin();
                 memberIt != members.end();
                 ++memberIt)
            {
                if (*memberIt != clientFd)
                    recipients.insert(*memberIt);
            }

            channel.removeMember(clientFd);
            channel.removeOperator(clientFd);
            channel.removeInvitation(clientFd);
        }

        if (channel.isEmpty())
        {
            std::map<std::string, Channel>::iterator toDelete = it;
            ++it;
            _channels.erase(toDelete);
        }
        else
        {
            ++it;
        }
    }

    return (recipients);
}
std::set<int> ServerState::getSharedClients(
    int clientFd) const
{
    std::set<int> recipients;
    std::map<std::string, Channel>::const_iterator it;

    for (it = _channels.begin();
         it != _channels.end();
         ++it)
    {
        if (!it->second.hasMember(clientFd))
            continue;

        const std::set<int> &members =
            it->second.getMembers();

        recipients.insert(
            members.begin(),
            members.end()
        );
    }

    return (recipients);
}