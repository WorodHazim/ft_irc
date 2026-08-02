#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>

class Client
{
    private:
        bool _passwordAccepted;
        std::string _nickname;
        
        std::string _username;
        std::string _realName;
    public:
        Client();
        ~Client();

        bool isPasswordAccepted() const;
        void setPasswordAccepted(bool accepted);

        const std::string &getNickname() const;
        void setNickname(const std::string &nickname);
        bool hasNickname() const;

        const std::string &getUsername() const;
        void setUsername(const std::string &username);

        const std::string &getRealName() const;
        void setRealName(const std::string &realName);

        bool hasUserInfo() const;
        bool isRegistered() const;
};

#endif