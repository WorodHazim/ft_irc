#include <iostream>
#include "Parser.hpp"

static void dump(const Message& m)
{
    std::cout << "    prefix : [" << m.prefix << "]\n";
    std::cout << "    command: [" << m.command << "]\n";
    for (std::vector<std::string>::size_type i = 0; i < m.params.size(); ++i)
        std::cout << "    param " << i << " : [" << m.params[i] << "]\n";
    if (m.params.empty())
        std::cout << "    (no params)\n";
}

// Simulates a recv(): append a chunk, then drain every complete line.
static void feed(std::string& buf, const std::string& chunk)
{
    buf += chunk;
    std::string line;
    while (Parser::extractLine(buf, line))
    {
        Message m = Parser::parseLine(line);
        m.command = Parser::toUpper(m.command);
        if (m.empty())
        {
            std::cout << "== [empty line -> ignored]\n";
            continue;
        }
        std::cout << "== complete line: [" << line << "]\n";
        dump(m);
    }
}

int main()
{
    std::cout << "--- fragmentation test (nc -C, ctrl+D between parts) ---\n";
    std::string buf;
    feed(buf, "com");   // no '\n' yet -> nothing emitted
    feed(buf, "man");   // still nothing
    feed(buf, "d\n");   // now "command" is complete
    std::cout << "  leftover buffer: [" << buf << "]\n\n";

    std::cout << "--- typical IRC lines (all in one recv) ---\n";
    std::string buf2;
    feed(buf2,
        "PASS secret\r\n"
        "NICK aymane\r\n"
        "USER guest 0 * :Real Name\r\n"
        "JOIN #42 mykey\r\n"
        "PRIVMSG #42 :hello, world with spaces\r\n"
        "MODE #42 +o someuser\r\n"
        ":nick!user@host PRIVMSG #42 :prefixed line\r\n"
        "\r\n"                              // empty -> ignored
        "  ping   :  weird   spacing  \r\n" // leading spaces, lowercase cmd, spacey trailing
        "TOPIC #42 :\r\n");                 // trailing param present but empty

    return 0;
}
