#ifndef USER_HPP
#define USER_HPP

#include <string>
#include <set>
#include <map>
#include <vector>
#include <iomanip>
#include <sstream>
#include <algorithm>


class User
{
    public :

    int usr_fd;
    bool registered;
	bool pass_ok;
    bool is_oper;
    std::string nick;
	std::string user;
	std::string real;
    std::string inbuf;
	std::string outbuf;
    std::set<std::string> joined_channels;

    std::string get_host_mask() const;

    User();
    User(int newfd);
    User(const User& another);
    User& operator=(const User& another);
    ~User();
};

#endif