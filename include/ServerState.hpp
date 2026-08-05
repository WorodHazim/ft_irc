#ifndef SERVERSTATE_HPP
#define SERVERSTATE_HPP

#include <map>
#include <set>
#include <string>

#include "Channel.hpp"
#include "Client.hpp"

class ServerState
{
private:
    std::map<int, Client> _clients;
    std::map<std::string, Channel> _channels;

    static std::string normalizeName(const std::string &name);

public:
    ServerState();
    ~ServerState();

    bool addClient(int clientFd);
    bool removeClient(int clientFd);
    Client *findClient(int clientFd);

    bool nicknameExists(const std::string &nickname) const;
    Client *findClientByNickname(const std::string &nickname);
    int findClientFdByNickname(const std::string &nickname) const;

    bool addChannel(const std::string &channelName);
    bool removeChannel(const std::string &channelName);
    bool channelExists(const std::string &channelName) const;
    Channel *findChannel(const std::string &channelName);

    std::set<int> removeClientFromAllChannels(int clientFd);
    std::set<int> getSharedClients(int clientFd) const;
};

#endif
