#include "Client.hpp"

Client::Client()
    : _passwordAccepted(false),
      _nickname(),
      _username(),
      _realName()
{
}

Client::~Client()
{
}

bool Client::isPasswordAccepted() const
{
    return _passwordAccepted;
}

void Client::setPasswordAccepted(bool accepted)
{
    _passwordAccepted = accepted;
}

const std::string &Client::getNickname() const
{
    return _nickname;
}

void Client::setNickname(const std::string &nickname)
{
    _nickname = nickname;
}

bool Client::hasNickname() const
{
    return !_nickname.empty();
}

const std::string &Client::getUsername() const
{
    return _username;
}

void Client::setUsername(const std::string &username)
{
    _username = username;
}

const std::string &Client::getRealName() const
{
    return _realName;
}

void Client::setRealName(const std::string &realName)
{
    _realName = realName;
}

bool Client::hasUserInfo() const
{
    return !_username.empty() && !_realName.empty();
}

bool Client::isRegistered() const
{
    return _passwordAccepted && hasNickname() && hasUserInfo();
}

std::string Client::getPrefix() const
{
    const std::string nickname = hasNickname() ? _nickname : "*";
    const std::string username = hasUserInfo() ? _username : "unknown";
    return nickname + "!" + username + "@localhost";
}
