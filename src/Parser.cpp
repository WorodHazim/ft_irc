#include "Parser.hpp"

namespace Parser
{

bool extractLine(std::string& buffer, std::string& line)
{
    std::string::size_type pos = buffer.find('\n');
    if (pos == std::string::npos)
        return false;

    line = buffer.substr(0, pos);   // everything before the '\n'
    buffer.erase(0, pos + 1);       // drop the consumed part (incl. '\n')

    // Strip the CR of a CRLF pair. A bare '\n' (like nc sends) has no CR,
    // so this is a no-op there.
    if (!line.empty() && line[line.size() - 1] == '\r')
        line.erase(line.size() - 1);

    return true;
}

Message parseLine(const std::string& line)
{
    Message                       msg;
    std::string::size_type        i = 0;
    const std::string::size_type  len = line.size();

    // Lenient: skip any leading spaces.
    while (i < len && line[i] == ' ')
        ++i;

    // Optional prefix: only when ':' is the very first non-space char.
    if (i < len && line[i] == ':')
    {
        ++i; // consume ':'
        std::string::size_type start = i;
        while (i < len && line[i] != ' ')
            ++i;
        msg.prefix = line.substr(start, i - start);
        while (i < len && line[i] == ' ')
            ++i;
    }

    // Command: the next word.
    {
        std::string::size_type start = i;
        while (i < len && line[i] != ' ')
            ++i;
        msg.command = line.substr(start, i - start);
        while (i < len && line[i] == ' ')
            ++i;
    }

    // Params: successive "middle" words until a ':' introduces the trailing
    // param, which grabs the rest of the line verbatim (spaces included).
    while (i < len)
    {
        if (line[i] == ':')
        {
            msg.params.push_back(line.substr(i + 1)); // may be empty (":" alone)
            break;
        }
        std::string::size_type start = i;
        while (i < len && line[i] != ' ')
            ++i;
        msg.params.push_back(line.substr(start, i - start));
        while (i < len && line[i] == ' ')
            ++i;
    }

    msg.command = toUpper(msg.command);
    return msg;
}

std::string toUpper(const std::string& s)
{
    std::string out(s);
    for (std::string::size_type i = 0; i < out.size(); ++i)
    {
        if (out[i] >= 'a' && out[i] <= 'z')
            out[i] = static_cast<char>(out[i] - 'a' + 'A');
    }
    return out;
}

} // namespace Parser
