#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <set>

class Client {
public:
    Client(int fd, const std::string& hostname);
    ~Client();

    // --- Getters ---
    int         getFd()       const;
    std::string getNickname() const;
    std::string getUsername() const;
    std::string getRealname() const;
    std::string getHostname() const;
    std::string getPrefix()   const; // returns nick!user@host
    bool        isAuthenticated() const;
    bool        isRegistered()    const;

    // --- Setters ---
    void setNickname(const std::string& nick);
    void setUsername(const std::string& user);
    void setRealname(const std::string& real);
    void setAuthenticated(bool state);
    void setRegistered(bool state);

    // --- Buffer (for partial recv() data) ---
    void        appendToBuffer(const std::string& data);
    std::string& getBuffer();
    void        clearBuffer();

    // --- Channel membership ---
    void addChannel(const std::string& channelName);
    void removeChannel(const std::string& channelName);
    bool isInChannel(const std::string& channelName) const;
    const std::set<std::string>& getChannels() const;

    // --- Operator status (per channel) ---
    void addOperatorChannel(const std::string& channelName);
    void removeOperatorChannel(const std::string& channelName);
    bool isOperatorInChannel(const std::string& channelName) const;

private:
    int         _fd;
    std::string _nickname;
    std::string _username;
    std::string _realname;
    std::string _hostname;
    bool        _authenticated; // PASS was accepted (or no password required)
    bool        _registered;    // NICK + USER both received

    std::string _buffer;        // partial incoming data from recv()

    std::set<std::string> _channels;         // channels client has joined
    std::set<std::string> _operatorChannels; // subset where client is op
};

#endif