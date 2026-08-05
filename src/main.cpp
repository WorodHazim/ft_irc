#include "Server.hpp"

#include <csignal>
#include <exception>
#include <iostream>

static bool isNumber(const char *text)
{
    if (text == NULL || text[0] == '\0')
        return false;

    for (int i = 0; text[i] != '\0'; ++i)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;
    }
    return true;
}

static bool convertPort(const char *text, int &port)
{
    port = 0;

    for (int i = 0; text[i] != '\0'; ++i)
    {
        const int digit = text[i] - '0';
        if (port > (65535 - digit) / 10)
            return false;
        port = port * 10 + digit;
    }

    return (port >= 1 && port <= 65535);
}

static int runServer(int argc, char **argv)
{
    if (argc != 3)
    {
        std::cerr << "Error: usage: ./ircserv <port> <password>"
                  << std::endl;
        return 1;
    }

    if (!isNumber(argv[1]))
    {
        std::cerr << "Error: port must contain digits only."
                  << std::endl;
        return 1;
    }

    if (argv[2][0] == '\0')
    {
        std::cerr << "Error: password cannot be empty."
                  << std::endl;
        return 1;
    }

    int port;
    if (!convertPort(argv[1], port))
    {
        std::cerr << "Error: port must be between 1 and 65535."
                  << std::endl;
        return 1;
    }

    Server server(port, argv[2]);

    if (!server.initSocket())
    {
        std::cerr << "Error: failed to create server socket."
                  << std::endl;
        return 1;
    }
    if (!server.setSocketOptions())
    {
        std::cerr << "Error: failed to set socket options."
                  << std::endl;
        return 1;
    }
    if (!server.bindSocket())
    {
        std::cerr << "Error: failed to bind socket to port "
                  << server.getPort() << "." << std::endl;
        return 1;
    }
    if (!server.listenSocket())
    {
        std::cerr << "Error: failed to listen on server socket."
                  << std::endl;
        return 1;
    }
    if (!server.setNonBlocking())
    {
        std::cerr << "Error: failed to set server socket as non-blocking."
                  << std::endl;
        return 1;
    }
    if (!server.setupPoll())
    {
        std::cerr << "Error: failed to add server socket to poll."
                  << std::endl;
        return 1;
    }

    std::cout << "IRC server listening on port "
              << server.getPort() << "." << std::endl;

    if (!server.runEventLoop())
    {
        std::cerr << "Error: server event loop failed."
                  << std::endl;
        return 1;
    }

    return 0;
}

int main(int argc, char **argv)
{
    std::signal(SIGPIPE, SIG_IGN);

    try
    {
        return runServer(argc, argv);
    }
    catch (const std::exception &error)
    {
        std::cerr << "Fatal error: " << error.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "Fatal error: unknown exception." << std::endl;
    }

    return 1;
}
