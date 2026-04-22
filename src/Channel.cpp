#include "Channel.hpp"
#include "Client.hpp"
#include <sstream>

// ─── Constructor ─────────────────────────────────────────────────────────────

Channel::Channel(const std::string& name, Client* creator)
    : _name(name),
      _inviteOnly(false),
      _topicRestricted(false),
      _userLimit(0)
{
    // Creator auto-joins and gets operator status
    addMember(creator);
    addOperator(creator->getFd());
}

Channel::~Channel() {}

// ─── Identity ────────────────────────────────────────────────────────────────

const std::string& Channel::getName()  const { return _name; }
const std::string& Channel::getTopic() const { return _topic; }

void Channel::setTopic(const std::string& topic) {
    _topic = topic;
}

// ─── Members ─────────────────────────────────────────────────────────────────

void Channel::addMember(Client* client) {
    _members[client->getFd()] = client;
}

void Channel::removeMember(int fd) {
    _members.erase(fd);
    _operators.erase(fd);  // losing membership means losing op too
}

bool Channel::hasMember(int fd) const {
    return _members.count(fd) > 0;
}

bool Channel::isEmpty() const {
    return _members.empty();
}

int Channel::getMemberCount() const {
    return static_cast<int>(_members.size());
}

const std::map<int, Client*>& Channel::getMembers() const {
    return _members;
}

// ─── Operators ───────────────────────────────────────────────────────────────

void Channel::addOperator(int fd) {
    if (hasMember(fd))       // can't op someone not in the channel
        _operators.insert(fd);
}

void Channel::removeOperator(int fd) {
    _operators.erase(fd);
}

bool Channel::isOperator(int fd) const {
    return _operators.count(fd) > 0;
}

// ─── Modes ───────────────────────────────────────────────────────────────────

bool        Channel::isInviteOnly()      const { return _inviteOnly; }
bool        Channel::isTopicRestricted() const { return _topicRestricted; }
bool        Channel::hasKey()            const { return !_key.empty(); }
const std::string& Channel::getKey()    const { return _key; }
int         Channel::getUserLimit()      const { return _userLimit; }

void Channel::setInviteOnly(bool state)          { _inviteOnly = state; }
void Channel::setTopicRestricted(bool state)      { _topicRestricted = state; }
void Channel::setKey(const std::string& key)      { _key = key; }
void Channel::clearKey()                          { _key.clear(); }
void Channel::setUserLimit(int limit)             { _userLimit = limit; }
void Channel::clearUserLimit()                    { _userLimit = 0; }

// ─── Invite list ─────────────────────────────────────────────────────────────

void Channel::addInvite(const std::string& nickname) {
    _inviteList.insert(nickname);
}

void Channel::removeInvite(const std::string& nickname) {
    _inviteList.erase(nickname);
}

bool Channel::isInvited(const std::string& nickname) const {
    return _inviteList.count(nickname) > 0;
}

// ─── Access check ────────────────────────────────────────────────────────────

std::string Channel::canJoin(Client* client, const std::string& key) const {
    // Already a member? Silent success (some clients re-JOIN to get topic)
    if (hasMember(client->getFd()))
        return "";

    // Invite-only: must be on the invite list
    if (_inviteOnly && !isInvited(client->getNickname()))
        return "473"; // ERR_INVITEONLYCHAN

    // Key mismatch
    if (hasKey() && key != _key)
        return "475"; // ERR_BADCHANNELKEY

    // User limit reached
    if (_userLimit > 0 && getMemberCount() >= _userLimit)
        return "471"; // ERR_CHANNELISFULL

    return ""; // all checks passed
}

// ─── Broadcasting ────────────────────────────────────────────────────────────

void Channel::broadcast(const std::string& message) const {
    for (std::map<int, Client*>::const_iterator it = _members.begin();
         it != _members.end(); ++it)
    {
        send(it->first, message.c_str(), message.size(), 0);
    }
}

void Channel::broadcastExcept(const std::string& message, int excludeFd) const {
    for (std::map<int, Client*>::const_iterator it = _members.begin();
         it != _members.end(); ++it)
    {
        if (it->first != excludeFd)
            send(it->first, message.c_str(), message.size(), 0);
    }
}

// ─── NAMES list ──────────────────────────────────────────────────────────────

std::string Channel::getNamesList() const {
    std::string names;
    for (std::map<int, Client*>::const_iterator it = _members.begin();
         it != _members.end(); ++it)
    {
        if (!names.empty())
            names += " ";
        if (isOperator(it->first))
            names += "@";
        names += it->second->getNickname();
    }
    return names;
}

// ─── Mode string ─────────────────────────────────────────────────────────────

std::string Channel::getModeString() const {
    std::string modes = "+";
    std::string params;

    if (_inviteOnly)      modes += "i";
    if (_topicRestricted) modes += "t";
    if (!_key.empty()) {
        modes += "k";
        params += " " + _key;
    }
    if (_userLimit > 0) {
        modes += "l";
        std::ostringstream oss;
        oss << _userLimit;
        params += " " + oss.str();
    }

    if (modes == "+")  // no modes set
        return "";
    return modes + params;
}