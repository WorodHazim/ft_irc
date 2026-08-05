#include "Channel.hpp"

Channel::Channel(const std::string &name)
    : _name(name),
      _topic(),
      _members(),
      _operators(),
      _invitedClients(),
      _inviteOnly(false),
      _topicRestricted(false),
      _hasKey(false),
      _key(),
      _hasUserLimit(false),
      _userLimit(0)
{
}

Channel::~Channel()
{
}

const std::string &Channel::getName() const
{
    return _name;
}

const std::string &Channel::getTopic() const
{
    return _topic;
}

void Channel::setTopic(const std::string &topic)
{
    _topic = topic;
}

void Channel::addMember(int clientFd)
{
    _members.insert(clientFd);
}

bool Channel::removeMember(int clientFd)
{
    const bool removed = (_members.erase(clientFd) > 0);
    _operators.erase(clientFd);
    _invitedClients.erase(clientFd);
    return removed;
}

bool Channel::hasMember(int clientFd) const
{
    return _members.find(clientFd) != _members.end();
}

bool Channel::isEmpty() const
{
    return _members.empty();
}

std::size_t Channel::getMemberCount() const
{
    return _members.size();
}

const std::set<int> &Channel::getMembers() const
{
    return _members;
}

void Channel::addOperator(int clientFd)
{
    if (hasMember(clientFd))
        _operators.insert(clientFd);
}

void Channel::removeOperator(int clientFd)
{
    _operators.erase(clientFd);
}

bool Channel::isOperator(int clientFd) const
{
    return _operators.find(clientFd) != _operators.end();
}

void Channel::addInvitation(int clientFd)
{
    _invitedClients.insert(clientFd);
}

void Channel::removeInvitation(int clientFd)
{
    _invitedClients.erase(clientFd);
}

bool Channel::isInvited(int clientFd) const
{
    return _invitedClients.find(clientFd) != _invitedClients.end();
}

bool Channel::isInviteOnly() const
{
    return _inviteOnly;
}

void Channel::setInviteOnly(bool enabled)
{
    _inviteOnly = enabled;
}

bool Channel::isTopicRestricted() const
{
    return _topicRestricted;
}

void Channel::setTopicRestricted(bool restricted)
{
    _topicRestricted = restricted;
}

bool Channel::hasKey() const
{
    return _hasKey;
}

const std::string &Channel::getKey() const
{
    return _key;
}

void Channel::setKey(const std::string &key)
{
    _key = key;
    _hasKey = true;
}

void Channel::clearKey()
{
    _key.clear();
    _hasKey = false;
}

bool Channel::hasUserLimit() const
{
    return _hasUserLimit;
}

std::size_t Channel::getUserLimit() const
{
    return _userLimit;
}

void Channel::setUserLimit(std::size_t limit)
{
    _userLimit = limit;
    _hasUserLimit = true;
}

void Channel::clearUserLimit()
{
    _userLimit = 0;
    _hasUserLimit = false;
}
