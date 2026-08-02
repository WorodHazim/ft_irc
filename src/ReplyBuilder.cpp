#include "ReplyBuilder.hpp"

std::string ReplyBuilder::numeric(const std::string &serverName,
            const std::string &code, const std::string &nickname,
            const std::string &message)
{
    return (":" + serverName + " " + code + " "
            + nickname + " " + message + "\r\n");
}

std::string ReplyBuilder::noSuchNick(const std::string &serverName,
            const std::string &nickname,const std::string &target)
{
    return(numeric(serverName, "401", nickname,
        target + " :No such nick/channel"));
}