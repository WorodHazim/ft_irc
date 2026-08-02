#ifndef COMMANDROUTER_HPP
#define COMMANDROUTER_HPP

#include <string>
#include "Client.hpp"
#include "Message.hpp"
#include "ServerState.hpp"
#include "CommandResult.hpp"

class CommandRouter
{
    private:
        std::string _serverPassword;
        ServerState &_state;

        std::string handlePing(const std::string &token);
        std::string handlePass(Client &client,
                    const std::string &password);
       CommandResult handleNick(int clientFd, Client &client,
         const std::string &nickname);
        
        std::string handleUser(Client &client,
                     const Message &message);
       CommandResult handleJoin(int clientFd, Client &client,
            const Message &message);
        CommandResult handlePrivmsg( int clientFd, Client &client,
             const Message &message);
        CommandResult handleTopic(int clientFd, Client &client,
            const Message &message);
        CommandResult handleInvite(int clientFd,Client &client,
            const Message &message);
        CommandResult handleKick(int clientFd, Client &client, 
            const Message &message);
        CommandResult handleMode(int clientFd,Client &client,
            const Message &message);
        CommandResult handlePart( int clientFd, Client &client, 
            const Message &message);
    public:
        CommandRouter(const std::string &serverPassword,
                ServerState &state);
        ~CommandRouter();

        CommandResult route(int clientFD ,Client &client, 
            const Message &message);
        CommandResult handleQuit( int clientFd, Client &client,
             const Message &message);
};

typedef std::vector<OutgoingMessage> CommandResult;

#endif