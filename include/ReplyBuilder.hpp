#ifndef REPLYBUILDER_HPP
#define REPLYBUILDER_HPP

#include <string>

class ReplyBuilder
{
    public:
        static std::string numeric( const std::string &serverName,
            const std::string &code, const std::string &nickname,
            const std::string &message);

        static std::string noSuchNick( const std::string &serverName,
            const std::string &nickname,const std::string &target);
};

#endif