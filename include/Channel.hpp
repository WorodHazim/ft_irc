#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <cstddef>
#include <set>
#include <string>

class Channel
{
private:
    std::string _name;
    std::string _topic;
    std::set<int> _members;
    std::set<int> _operators;
    std::set<int> _invitedClients;
    bool _inviteOnly;
    bool _topicRestricted;
    bool _hasKey;
    std::string _key;
    bool _hasUserLimit;
    std::size_t _userLimit;

public:
    explicit Channel(const std::string &name);
    ~Channel();

    const std::string &getName() const;
    const std::string &getTopic() const;
    void setTopic(const std::string &topic);

    void addMember(int clientFd);
    bool removeMember(int clientFd);
    bool hasMember(int clientFd) const;
    bool isEmpty() const;
    std::size_t getMemberCount() const;
    const std::set<int> &getMembers() const;

    void addOperator(int clientFd);
    void removeOperator(int clientFd);
    bool isOperator(int clientFd) const;

    void addInvitation(int clientFd);
    void removeInvitation(int clientFd);
    bool isInvited(int clientFd) const;

    bool isInviteOnly() const;
    void setInviteOnly(bool enabled);

    bool isTopicRestricted() const;
    void setTopicRestricted(bool restricted);

    bool hasKey() const;
    const std::string &getKey() const;
    void setKey(const std::string &key);
    void clearKey();

    bool hasUserLimit() const;
    std::size_t getUserLimit() const;
    void setUserLimit(std::size_t limit);
    void clearUserLimit();
};

#endif
