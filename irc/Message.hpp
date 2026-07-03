#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include <string>
#include <vector>

// One fully parsed IRC line.
//
// Grammar we care about (from RFC 1459 / 2812), simplified:
//   [':' prefix SPACE] command [params] CRLF
//   params = zero or more "middle" words, then an optional "trailing"
//            param introduced by ':' that may contain spaces.
//
// Example: ":nick!user@host PRIVMSG #42 :hello world"
//   prefix  = "nick!user@host"
//   command = "PRIVMSG"
//   params  = ["#42", "hello world"]
struct Message
{
    std::string               prefix;   // without the leading ':', empty if none
    std::string               command;  // e.g. "NICK", "PRIVMSG", "JOIN"
    std::vector<std::string>  params;   // ordered; last element may be a trailing param

    bool empty() const { return command.empty(); }
};

#endif
