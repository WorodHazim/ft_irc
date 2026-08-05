#include "Server.hpp"
#include "Client.hpp"
#include "Message.hpp"
#include "Parser.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

Server::Server(int port, const std::string &password)
    : _port(port),
      _password(password),
      _serverFd(-1),
      _state(),
      _router(password, _state)
{
}

Server::~Server()
{
    for (std::size_t i = 1; i < _pollFds.size(); ++i)
    {
        if (_pollFds[i].fd >= 0)
            close(_pollFds[i].fd);
    }

    if (_serverFd >= 0)
        close(_serverFd);
}

int Server::getPort() const
{
    return _port;
}

int Server::getServerFd() const
{
    return _serverFd;
}

const std::string &Server::getPassword() const
{
    return _password;
}

int Server::initSocket()
{
    _serverFd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    return (_serverFd != -1);
}

int Server::setSocketOptions()
{
    int enable = 1;

    if (_serverFd < 0)
        return 0;

    return (setsockopt(_serverFd,
                       SOL_SOCKET,
                       SO_REUSEADDR,
                       &enable,
                       sizeof(enable)) != -1);
}

int Server::bindSocket()
{
    struct sockaddr_in address;

    if (_serverFd < 0)
        return 0;

    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(_port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    return (bind(_serverFd,
                 reinterpret_cast<struct sockaddr *>(&address),
                 sizeof(address)) != -1);
}

int Server::listenSocket()
{
    if (_serverFd < 0)
        return 0;

    return (listen(_serverFd, SOMAXCONN) != -1);
}

int Server::setNonBlocking()
{
    if (_serverFd < 0)
        return 0;

    return (fcntl(_serverFd, F_SETFL, O_NONBLOCK) != -1);
}

int Server::setupPoll()
{
    struct pollfd serverPollFd;

    if (_serverFd < 0 || !_pollFds.empty())
        return 0;

    std::memset(&serverPollFd, 0, sizeof(serverPollFd));
    serverPollFd.fd = _serverFd;
    serverPollFd.events = POLLIN;
    _pollFds.push_back(serverPollFd);
    return 1;
}

int Server::acceptClient()
{
    int clientFd = accept(_serverFd, NULL, NULL);

    if (clientFd == -1)
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
            return 1;
        return 0;
    }

    if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == -1)
    {
        close(clientFd);
        return 0;
    }

    struct pollfd clientPollFd;
    std::memset(&clientPollFd, 0, sizeof(clientPollFd));
    clientPollFd.fd = clientFd;
    clientPollFd.events = POLLIN;

    _pollFds.push_back(clientPollFd);
    _inputBuffers.insert(std::make_pair(clientFd, std::string()));
    _outputBuffers.insert(std::make_pair(clientFd, std::string()));

    if (!_state.addClient(clientFd))
    {
        _inputBuffers.erase(clientFd);
        _outputBuffers.erase(clientFd);
        _pollFds.pop_back();
        close(clientFd);
        return 0;
    }

    std::cout << "Client connected. FD: " << clientFd << std::endl;
    return 1;
}

bool Server::findPollIndex(int clientFd, std::size_t &index) const
{
    for (std::size_t i = 1; i < _pollFds.size(); ++i)
    {
        if (_pollFds[i].fd == clientFd)
        {
            index = i;
            return true;
        }
    }
    return false;
}

void Server::closeClientSocket(std::size_t index)
{
    if (index == 0 || index >= _pollFds.size())
        return;

    int clientFd = _pollFds[index].fd;

    if (clientFd >= 0)
        close(clientFd);

    _inputBuffers.erase(clientFd);
    _outputBuffers.erase(clientFd);
    _pollFds.erase(_pollFds.begin() + index);

    std::cout << "Client disconnected. FD: " << clientFd << std::endl;
}

void Server::discardClientByFd(int clientFd)
{
    std::size_t index;

    _state.removeClientFromAllChannels(clientFd);
    _state.removeClient(clientFd);

    if (findPollIndex(clientFd, index))
        closeClientSocket(index);
}

void Server::dispatchCommandResult(const CommandResult &result)
{
    std::vector<int> overflowedClients;

    for (CommandResult::const_iterator it = result.begin();
         it != result.end(); ++it)
    {
        if (!queueClientOutput(it->targetFd, it->data))
            overflowedClients.push_back(it->targetFd);
    }

    for (std::vector<int>::const_iterator it = overflowedClients.begin();
         it != overflowedClients.end(); ++it)
    {
        std::size_t index;
        if (findPollIndex(*it, index))
            discardClientByFd(*it);
    }
}

int Server::disconnectClient(std::size_t index,
                             const std::string &reason,
                             bool announce)
{
    if (index == 0 || index >= _pollFds.size())
        return 2;

    const int clientFd = _pollFds[index].fd;
    Client *client = _state.findClient(clientFd);

    if (announce && client != NULL)
    {
        Message quitMessage;
        quitMessage.command = "QUIT";
        quitMessage.params.push_back(reason);
        CommandResult result = _router.handleQuit(clientFd,
                                                   *client,
                                                   quitMessage);
        dispatchCommandResult(result);
    }
    else
    {
        _state.removeClientFromAllChannels(clientFd);
        _state.removeClient(clientFd);
    }

    std::size_t currentIndex;
    if (findPollIndex(clientFd, currentIndex))
        closeClientSocket(currentIndex);

    return 2;
}

int Server::receiveClientData(std::size_t index)
{
    char buffer[4096];
    const int clientFd = _pollFds[index].fd;
    const ssize_t bytesRead = recv(clientFd, buffer, sizeof(buffer), 0);

    if (bytesRead > 0)
    {
        std::map<int, std::string>::iterator inputIt =
            _inputBuffers.find(clientFd);

        if (inputIt == _inputBuffers.end())
            return disconnectClient(index, "Internal state error", false);

        inputIt->second.append(buffer,
                               static_cast<std::size_t>(bytesRead));

        if (inputIt->second.size() >
            static_cast<std::size_t>(MAX_INPUT_BUFFER))
        {
            std::cerr << "Input buffer limit exceeded for FD "
                      << clientFd << std::endl;
            return disconnectClient(index,
                                    "Input buffer limit exceeded",
                                    true);
        }

        return processClientBuffer(index);
    }

    if (bytesRead == 0)
        return disconnectClient(index, "Connection closed", true);

    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
        return 1;

    return disconnectClient(index, "Read error", true);
}

int Server::processClientBuffer(std::size_t index)
{
    if (index >= _pollFds.size())
        return 2;

    const int clientFd = _pollFds[index].fd;
    std::map<int, std::string>::iterator inputIt =
        _inputBuffers.find(clientFd);

    if (inputIt == _inputBuffers.end())
        return disconnectClient(index, "Internal state error", false);

    std::string line;
    while (Parser::extractLine(inputIt->second, line))
    {
        if (line.size() > static_cast<std::size_t>(MAX_IRC_LINE))
            return disconnectClient(index, "IRC line too long", true);

        Message message = Parser::parseLine(line);
        if (message.empty())
            continue;

        Client *client = _state.findClient(clientFd);
        if (client == NULL)
            return disconnectClient(index, "Internal state error", false);

        CommandResult result = _router.route(clientFd, *client, message);
        dispatchCommandResult(result);

        if (message.command == "QUIT")
        {
            std::size_t currentIndex;
            if (findPollIndex(clientFd, currentIndex))
                closeClientSocket(currentIndex);
            return 2;
        }

        std::size_t currentIndex;
        if (!findPollIndex(clientFd, currentIndex))
            return 2;

        index = currentIndex;
        inputIt = _inputBuffers.find(clientFd);
        if (inputIt == _inputBuffers.end())
            return 2;
    }

    return 1;
}

int Server::queueClientOutput(int clientFd, const std::string &data)
{
    std::map<int, std::string>::iterator outputIt =
        _outputBuffers.find(clientFd);

    if (outputIt == _outputBuffers.end())
        return 1;

    std::string &output = outputIt->second;

    if (data.size() > static_cast<std::size_t>(MAX_OUTPUT_BUFFER) ||
        output.size() >
            static_cast<std::size_t>(MAX_OUTPUT_BUFFER) - data.size())
    {
        std::cerr << "Output buffer limit exceeded for FD "
                  << clientFd << std::endl;
        return 0;
    }

    output += data;

    std::size_t index;
    if (findPollIndex(clientFd, index))
        _pollFds[index].events |= POLLOUT;

    return 1;
}

int Server::sendClientData(std::size_t index)
{
    const int clientFd = _pollFds[index].fd;
    std::map<int, std::string>::iterator outputIt =
        _outputBuffers.find(clientFd);

    if (outputIt == _outputBuffers.end())
        return disconnectClient(index, "Internal state error", false);

    std::string &output = outputIt->second;
    if (output.empty())
    {
        _pollFds[index].events &= ~POLLOUT;
        return 1;
    }

    const ssize_t bytesSent = send(clientFd,
                                   output.c_str(),
                                   output.size(),
                                   0);

    if (bytesSent > 0)
    {
        output.erase(0, static_cast<std::size_t>(bytesSent));
        if (output.empty())
            _pollFds[index].events &= ~POLLOUT;
        return 1;
    }

    if (bytesSent == 0)
        return disconnectClient(index, "Connection closed", true);

    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
        return 1;

    return disconnectClient(index, "Write error", true);
}

int Server::runEventLoop()
{
    if (_pollFds.empty())
        return 0;

    while (true)
    {
        const int result = poll(&_pollFds[0],
                                static_cast<nfds_t>(_pollFds.size()),
                                -1);

        if (result == -1)
        {
            if (errno == EINTR)
                continue;
            return 0;
        }

        if (_pollFds[0].revents & (POLLERR | POLLHUP | POLLNVAL))
            return 0;

        if (_pollFds[0].revents & POLLIN)
        {
            if (!acceptClient())
                return 0;
        }

        std::size_t i = 1;
        while (i < _pollFds.size())
        {
            if (_pollFds[i].revents & POLLIN)
            {
                const int status = receiveClientData(i);
                if (status == 2)
                    continue;
                if (status == 0)
                    return 0;
            }

            if (i >= _pollFds.size())
                break;

            if (_pollFds[i].revents & (POLLERR | POLLHUP | POLLNVAL))
            {
                disconnectClient(i, "Connection lost", true);
                continue;
            }

            if (_pollFds[i].revents & POLLOUT)
            {
                const int status = sendClientData(i);
                if (status == 2)
                    continue;
                if (status == 0)
                    return 0;
            }

            ++i;
        }
    }
}
