#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <string>
#include <map>
#include <set>

class Client;

class Channel {
public:
    Channel(const std::string& name, Client* creator);
    ~Channel();

    // --- Identity ---
    const std::string& getName()  const;
    const std::string& getTopic() const;
    void               setTopic(const std::string& topic);

    // --- Members ---
    void    addMember(Client* client);
    void    removeMember(int fd);
    bool    hasMember(int fd) const;
    bool    isEmpty() const;
    int     getMemberCount() const;
    const std::map<int, Client*>& getMembers() const;

    // --- Operators ---
    void addOperator(int fd);
    void removeOperator(int fd);
    bool isOperator(int fd) const;

    // --- Modes ---
    bool        isInviteOnly()      const;
    bool        isTopicRestricted() const;
    bool        hasKey()            const;
    const std::string& getKey()     const;
    int         getUserLimit()      const;  // 0 = no limit

    void setInviteOnly(bool state);
    void setTopicRestricted(bool state);
    void setKey(const std::string& key);
    void clearKey();
    void setUserLimit(int limit);
    void clearUserLimit();

    // --- Invite list ---
    void addInvite(const std::string& nickname);
    void removeInvite(const std::string& nickname);
    bool isInvited(const std::string& nickname) const;

    // --- Access check (called before JOIN is accepted) ---
    // Returns "" if join is allowed, or an IRC error numeric string if blocked
    std::string canJoin(Client* client, const std::string& key) const;

    // --- Broadcasting ---
    void broadcast(const std::string& message) const;
    void broadcastExcept(const std::string& message, int excludeFd) const;

    // --- NAMES reply helper ---
    // Returns "@nick1 nick2 @nick3 ..." for RPL_NAMREPLY (353)
    std::string getNamesList() const;

    // --- Mode string helper ---
    // Returns current mode string e.g. "+itk" for MODE query replies
    std::string getModeString() const;

private:
    std::string _name;
    std::string _topic;

    std::map<int, Client*> _members;   // fd -> Client*
    std::set<int>          _operators; // fds that have op status

    // Modes
    bool        _inviteOnly;       // +i
    bool        _topicRestricted;  // +t
    std::string _key;              // +k  (empty string = no key)
    int         _userLimit;        // +l  (0 = no limit)

    std::set<std::string> _inviteList; // nicknames invited (used when +i)
};

#endif