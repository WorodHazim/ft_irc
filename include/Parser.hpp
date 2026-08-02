#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include "Message.hpp"

namespace Parser
{
    // AGGREGATION.
    // Pulls one complete line out of 'buffer'. A line ends at the first '\n';
    // a single trailing '\r' before it (the CR of a CRLF) is stripped.
    //
    // Returns true and fills 'line' (delimiters removed) when a full line is
    // ready, erasing it from 'buffer'. Returns false when only a partial line
    // is buffered so far, leaving 'buffer' untouched. Call it in a loop.
    bool extractLine(std::string& buffer, std::string& line);

    // TOKENIZING.
    // Splits one raw IRC line into prefix / command / params. Tolerant of
    // extra spaces between tokens. An empty or spaces-only line yields a
    // Message whose command is empty (msg.empty() == true) -> caller ignores it.
    Message parseLine(const std::string& line);

    // IRC commands are case-insensitive; uppercase before dispatching.
    std::string toUpper(const std::string& s);
}

#endif
