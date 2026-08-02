#include "CommandRouter.hpp"
#include "ReplyBuilder.hpp"
#include <sstream>

CommandRouter::CommandRouter(const std::string &serverPassword,
    ServerState &state) : _serverPassword(serverPassword),
      _state(state)
{
}

CommandRouter::~CommandRouter()
{
}

CommandResult CommandRouter::route(int clientFd, Client &client,
    const Message &message)
{
    CommandResult result;
    std::string response;
    std::string firstParam;
    bool wasRegistered = client.isRegistered();

    
    if (!message.params.empty())
        firstParam = message.params[0];
    if (message.command == "NICK")
{
    result = handleNick(
        clientFd,
        client,
        firstParam
    );

    if (!wasRegistered && client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "001",
                    client.getNickname(),
                    ":Welcome to the IRC server"
                )
            )
        );
    }

    return (result);
}

    if (message.command == "JOIN")
        return (handleJoin(clientFd, client, message));
    if (message.command == "PRIVMSG")
        return (handlePrivmsg( clientFd, client, message));
    if (message.command == "TOPIC")
        return (handleTopic(clientFd, client, message));
    if (message.command == "INVITE")
        return (handleInvite(clientFd, client, message));
    if (message.command == "KICK")
        return (handleKick(clientFd, client, message));
    if (message.command == "MODE")
        return (handleMode(clientFd, client, message));
    if (message.command == "PART")
         return (handlePart(clientFd, client, message));
    if (message.command == "QUIT")
        return (handleQuit(clientFd, client, message));
    
    if (message.command == "PING")
        response = handlePing(firstParam);
    else if (message.command == "PASS")
        response = handlePass(client, firstParam);
    else if (message.command == "USER")
        response = handleUser(client, message);
    
    if (!response.empty())
    {
        result.push_back(
            OutgoingMessage(clientFd, response)
        );
    }
    else if (!wasRegistered && client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "001",
                    client.getNickname(),
                    ":Welcome to the IRC server"
                )
            )
        );
    }

    return (result);
}

std::string CommandRouter::handlePing(const std::string &token)
{
    return("PONG :" + token + "\r\n");
}
std::string CommandRouter::handlePass(Client &client,
        const std::string &password)
{
    if(password.empty())
    {
        return(ReplyBuilder::numeric("ircserver", "461",
                "*", "PASS :Not enough parameters"));
    }

    if(password != _serverPassword)
    {
        return(ReplyBuilder::numeric("ircserver", "464",
            "*", ":Password incorrect"));
    }

    client.setPasswordAccepted(true);
        return("");
}

CommandResult CommandRouter::handleNick(
    int clientFd,
    Client &client,
    const std::string &nickname)
{
    CommandResult result;
    std::string oldNickname = "*";

    if (client.hasNickname())
        oldNickname = client.getNickname();

    if (nickname.empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "431",
                    oldNickname,
                    ":No nickname given"
                )
            )
        );
        return (result);
    }

    Client *owner =
        _state.findClientByNickname(nickname);

    if (owner != 0 && owner != &client)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "433",
                    oldNickname,
                    nickname
                        + " :Nickname is already in use"
                )
            )
        );
        return (result);
    }

    client.setNickname(nickname);
    if (oldNickname == "*")
        return (result);

    std::string username = "unknown";

    if (client.hasUserInfo())
        username = client.getUsername();

    std::string outgoing =
        ":" + oldNickname
        + "!" + username
        + "@localhost NICK :"
        + nickname
        + "\r\n";

    std::set<int> recipients =
        _state.getSharedClients(clientFd);

    recipients.insert(clientFd);

    std::set<int>::const_iterator it;

    for (it = recipients.begin();
         it != recipients.end();
         ++it)
    {
        result.push_back(
            OutgoingMessage(*it, outgoing)
        );
    }

    return (result);
}

std::string CommandRouter::handleUser( Client &client,
        const Message &message)
{
    std::string nickname = "*";
    if(client.hasNickname())
        nickname = client.getNickname();

    if(message.params.size() < 4)
    {
        return (ReplyBuilder::numeric("ircserver", "461", 
            nickname,
            "USER :Not enough parameters"));
    }
    if(client.hasUserInfo())
    {
        return (ReplyBuilder::numeric( "ircserver", "462",
            nickname, ":You may not reregister"));
    }
    client.setUsername(message.params[0]);
    client.setRealName(message.params[3]);

   client.setUsername(message.params[0]);
client.setRealName(message.params[3]);

    return ("");
}

CommandResult CommandRouter::handleJoin(
    int clientFd,
    Client &client,
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "451",
                    nickname,
                    ":You have not registered"
                )
            )
        );
        return (result);
    }

    if (message.params.empty()
        || message.params[0].empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "JOIN :Not enough parameters"
                )
            )
        );
        return (result);
    }

    const std::string &channelName =
        message.params[0];

    if (channelName[0] != '#')
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "403",
                    nickname,
                    channelName + " :No such channel"
                )
            )
        );
        return (result);
    }

    Channel *channel =
        _state.findChannel(channelName);

    if (channel == 0)
    {
        _state.addChannel(channelName);
        channel = _state.findChannel(channelName);
    }

    if (channel == 0)
        return (result);

    if (channel->hasMember(clientFd))
        return (result);

    if (channel->isInviteOnly()
        && !channel->isInvited(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "473",
                    nickname,
                    channelName
                        + " :Cannot join channel (+i)"
                )
            )
        );
        return (result);
    }

    if (channel->hasKey())
    {
        std::string givenKey;

        if (message.params.size() > 1)
            givenKey = message.params[1];

        if (givenKey != channel->getKey())
        {
            result.push_back(
                OutgoingMessage(
                    clientFd,
                    ReplyBuilder::numeric(
                        "ircserver",
                        "475",
                        nickname,
                        channelName
                            + " :Cannot join channel (+k)"
                    )
                )
            );
            return (result);
        }
    }

    if (channel->hasUserLimit()
        && channel->getMemberCount()
            >= channel->getUserLimit())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "471",
                    nickname,
                    channelName
                        + " :Cannot join channel (+l)"
                )
            )
        );
        return (result);
    }

    bool firstMember = channel->isEmpty();

    channel->addMember(clientFd);

    if (firstMember)
        channel->addOperator(clientFd);

    channel->removeInvitation(clientFd);

    std::string joinMessage =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost JOIN :"
        + channelName
        + "\r\n";

    const std::set<int> &members =
        channel->getMembers();

    std::set<int>::const_iterator it;

    for (it = members.begin();
         it != members.end();
         ++it)
    {
        result.push_back(
            OutgoingMessage(*it, joinMessage)
        );
    }

    if (channel->getTopic().empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "331",
                    nickname,
                    channelName
                        + " :No topic is set"
                )
            )
        );
    }
    else
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "332",
                    nickname,
                    channelName + " :"
                        + channel->getTopic()
                )
            )
        );
    }

    std::string names;

    for (it = members.begin();
         it != members.end();
         ++it)
    {
        Client *member =
            _state.findClient(*it);

        if (member == 0)
            continue;

        if (!names.empty())
            names += " ";

        if (channel->isOperator(*it))
            names += "@";

        names += member->getNickname();
    }

    result.push_back(
        OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric(
                "ircserver",
                "353",
                nickname,
                "= " + channelName
                    + " :" + names
            )
        )
    );

    result.push_back(
        OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric(
                "ircserver",
                "366",
                nickname,
                channelName
                    + " :End of /NAMES list"
            )
        )
    );

    return (result);
}

CommandResult CommandRouter::handlePrivmsg( int clientFd, Client &client, 
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","451",
                nickname,":You have not registered")));
        return (result);
    }

    if (message.params.empty() || message.params[0].empty())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver", "411",
            nickname,":No recipient given (PRIVMSG)")));
        return (result);
    }

    if (message.params.size() < 2 || message.params[1].empty())
    {
        result.push_back(OutgoingMessage( clientFd, 
            ReplyBuilder::numeric( "ircserver", "412",
                    nickname, ":No text to send")));
        return (result);
    }

    const std::string &target = message.params[0];
    const std::string &text = message.params[1];

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost PRIVMSG "
        +  target
        + " :" + text
        + "\r\n";

    if (target[0] == '#')
    {
        Channel *channel = _state.findChannel(target);

        if (channel == 0)
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric( "ircserver", "401",
                    nickname, target + " :No such nick/channel")));
            return (result);
        }

        if (!channel->hasMember(clientFd))
        {
            result.push_back(OutgoingMessage( clientFd,
                ReplyBuilder::numeric("ircserver", "404",
                    nickname, target + " :Cannot send to channel")));
        return(result);
       }

       const std::set<int> &members =channel->getMembers();
        std::set<int>::const_iterator it;
        for (it = members.begin(); it != members.end(); ++it)
        {
            if (*it != clientFd)
            {
                result.push_back(OutgoingMessage(*it, outgoing));
            }
        }
        return (result);
    }

    int targetFd = _state.findClientFdByNickname(target);
    if (targetFd == -1)
    {
        result.push_back( OutgoingMessage( clientFd,
            ReplyBuilder::numeric("ircserver", "401",
                nickname, target + " :No such nick/channel")));
        return (result);
    }
    result.push_back(OutgoingMessage(targetFd, outgoing));
    return(result);
}
CommandResult CommandRouter::handleTopic(int clientFd,Client &client,const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric( "ircserver", "451",
                 nickname, ":You have not registered")));
        return (result);
    }

    if (message.params.empty()|| message.params[0].empty())
    {
        result.push_back(OutgoingMessage(clientFd, 
            ReplyBuilder::numeric( "ircserver", "461", 
                nickname, "TOPIC :Not enough parameters")));
        return (result);
    }

    const std::string &channelName =message.params[0];

    Channel *channel = _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(OutgoingMessage(clientFd, 
            ReplyBuilder::numeric("ircserver","403",
                nickname,channelName + " :No such channel")));
        return (result);
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(
            OutgoingMessage(clientFd,
                ReplyBuilder::numeric("ircserver","442", 
                    nickname, channelName + " :You're not on that channel")));
        return (result);
    }

    if (message.params.size() == 1)
    {
        if (channel->getTopic().empty())
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric( "ircserver", "331",
                    nickname, channelName + " :No topic is set")));
        }
        else
        {
            result.push_back(OutgoingMessage(clientFd,
                ReplyBuilder::numeric( "ircserver", "332", 
                    nickname, channelName + " :" + 
                    channel->getTopic())));
        }
        return (result);
    }

    if (channel->isTopicRestricted() && !channel->isOperator(clientFd))
    {
        result.push_back(OutgoingMessage(clientFd,
            ReplyBuilder::numeric("ircserver","482",
                nickname,channelName + " :You're not channel operator")));
        return (result);
    }

    const std::string &newTopic = message.params[1];

    channel->setTopic(newTopic);

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost TOPIC "
        + channelName
        + " :" + newTopic
        + "\r\n";

    const std::set<int> &members = channel->getMembers();

    std::set<int>::const_iterator it;

    for (it = members.begin();it != members.end(); ++it)
    {
        result.push_back(OutgoingMessage(*it, outgoing));
    }

    return (result);
}

CommandResult CommandRouter::handleInvite(int clientFd,Client &client,
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "451",
                    nickname,
                    ":You have not registered"
                )
            )
        );
        return (result);
    }

    if (message.params.size() < 2)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "INVITE :Not enough parameters"
                )
            )
        );
        return (result);
    }

    const std::string &targetNickname =
        message.params[0];

    const std::string &channelName =
        message.params[1];

    int targetFd =
        _state.findClientFdByNickname(targetNickname);

    if (targetFd == -1)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "401",
                    nickname,
                    targetNickname + " :No such nick"
                )
            )
        );
        return (result);
    }

    Channel *channel =
        _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "403",
                    nickname,
                    channelName + " :No such channel"
                )
            )
        );
        return (result);
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "442",
                    nickname,
                    channelName
                        + " :You're not on that channel"
                )
            )
        );
        return (result);
    }

    if (!channel->isOperator(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "482",
                    nickname,
                    channelName
                        + " :You're not channel operator"
                )
            )
        );
        return (result);
    }

    if (channel->hasMember(targetFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "443",
                    nickname,
                    targetNickname + " "
                        + channelName
                        + " :is already on channel"
                )
            )
        );
        return (result);
    }

    channel->addInvitation(targetFd);

    result.push_back(
        OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric(
                "ircserver",
                "341",
                nickname,
                targetNickname + " " + channelName
            )
        )
    );

    std::string inviteMessage =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost INVITE "
        + targetNickname
        + " :" + channelName
        + "\r\n";
    result.push_back(
        OutgoingMessage(targetFd, inviteMessage)
    );
    return (result);
}
CommandResult CommandRouter::handleKick(
    int clientFd,
    Client &client,
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "451",
                    nickname,
                    ":You have not registered"
                )
            )
        );
        return (result);
    }

    if (message.params.size() < 2)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "KICK :Not enough parameters"
                )
            )
        );
        return (result);
    }

    const std::string &channelName = message.params[0];
    const std::string &targetNickname = message.params[1];

    Channel *channel = _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "403",
                    nickname,
                    channelName + " :No such channel"
                )
            )
        );
        return (result);
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "442",
                    nickname,
                    channelName
                        + " :You're not on that channel"
                )
            )
        );
        return (result);
    }

    if (!channel->isOperator(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "482",
                    nickname,
                    channelName
                        + " :You're not channel operator"
                )
            )
        );
        return (result);
    }

    int targetFd =
        _state.findClientFdByNickname(targetNickname);

    if (targetFd == -1)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "401",
                    nickname,
                    targetNickname + " :No such nick"
                )
            )
        );
        return (result);
    }

    if (!channel->hasMember(targetFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "441",
                    nickname,
                    targetNickname + " "
                        + channelName
                        + " :They aren't on that channel"
                )
            )
        );
        return (result);
    }

    std::string reason = client.getNickname();

    if (message.params.size() > 2
        && !message.params[2].empty())
    {
        reason = message.params[2];
    }

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost KICK "
        + channelName + " "
        + targetNickname
        + " :" + reason
        + "\r\n";

    const std::set<int> &members =
        channel->getMembers();

    std::set<int>::const_iterator it;

    for (it = members.begin();
         it != members.end();
         ++it)
    {
        result.push_back(
            OutgoingMessage(*it, outgoing)
        );
    }

    channel->removeMember(targetFd);
    channel->removeOperator(targetFd);
    channel->removeInvitation(targetFd);

    if (channel->isEmpty())
        _state.removeChannel(channelName);

    return (result);
}

CommandResult CommandRouter::handleMode(
    int clientFd,
    Client &client,
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "451",
                    nickname,
                    ":You have not registered"
                )
            )
        );
        return (result);
    }

    if (message.params.empty()
        || message.params[0].empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "MODE :Not enough parameters"
                )
            )
        );
        return (result);
    }

    const std::string &channelName =
        message.params[0];

    Channel *channel =
        _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "403",
                    nickname,
                    channelName + " :No such channel"
                )
            )
        );
        return (result);
    }

    if (message.params.size() < 2
    || message.params[1].empty())
{
    std::string modes = "+";

    if (channel->isInviteOnly())
        modes += "i";

    if (channel->isTopicRestricted())
        modes += "t";

    if (channel->hasKey())
        modes += "k";
    if (channel->hasUserLimit())
        modes += "l";

    result.push_back(
        OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric(
                "ircserver",
                "324",
                nickname,
                channelName + " " + modes
            )
        )
    );

    return (result);
}

    if (!channel->hasMember(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "442",
                    nickname,
                    channelName
                        + " :You're not on that channel"
                )
            )
        );
        return (result);
    }

    if (!channel->isOperator(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "482",
                    nickname,
                    channelName
                        + " :You're not channel operator"
                )
            )
        );
        return (result);
    }
const std::string &mode = message.params[1];
std::string modeArgument;

if (mode == "+i")
{
    channel->setInviteOnly(true);
}
else if (mode == "-i")
{
    channel->setInviteOnly(false);
}
else if (mode == "+t")
{
    channel->setTopicRestricted(true);
}
else if (mode == "-t")
{
    channel->setTopicRestricted(false);
}
else if (mode == "+k")
{
    if (message.params.size() < 3
        || message.params[2].empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "MODE +k :Not enough parameters"
                )
            )
        );
        return (result);
    }

    channel->setKey(message.params[2]);
    modeArgument = " " + message.params[2];
}
else if (mode == "-k")
{
    channel->clearKey();
}
else if (mode == "+l")
{
    if (message.params.size() < 3
        || message.params[2].empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "MODE +l :Not enough parameters"
                )
            )
        );
        return (result);
    }

    std::istringstream stream(message.params[2]);
    long limit;
    char extra;

    if (!(stream >> limit)
        || (stream >> extra)
        || limit <= 0)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "696",
                    nickname,
                    channelName
                        + " l "
                        + message.params[2]
                        + " :Invalid mode parameter"
                )
            )
        );
        return (result);
    }

    channel->setUserLimit(
        static_cast<std::size_t>(limit)
    );

    modeArgument = " " + message.params[2];
}
else if (mode == "-l")
{
    channel->clearUserLimit();
}
else if (mode == "+o" || mode == "-o")
{
    if (message.params.size() < 3
        || message.params[2].empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "MODE " + mode
                        + " :Not enough parameters"
                )
            )
        );
        return (result);
    }

    const std::string &targetNickname =
        message.params[2];

    int targetFd =
        _state.findClientFdByNickname(targetNickname);

    if (targetFd == -1)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "401",
                    nickname,
                    targetNickname + " :No such nick"
                )
            )
        );
        return (result);
    }

    if (!channel->hasMember(targetFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "441",
                    nickname,
                    targetNickname + " "
                        + channelName
                        + " :They aren't on that channel"
                )
            )
        );
        return (result);
    }

    if (mode == "+o")
        channel->addOperator(targetFd);
    else
        channel->removeOperator(targetFd);

    modeArgument = " " + targetNickname;
}

else
{
    result.push_back(
        OutgoingMessage(
            clientFd,
            ReplyBuilder::numeric(
                "ircserver",
                "472",
                nickname,
                mode + " :is unknown mode char to me"
            )
        )
    );
    return (result);
}

    std::string outgoing =
    ":" + client.getNickname()
    + "!" + client.getUsername()
    + "@localhost MODE "
    + channelName
    + " " + mode
    + modeArgument
    + "\r\n";

    const std::set<int> &members =
        channel->getMembers();

    std::set<int>::const_iterator it;

    for (it = members.begin();
         it != members.end();
         ++it)
    {
        result.push_back(
            OutgoingMessage(*it, outgoing)
        );
    }

    return (result);
}
CommandResult CommandRouter::handlePart(
    int clientFd,
    Client &client,
    const Message &message)
{
    CommandResult result;
    std::string nickname = "*";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (!client.isRegistered())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "451",
                    nickname,
                    ":You have not registered"
                )
            )
        );
        return (result);
    }

    if (message.params.empty()
        || message.params[0].empty())
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "461",
                    nickname,
                    "PART :Not enough parameters"
                )
            )
        );
        return (result);
    }

    const std::string &channelName =
        message.params[0];

    Channel *channel =
        _state.findChannel(channelName);

    if (channel == 0)
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "403",
                    nickname,
                    channelName + " :No such channel"
                )
            )
        );
        return (result);
    }

    if (!channel->hasMember(clientFd))
    {
        result.push_back(
            OutgoingMessage(
                clientFd,
                ReplyBuilder::numeric(
                    "ircserver",
                    "442",
                    nickname,
                    channelName
                        + " :You're not on that channel"
                )
            )
        );
        return (result);
    }

    std::string reason = client.getNickname();

    if (message.params.size() > 1
        && !message.params[1].empty())
    {
        reason = message.params[1];
    }

    std::string outgoing =
        ":" + client.getNickname()
        + "!" + client.getUsername()
        + "@localhost PART "
        + channelName
        + " :" + reason
        + "\r\n";

    const std::set<int> &members =
        channel->getMembers();

    std::set<int>::const_iterator it;

    for (it = members.begin();
         it != members.end();
         ++it)
    {
        result.push_back(
            OutgoingMessage(*it, outgoing)
        );
    }

    channel->removeMember(clientFd);
    channel->removeOperator(clientFd);
    channel->removeInvitation(clientFd);

    if (channel->isEmpty())
        _state.removeChannel(channelName);

    return (result);
}
CommandResult CommandRouter::handleQuit(
    int clientFd,
    Client &client,
    const Message &message)
{
    CommandResult result;

    std::string nickname = "*";
    std::string username = "unknown";
    std::string reason = "Client Quit";

    if (client.hasNickname())
        nickname = client.getNickname();

    if (client.hasUserInfo())
        username = client.getUsername();

    if (!message.params.empty()
        && !message.params[0].empty())
    {
        reason = message.params[0];
    }

    std::string outgoing =
        ":" + nickname
        + "!" + username
        + "@localhost QUIT :"
        + reason
        + "\r\n";

    std::set<int> recipients =
        _state.removeClientFromAllChannels(clientFd);

    std::set<int>::const_iterator it;

    for (it = recipients.begin();
         it != recipients.end();
         ++it)
    {
        result.push_back(
            OutgoingMessage(*it, outgoing)
        );
    }

    _state.removeClient(clientFd);

    return (result);
}