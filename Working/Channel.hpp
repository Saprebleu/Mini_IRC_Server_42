#ifndef CHANNEL_H
#define CHANNEL_H

#include <string>
#include <set>
// #include <map>
#include <vector>
#include <iostream>
#include <sstream>

#include <ctime>

#include <algorithm> // std::atoi
#include <stdint.h>

#define INVITE  105
#define KEY     107
#define LENGTH  108
#define OPER    111
#define TOPIC   116
#define USER_IS_CHANOP 1


class Channel
{
    private:
    
    bool i_mode_;
    bool k_mode_;
    bool l_mode_;
    bool t_mode_;

    int length_;
    int max_length_;
    std::string topic_;
    std::string key_;
    std::string channel_name_;
    std::set<std::string> chanop_list_;
    std::set<std::string> user_list_;
    std::set<std::string> invited_users_;
    std::string creation_time_;


    public:

    // CONSTRUCTORS

    // For the first user :
    Channel(const std::string name, const std::string usr);
    // Default :
    Channel();
    ~Channel();

    // Getters
    std::string get_chnl_name() const;
    std::string get_chnl_topic() const;
    
    // Verifications 
    bool is_chnl_op(const std::string usr_nick) const;
    bool is_chnl_usr(const std::string usr_nick) const;
    std::string creation_time() const;
    std::string get_members_names() const;

    // Join
    bool channel_join(std::string usr, std::string key, std::string& returned_error);
    void add_user(std::string usr);
    // Mode
    bool channel_mode(std::vector<std::string> mode_params, std::string user_name, std::string& returned_info);
    bool add_mode(std::string modes, std::vector<std::string> mode_params, std::string user_name, std::string& returned_info);
    bool cancel_mode(std::string modes, std::vector<std::string> mode_params, std::string user_name, std::string& returned_info);
    void show_channel_modes(bool for_chanops, uint8_t all_modifs, std::string user_name,
        std::string& returned_info, std::string sign, std::string new_chanop);
    // Part
    void channel_part(const std::string user_nick);
    // Invite
    void channel_invite(const std::string user_nick);
    // Topic
    bool channel_topic(const std::string user_nick, std::string new_topic, std::ostringstream& os);
};

#endif