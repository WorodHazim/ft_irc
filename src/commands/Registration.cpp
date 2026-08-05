#include "CommandRouter.hpp"
#include "Parser.hpp"
#include "ReplyBuilder.hpp"

static bool isValidNickname(const std::string &nickname)
{
    if (nickname.empty())
        return false;

    const char first = nickname[0];
    if (!((first >= 'A' && first <= 'Z') ||
          (first >= 'a' && first <= 'z') ||
          first == '_' || first == '[' || first == ']' ||
          first == '\\' || first == '`' || first == '^' || first == '{' ||
          first == '|' || first == '}'))
        return false;

    for (std::string::size_type i = 1; i < nickname.size(); ++i)
    {
        const char c = nickname[i];
        if (!((c >= 'A' && c <= 'Z') ||
              (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') ||
              c == '-' || c == '_' || c == '[' || c == ']' ||
              c == '\\' || c == '`' || c == '^' || c == '{' ||
              c == '|' || c == '}'))
            return false;
    }

    return true;
}

std::string CommandRouter::handlePing(const std::string &token)
{
    if (token.empty())
        return ReplyBuilder::numeric("ircserver",
                                     "409",
                                     "*",
                                     ":No origin specified");
    return "PONG :" + token + "\r\n";
}

std::string CommandRouter::handlePass(Client &client,
                                      const std::string &password)
{
    const std::string nickname =
        client.hasNickname() ? client.getNickname() : "*";

    if (client.isRegistered())
    {
        return ReplyBuilder::numeric("ircserver",
                                     "462",
                                     nickname,
                                     ":You may not reregister");
    }
    if (password.empty())
    {
        return ReplyBuilder::numeric("ircserver",
                                     "461",
                                     nickname,
                                     "PASS :Not enough parameters");
    }
    if (password != _serverPassword)
    {
        return ReplyBuilder::numeric("ircserver",
                                     "464",
                                     nickname,
                                     ":Password incorrect");
    }

    client.setPasswordAccepted(true);
    return "";
}

CommandResult CommandRouter::handleNick(int clientFd,
                                        Client &client,
                                        const std::string &nickname)
{
    CommandResult result;
    std::string oldNickname = "*";

    if (client.hasNickname())
        oldNickname = client.getNickname();

    if (nickname.empty())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "431",
                                  oldNickname,
                                  ":No nickname given")));
        return result;
    }

    if (!isValidNickname(nickname))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "432",
                                  oldNickname,
                                  nickname + " :Erroneous nickname")));
        return result;
    }

    Client *owner = _state.findClientByNickname(nickname);
    if (owner != NULL && owner != &client)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "433",
                                  oldNickname,
                                  nickname + " :Nickname is already in use")));
        return result;
    }

    client.setNickname(nickname);
    if (oldNickname == "*")
        return result;

    const std::string username =
        client.hasUserInfo() ? client.getUsername() : "unknown";
    const std::string outgoing =
        ":" + oldNickname + "!" + username +
        "@localhost NICK :" + nickname + "\r\n";

    std::set<int> recipients = _state.getSharedClients(clientFd);
    recipients.insert(clientFd);

    for (std::set<int>::const_iterator it = recipients.begin();
         it != recipients.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    return result;
}

std::string CommandRouter::handleUser(Client &client,
                                      const Message &message)
{
    const std::string nickname =
        client.hasNickname() ? client.getNickname() : "*";

    if (message.params.size() < 4)
    {
        return ReplyBuilder::numeric("ircserver",
                                     "461",
                                     nickname,
                                     "USER :Not enough parameters");
    }
    if (client.hasUserInfo())
    {
        return ReplyBuilder::numeric("ircserver",
                                     "462",
                                     nickname,
                                     ":You may not reregister");
    }

    client.setUsername(message.params[0]);
    client.setRealName(message.params[3]);
    return "";
}
