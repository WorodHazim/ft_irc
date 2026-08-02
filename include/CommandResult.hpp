#ifndef COMMANDRESULT_HPP
#define COMMANDRESULT_HPP

#include <string>
#include <vector>

struct OutgoingMessage
{
    int targetFd;
    std::string data;

    OutgoingMessage(int fd, const std::string &message)
        : targetFd(fd), data(message)
    {
    }
};

typedef std::vector<OutgoingMessage> CommandResult;

#endif