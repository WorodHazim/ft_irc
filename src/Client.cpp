#include "Client.hpp"

Client::Client(int fd, const std::string& hostname)
    : _fd(fd),
      _hostname(hostname),
      _authenticated(false),
      _registered(false)
{}

Client::~Client() {}

// --- Getters ---

int         Client::getFd()       const { return _fd; }
std::string Client::getNickname() const { return _nickname; }
std::string Client::getUsername() const { return _username; }
std::string Client::getRealname() const { return _realname; }
std::string Client::getHostname() const { return _hostname; }

std::string Client::getPrefix() const {
    // IRC mask format: nick!user@host
    // Used as the :prefix on messages we send FROM this client
    return _nickname + "!" + _username + "@" + _hostname;
}

bool Client::isAuthenticated() const { return _authenticated; }
bool Client::isRegistered()    const { return _registered; }

// --- Setters ---

void Client::setNickname(const std::string& nick) { _nickname = nick; }
void Client::setUsername(const std::string& user) { _username = user; }
void Client::setRealname(const std::string& real) { _realname = real; }
void Client::setAuthenticated(bool state) { _authenticated = state; }
void Client::setRegistered(bool state)    { _registered = state; }

// --- Buffer ---

void Client::appendToBuffer(const std::string& data) {
    _buffer += data;
}

std::string& Client::getBuffer() {
    return _buffer; // non-const ref so Server can extract lines from it
}

void Client::clearBuffer() {
    _buffer.clear();
}

// --- Channel membership ---

void Client::addChannel(const std::string& channelName) {
    _channels.insert(channelName);
}

void Client::removeChannel(const std::string& channelName) {
    _channels.erase(channelName);
}

bool Client::isInChannel(const std::string& channelName) const {
    return _channels.count(channelName) > 0;
}

const std::set<std::string>& Client::getChannels() const {
    return _channels;
}

// --- Operator status ---

void Client::addOperatorChannel(const std::string& channelName) {
    _operatorChannels.insert(channelName);
}

void Client::removeOperatorChannel(const std::string& channelName) {
    _operatorChannels.erase(channelName);
}

bool Client::isOperatorInChannel(const std::string& channelName) const {
    return _operatorChannels.count(channelName) > 0;
}