#include "User.hpp"


std::string User::get_host_mask() const
{
    return (this->nick + "!~" + this->user + "@localhost");
}

User::User(): usr_fd(-1), registered(false), pass_ok(false), is_oper(false) {}
User::User(int newfd): usr_fd(newfd), registered(false), pass_ok(false), is_oper(false) {}

User::User(const User& another)
{
    if (this != &another)
    {
        this->usr_fd = another.usr_fd;
        this->registered = another.registered;
        this->pass_ok = another.pass_ok;
        this->is_oper = another.is_oper;
        this->nick = another.nick;
        this->user = another.user;
        this->real = another.real;
        this->joined_channels = another.joined_channels;
    }
}

User& User::operator=(const User& another)
{
    if (this != &another)
    {
        this->usr_fd = another.usr_fd;
        this->registered = another.registered;
        this->pass_ok = another.pass_ok;
        this->is_oper = another.is_oper;
        this->nick = another.nick;
        this->user = another.user;
        this->real = another.real;
        this->joined_channels = another.joined_channels;
    }

    return (*this);
}

User::~User() {}