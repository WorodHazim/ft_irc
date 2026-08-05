#include "ServerState.hpp"
#include "Parser.hpp"

ServerState::ServerState()
{
}

ServerState::~ServerState()
{
}

std::string ServerState::normalizeName(const std::string &name)
{
    return Parser::toUpper(name);
}

bool ServerState::addClient(int clientFd)
{
    if (_clients.find(clientFd) != _clients.end())
        return false;

    _clients.insert(std::make_pair(clientFd, Client()));
    return true;
}

bool ServerState::removeClient(int clientFd)
{
    return _clients.erase(clientFd) > 0;
}

Client *ServerState::findClient(int clientFd)
{
    std::map<int, Client>::iterator it = _clients.find(clientFd);
    if (it == _clients.end())
        return NULL;
    return &it->second;
}

bool ServerState::nicknameExists(const std::string &nickname) const
{
    const std::string wanted = normalizeName(nickname);

    for (std::map<int, Client>::const_iterator it = _clients.begin();
         it != _clients.end(); ++it)
    {
        if (normalizeName(it->second.getNickname()) == wanted)
            return true;
    }
    return false;
}

Client *ServerState::findClientByNickname(const std::string &nickname)
{
    const std::string wanted = normalizeName(nickname);

    for (std::map<int, Client>::iterator it = _clients.begin();
         it != _clients.end(); ++it)
    {
        if (normalizeName(it->second.getNickname()) == wanted)
            return &it->second;
    }
    return NULL;
}

int ServerState::findClientFdByNickname(const std::string &nickname) const
{
    const std::string wanted = normalizeName(nickname);

    for (std::map<int, Client>::const_iterator it = _clients.begin();
         it != _clients.end(); ++it)
    {
        if (normalizeName(it->second.getNickname()) == wanted)
            return it->first;
    }
    return -1;
}

bool ServerState::addChannel(const std::string &channelName)
{
    const std::string key = normalizeName(channelName);
    if (_channels.find(key) != _channels.end())
        return false;

    _channels.insert(std::make_pair(key, Channel(channelName)));
    return true;
}

bool ServerState::removeChannel(const std::string &channelName)
{
    return _channels.erase(normalizeName(channelName)) > 0;
}

bool ServerState::channelExists(const std::string &channelName) const
{
    return _channels.find(normalizeName(channelName)) != _channels.end();
}

Channel *ServerState::findChannel(const std::string &channelName)
{
    std::map<std::string, Channel>::iterator it =
        _channels.find(normalizeName(channelName));
    if (it == _channels.end())
        return NULL;
    return &it->second;
}

std::set<int> ServerState::removeClientFromAllChannels(int clientFd)
{
    std::set<int> recipients;
    std::map<std::string, Channel>::iterator it = _channels.begin();

    while (it != _channels.end())
    {
        Channel &channel = it->second;

        if (channel.hasMember(clientFd))
        {
            const std::set<int> &members = channel.getMembers();
            for (std::set<int>::const_iterator memberIt = members.begin();
                 memberIt != members.end(); ++memberIt)
            {
                if (*memberIt != clientFd)
                    recipients.insert(*memberIt);
            }
            channel.removeMember(clientFd);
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

    return recipients;
}

std::set<int> ServerState::getSharedClients(int clientFd) const
{
    std::set<int> recipients;

    for (std::map<std::string, Channel>::const_iterator it =
             _channels.begin();
         it != _channels.end(); ++it)
    {
        if (!it->second.hasMember(clientFd))
            continue;

        const std::set<int> &members = it->second.getMembers();
        recipients.insert(members.begin(), members.end());
    }

    return recipients;
}
