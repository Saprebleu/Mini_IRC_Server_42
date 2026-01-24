#ifndef CHANNEL_H
#define CHANNEL_H

#include <string>
#include <set>
#include <map>
#include <sys/socket.h>
#include <vector>
#include <iostream>
#include <sstream>

#include <sys/types.h>
#include <ctime>

// #include <algorithm> // std::atoi
#include <stdint.h>

class User;

#define INVITE  105
#define KEY     107
#define LENGTH  108
#define OPER    111
#define TOPIC   116
#define USER_IS_CHANOP 1
#define MINUS_SIGN   45
#define PLUS_SIGN    43


class Channel
{
    private:
    
    bool i_mode_;
    bool k_mode_;
    bool l_mode_;
    bool t_mode_;

    int length_;
    unsigned int max_length_;
    std::string topic_;
    std::string key_;
    std::string channel_name_;
    // std::set<std::string> chanop_list_;
    // std::set<std::string> user_list_;
    std::set<std::string> invited_users_;
    // std::set<int> all_fds_;
    std::string creation_time_;

    std::map<int, std::string> chanop_list_;
    std::map<int, std::string> user_list_;


    public:

    // CONSTRUCTORS

    // For the first user :
    Channel(const std::string name, const User usr);
    // Default :
    Channel();
    ~Channel();
    // Copy
    Channel& operator=(const Channel& another_channel);
    Channel(const Channel& another_channel);


    // Alert users
    void alert_all_users(std::string message_to_all, int skip_fd = -1)
    {
        message_to_all += "\r\n";
        std::map<int, std::string>::iterator map_it;
        map_it = user_list_.begin();
        while (map_it != user_list_.end())
        {
            if (skip_fd == -1 || skip_fd != map_it->first)
            {
                send(map_it->first, message_to_all.c_str(), message_to_all.size(),
              MSG_DONTWAIT | MSG_NOSIGNAL);
            }
                
            ++map_it;
        }
        return;
    }

    // Setter
    void update_members_lists(const std::string new_nick, const int fd)
    {
        user_list_[fd] = new_nick;

        std::map<int, std::string>::iterator map_it;
        map_it = chanop_list_.find(fd);
        if (map_it != chanop_list_.end())
            chanop_list_[fd] = new_nick;
        map_it = user_list_.find(fd);
        if (map_it != user_list_.end())
            user_list_[fd] = new_nick;
    }

    // Getters
    std::string get_chnl_name() const;
    std::string get_chnl_topic() const;
    
    // Verifications 
    bool is_chnl_op(const std::string usr_nick) const;
    bool is_chnl_usr(const std::string usr_nick) const;
    std::string creation_time() const;
    std::string get_members_names() const;

    // Join
    bool channel_join(const User new_user, std::string key, std::string& returned_error);
    void add_user(const User new_user);
    // Mode
    void channel_mode(std::vector<std::string> mode_params, const User& user, std::string& returned_info);
    void add_mode(std::string& modes, std::vector<std::string>& mode_arguments, std::string& added_modes, std::string& added_arguments);
    void cancel_mode(std::string& modes, std::vector<std::string>& mode_arguments, std::string& canceled_modes, std::string& canceled_chanops);

    // bool cancel_mode(std::string modes, std::vector<std::string> mode_params, const std::string user_name, std::string& returned_info);
    void show_channel_modes(const std::string& user_name, std::string& server_reply);
    
    // Part
    void channel_part(const User parting_user);
    // Invite
    bool channel_invite(const std::string inviter_nick, const std::string user_nick, std::ostringstream& server_reply);
    // Topic
    bool channel_change_topic(const std::string& user_fd, std::string new_topic, std::ostringstream& os);
};

#include "User.hpp"

#endif