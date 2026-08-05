#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"

#include <sstream>

static bool parsePositiveLimit(const std::string &text, std::size_t &limit)
{
    std::istringstream stream(text);
    long value;
    char extra;

    if (!(stream >> value) || (stream >> extra) || value <= 0)
        return false;

    limit = static_cast<std::size_t>(value);
    return true;
}

static std::string channelModeString(const Channel &channel)
{
    std::string modes = "+";

    if (channel.isInviteOnly())
        modes += "i";
    if (channel.isTopicRestricted())
        modes += "t";
    if (channel.hasKey())
        modes += "k";
    if (channel.hasUserLimit())
        modes += "l";

    return modes;
}

CommandResult CommandRouter::handleMode(int clientFd,
                                        Client &client,
                                        const Message &message)
{
    CommandResult result;
    const std::string nickname =
        client.hasNickname() ? client.getNickname() : "*";

    if (message.params.empty() || message.params[0].empty())
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "461",
                                  nickname,
                                  "MODE :Not enough parameters")));
        return result;
    }

    const std::string &requestedName = message.params[0];
    Channel *channel = _state.findChannel(requestedName);

    if (channel == NULL)
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "403",
                                  nickname,
                                  requestedName + " :No such channel")));
        return result;
    }

    const std::string &channelName = channel->getName();

    if (message.params.size() < 2 || message.params[1].empty())
    {
        std::string replyData = channelName + " " +
                                channelModeString(*channel);
        if (channel->hasKey())
            replyData += " " + channel->getKey();
        if (channel->hasUserLimit())
        {
            std::ostringstream limit;
            limit << channel->getUserLimit();
            replyData += " " + limit.str();
        }

        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "324",
                                  nickname,
                                  replyData)));
        return result;
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "442",
                                  nickname,
                                  channelName + " :You're not on that channel")));
        return result;
    }

    if (!channel->isOperator(clientFd))
    {
        result.push_back(OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric("ircserver",
                                  "482",
                                  nickname,
                                  channelName + " :You're not channel operator")));
        return result;
    }

    const std::string &modeSpec = message.params[1];
    bool adding = true;
    bool hasDirection = false;
    std::size_t parameterIndex = 2;
    std::string appliedModes;
    std::string appliedParameters;
    char lastDirection = '\0';

    for (std::string::size_type i = 0; i < modeSpec.size(); ++i)
    {
        const char mode = modeSpec[i];

        if (mode == '+' || mode == '-')
        {
            adding = (mode == '+');
            hasDirection = true;
            continue;
        }

        if (!hasDirection)
        {
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric("ircserver",
                                      "472",
                                      nickname,
                                      std::string(1, mode) +
                                          " :is unknown mode char to me")));
            return result;
        }

        std::string argument;
        bool applied = true;

        if (mode == 'i')
            channel->setInviteOnly(adding);
        else if (mode == 't')
            channel->setTopicRestricted(adding);
        else if (mode == 'k')
        {
            if (adding)
            {
                if (parameterIndex >= message.params.size() ||
                    message.params[parameterIndex].empty())
                {
                    result.push_back(OutgoingMessage(
                        clientFd,
                        ReplyBuilder::numeric("ircserver",
                                              "461",
                                              nickname,
                                              "MODE +k :Not enough parameters")));
                    return result;
                }
                argument = message.params[parameterIndex++];
                channel->setKey(argument);
            }
            else
            {
                channel->clearKey();
            }
        }
        else if (mode == 'l')
        {
            if (adding)
            {
                if (parameterIndex >= message.params.size())
                {
                    result.push_back(OutgoingMessage(
                        clientFd,
                        ReplyBuilder::numeric("ircserver",
                                              "461",
                                              nickname,
                                              "MODE +l :Not enough parameters")));
                    return result;
                }

                std::size_t limit;
                argument = message.params[parameterIndex++];
                if (!parsePositiveLimit(argument, limit))
                {
                    result.push_back(OutgoingMessage(
                        clientFd,
                        ReplyBuilder::numeric(
                            "ircserver",
                            "696",
                            nickname,
                            channelName + " l " + argument +
                                " :Invalid mode parameter")));
                    return result;
                }
                channel->setUserLimit(limit);
            }
            else
            {
                channel->clearUserLimit();
            }
        }
        else if (mode == 'o')
        {
            if (parameterIndex >= message.params.size() ||
                message.params[parameterIndex].empty())
            {
                result.push_back(OutgoingMessage(
                    clientFd,
                    ReplyBuilder::numeric("ircserver",
                                          "461",
                                          nickname,
                                          std::string("MODE ") +
                                              (adding ? "+o" : "-o") +
                                              " :Not enough parameters")));
                return result;
            }

            argument = message.params[parameterIndex++];
            const int targetFd =
                _state.findClientFdByNickname(argument);

            if (targetFd == -1)
            {
                result.push_back(OutgoingMessage(
                    clientFd,
                    ReplyBuilder::numeric("ircserver",
                                          "401",
                                          nickname,
                                          argument + " :No such nick")));
                return result;
            }
            if (!channel->hasMember(targetFd))
            {
                result.push_back(OutgoingMessage(
                    clientFd,
                    ReplyBuilder::numeric(
                        "ircserver",
                        "441",
                        nickname,
                        argument + " " + channelName +
                            " :They aren't on that channel")));
                return result;
            }

            if (adding)
                channel->addOperator(targetFd);
            else
                channel->removeOperator(targetFd);
        }
        else
        {
            applied = false;
            result.push_back(OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric("ircserver",
                                      "472",
                                      nickname,
                                      std::string(1, mode) +
                                          " :is unknown mode char to me")));
            return result;
        }

        if (applied)
        {
            const char direction = adding ? '+' : '-';
            if (lastDirection != direction)
            {
                appliedModes += direction;
                lastDirection = direction;
            }
            appliedModes += mode;
            if (!argument.empty())
                appliedParameters += " " + argument;
        }
    }

    if (appliedModes.empty())
        return result;

    const std::string outgoing =
        ":" + client.getPrefix() + " MODE " + channelName + " " +
        appliedModes + appliedParameters + "\r\n";

    const std::set<int> &members = channel->getMembers();
    for (std::set<int>::const_iterator it = members.begin();
         it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    return result;
}
