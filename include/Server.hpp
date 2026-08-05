#ifndef SERVER_HPP
#define SERVER_HPP

#include <map>
#include <string>
#include <vector>
#include <poll.h>

#include "CommandResult.hpp"
#include "CommandRouter.hpp"
#include "ServerState.hpp"

class Server
{
private:
    enum
    {
        MAX_INPUT_BUFFER = 8192,
        MAX_OUTPUT_BUFFER = 65536,
        MAX_IRC_LINE = 4096
    };

    int                        _port;
    std::string                _password;
    int                        _serverFd;
    std::vector<struct pollfd> _pollFds;
    std::map<int, std::string> _inputBuffers;
    std::map<int, std::string> _outputBuffers;
    ServerState                _state;
    CommandRouter              _router;

    int  acceptClient();
    int  receiveClientData(std::size_t index);
    int  sendClientData(std::size_t index);
    int  processClientBuffer(std::size_t index);
    int  queueClientOutput(int clientFd, const std::string &data);
    void dispatchCommandResult(const CommandResult &result);

    bool findPollIndex(int clientFd, std::size_t &index) const;
    void closeClientSocket(std::size_t index);
    int  disconnectClient(std::size_t index,
                          const std::string &reason,
                          bool announce);
    void discardClientByFd(int clientFd);

public:
    Server(int port, const std::string &password);
    ~Server();

    int getPort() const;
    int getServerFd() const;
    const std::string &getPassword() const;

    int initSocket();
    int setSocketOptions();
    int bindSocket();
    int listenSocket();
    int setNonBlocking();
    int setupPoll();
    int runEventLoop();
};

#endif
