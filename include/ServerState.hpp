#ifndef SERVERSTATE_HPP
#define SERVERSTATE_HPP


#include <string>
#include <map>
#include "Client.hpp"
#include "Channel.hpp"
#include <set>


class ServerState
{

    private:
        std::map<int, Client> _clients;
        std::map<std::string, Channel> _channels;
    public:
        ServerState();
        ~ServerState();

        bool addClient(int clientFd);
        bool removeClient(int clientFd);
        Client *findClient(int clientFd);

        bool nicknameExists(const std::string &nickname) const;
        Client *findClientByNickname(const std::string &nickname);

        bool addChannel(const std::string &channelName);
        bool removeChannel(const std::string &channelName);
        bool channelExists(const std::string &channelName) const;
        Channel *findChannel(const std::string &channelName);
        int findClientFdByNickname(const std::string &nickname) const;
        std::set<int> removeClientFromAllChannels(int clientFd);
        std::set<int> getSharedClients(int clientFd) const;
};
#endif