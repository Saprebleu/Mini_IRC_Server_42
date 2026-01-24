#include "Channel.hpp"
#include <sstream>

// CONSTRUCTORS

// For the first user :
Channel::Channel(const std::string name, const User usr):
    i_mode_(false), k_mode_(false), l_mode_(false), t_mode_(false),
    length_(0), max_length_(0), topic_(""), key_(""), channel_name_(name)
{  
    add_user(usr);  
    std::ostringstream os;
    os << std::time(NULL);
    creation_time_ = os.str();
}

// Default :
Channel::Channel()
{
    std::ostringstream os;
    os << std::time(NULL);;
    creation_time_ = os.str();
}

Channel& Channel::operator=(const Channel& another_channel)
{
    if (this != &another_channel)
    {
        this->i_mode_ = another_channel.i_mode_;
        this->k_mode_ = another_channel.k_mode_;
        this->l_mode_ = another_channel.l_mode_;
        this->t_mode_ = another_channel.t_mode_;
        this->length_ = another_channel.length_;
        this->max_length_ = another_channel.max_length_;
        this->topic_ = another_channel.topic_;
        this->key_ = another_channel.key_;
        this->channel_name_ = another_channel.channel_name_;
        this->chanop_list_ = another_channel.chanop_list_;
        this->user_list_ = another_channel.user_list_;
        this->invited_users_ = another_channel.invited_users_;
        this->creation_time_ = another_channel.creation_time_;
    }

    return (*this);
}

Channel::Channel(const Channel& another_channel)
{
    if (this != &another_channel)
    {
        this->i_mode_ = another_channel.i_mode_;
        this->k_mode_ = another_channel.k_mode_;
        this->l_mode_ = another_channel.l_mode_;
        this->t_mode_ = another_channel.t_mode_;
        this->length_ = another_channel.length_;
        this->max_length_ = another_channel.max_length_;
        this->topic_ = another_channel.topic_;
        this->key_ = another_channel.key_;
        this->channel_name_ = another_channel.channel_name_;
        this->chanop_list_ = another_channel.chanop_list_;
        this->user_list_ = another_channel.user_list_;
        this->invited_users_ = another_channel.invited_users_;
        this->creation_time_ = another_channel.creation_time_;
    }
}

Channel::~Channel(){}

// GETTERS
std::string Channel::get_chnl_name() const
{ return this->channel_name_; }

std::string Channel::get_chnl_topic() const
{ return this->topic_; }

std::string Channel::get_members_names() const
{
    std::map<int, std::string>::const_iterator it;
    it = user_list_.begin();

    std::ostringstream names;
    std::string prefix;
    while(it != user_list_.end())
    {
        is_chnl_op(it->second)? prefix = "@" : prefix = " ";
        names << prefix << it->second;
        names << " ";
        ++it;
    }
    return (names.str());
}

std::string Channel::creation_time() const
{
    return creation_time_;
}

// VERIFICATIONS 

bool Channel::is_chnl_op(const std::string usr_nick) const
{
    std::map<int, std::string>::const_iterator chanop_it;
    chanop_it = chanop_list_.begin();
    while (chanop_it != chanop_list_.end())
    {
        if (chanop_it->second == usr_nick)
            return (true);
        ++chanop_it;
    }
    return (false);
}

bool Channel::is_chnl_usr(const std::string usr_nick) const
{
    std::map<int, std::string>::const_iterator usr_it;
    usr_it = user_list_.begin();
    while (usr_it != user_list_.end())
    {
        if (usr_it->second == usr_nick)
            return (true);
        ++usr_it;
    }
    return (false);
}


// JOIN

void Channel::add_user(const User new_user)
{
    std::cout << "=> add_user " << new_user.nick << " \n";
    if (length_ == 0)
    {
        chanop_list_[new_user.usr_fd] = new_user.nick;
        std::cout << "=> add_user: " << new_user.nick << " is added as chanop\n";
    }
    user_list_[new_user.usr_fd] = new_user.nick;
    std::cout << "=> add_user: " << new_user.nick << " is added as just user\n";

    // all_fds_.insert(new_user.usr_fd);
    length_++;
    // users_[usr] = User(usr);
}

bool Channel::channel_join(const User new_user, std::string key, std::string& returned_error)
{
    std::cout << "=> join func\n";

    std::stringstream answer;
    // Already exists : nothing happens
    if (user_list_.find(new_user.usr_fd) != user_list_.end())
        return true;

    if (k_mode_ == true && (key.empty() || key != key_ ))
    {
        std::cout << "BAD KEY : \"" << key << "\" but, expected \"" << key_
                  << "\"\n";
        answer << ":MiniIRCd 475 "
               << new_user.nick << " "
               << channel_name_ << " :Cannot join channel (+k)";
        returned_error =  answer.str(); 
        return false;
    }
    if (i_mode_ == true)
    {
        if ((invited_users_.find(new_user.nick)) == invited_users_.end())
        {
            returned_error = ":MiniIRCd 473 " + new_user.nick + " " + channel_name_ + " :Cannot join channel (+i)";
            return false;
        }
        invited_users_.erase(new_user.nick);
    }
    if (l_mode_ == true && max_length_ > 0)
    {
        if (user_list_.size() >= static_cast<size_t>(max_length_))
        {
            returned_error = ":MiniIRCd 471 " + new_user.nick + " " + channel_name_ + " :Cannot join channel (+l)";
            return false;
        }
    }
    add_user(new_user);
    return true;
}

// MODE

void Channel::channel_mode(std::vector<std::string> mode_params, const User& user, std::string& server_reply)
{
    // "mode_params" begins with "+ikl..."
    if (mode_params.empty())
    {
        show_channel_modes(user.nick, server_reply);
        return;
    }
    else
    {
        /* IRSSI might ask for channel's banlist "#channel b" -> ignored */
        if (mode_params[0] == "b")
            return;

        std::cout << "=> channel_mode " << mode_params[0];
        if (mode_params.size() > 1)
            std::cout << " " << mode_params[1];
        std::cout << "\n";

        if (!is_chnl_op(user.nick))
        {
            // server_reply = "482 " + user_name + " " + channel_name_ + " :You're not channel operator";
            server_reply = ":MiniIRCd 482 " + user.nick + " "
                         + channel_name_ + " "
                         + " :You're not channel operator";
            return;      
        }
        else
        {
            std::string modes = mode_params[0];
            std::vector<std::string> mode_arguments;
            if (mode_params.size() > 1)
                mode_arguments.insert(mode_arguments.begin(),
                                mode_params.begin() + 1,
                                mode_params.end()
                                      );

            std::string added_modes;
            std::string canceled_modes;
            std::string added_arguments;
            std::string canceled_chanops;

            /* "modes" can be:
               "+kl-o+t".
               with mode arguments like:
               "key" "new_chanop".
               So we will need to make +kl, then -o, then +t:
               adding, then cancelling, then again adding modes.
            */
            while (!modes.empty())
            {
                if (modes[0] == '+')
                    add_mode(modes, mode_arguments, added_modes, added_arguments);
                else if (modes[0] == '-')
                    cancel_mode(modes, mode_arguments, canceled_modes, canceled_chanops);
            }
            
            if (!added_modes.empty() || !canceled_modes.empty())
            {
                /* The type of message sent to everyone if channel's modes have changed:
                   ":changer's_hostmask MODE #channel_name +kl-ot k_arg l_arg o_arg <no arg for t>" */

                std::string all_mode_arguments;
                std::ostringstream modes_changed;
                modes_changed << ":" << user.get_host_mask() << " "
                              << "MODE " << get_chnl_name() << " ";
                
                if (!added_modes.empty())
                {
                    modes_changed << "+" << added_modes;
                    all_mode_arguments += added_arguments;
                }
                if (!canceled_modes.empty())
                {
                    modes_changed << "-" << canceled_modes;
                    all_mode_arguments += canceled_chanops;
                }
                if (!all_mode_arguments.empty())
                {
                    std::string::iterator it = all_mode_arguments.end();
                    --it;
                    if (*it == ' ')
                        all_mode_arguments.erase(it);
                
                    modes_changed << " " << all_mode_arguments;
                }
                
                
                std::cout << "\n\n(CHANNEL MODE), message envoyé à tout le monde: \""
                          << modes_changed.str() << "\"\n\n";
                // server_reply = modes_changed.str();
                alert_all_users(modes_changed.str(), -1);

                std::cout << "la nouvelle KEY = \"" << key_ << "\"\n";
                
            }    
        }
    }
    return ;
}


void Channel::add_mode(std::string& modes, std::vector<std::string>& mode_arguments, std::string& added_modes, std::string& added_arguments)
{
    std::cout << "=> add_mode func\n";
    
    // uint8_t all_modifs = 0;
    std::string other_gr_mate; // for +o
    std::string::iterator the_mode = modes.begin();
    size_t argument_counter = 0; //is for k,l,o,t : they need other parameters
    size_t arg_total = mode_arguments.size();

    // the_mode++;
    while (the_mode != modes.end())
    {
        ++the_mode;
        int mode_letter = *the_mode;
        switch (mode_letter)
        {
            case INVITE:
                if (!i_mode_)
                {
                    // all_modifs |= 1;
                    i_mode_ = true;
                    added_modes += "i";
                    // std::cout << this->channel_name << " : mode +i "
                    //             << std::endl;
                }
                break;
            case KEY:
                if (argument_counter < arg_total)
                {
                    std::stringstream ss;
                    ss << mode_arguments[argument_counter];

                    //"key" syntax is quite permissive
                    if (ss.str() != "x")
                    {
                        // all_modifs |= 2;
                        k_mode_ = true;
                        key_ = ss.str();
                        std::cout << "\n\n\n(ADD MODE) clef a changé: \"" << key_ << "\"\n";
                        added_modes += "k";
                        added_arguments += key_
                                        + " ";                        
                    }
                    argument_counter++;
                    // std::cout << this->channel_name << " : mode +k "
                    //             << this->key << std::endl;
                }
                break;
            case LENGTH:
                if (argument_counter < arg_total)
                {
                    max_length_ = std::atoi((mode_arguments[argument_counter]).c_str());
                    if (max_length_ != 0)
                    {
                        // all_modifs |= 4;
                        l_mode_ = true;
                        added_modes += "l";
                        added_arguments += mode_arguments[argument_counter]
                                        + " ";
                        // std::cout << this->channel_name << " : mode +l "
                        //             << this->max_length << std::endl;
                    }
                    argument_counter++;
                }
                break;
            case OPER:
                if (argument_counter < arg_total)
                {
                    other_gr_mate = mode_arguments[argument_counter];
                    if (is_chnl_usr(other_gr_mate))
                    {
                        std::map<int, std::string>::iterator map_it;
                        map_it = user_list_.begin();
                        while (map_it != user_list_.end())
                        {
                            if (map_it->second == other_gr_mate &&
                                invited_users_.find(other_gr_mate)
                                == invited_users_.end())
                            {
                                chanop_list_[map_it->first] = other_gr_mate;
                                std::cout << "=> add_mode: " << map_it->first << " is added as chanop\n";
                                added_modes += "o";
                                added_arguments += mode_arguments[argument_counter]
                                                + " ";
                            }
                            ++map_it;
                        }
                    }
                    other_gr_mate.clear();
                    argument_counter++;
                } 
                break;
            case TOPIC:
                if (!t_mode_)
                {
                    // all_modifs |= 16;
                    t_mode_ = true;
                    added_modes += "t";
                }
                break;
            case MINUS_SIGN:
                // Put modes.begin() on the minus sign
                std::cout << "\nMINUS FOUND in MODES\n";
                std::string modes_starting_with_minus;
                modes_starting_with_minus.insert(modes_starting_with_minus.begin(),
                                            the_mode, modes.end());
                modes = modes_starting_with_minus;

                if (argument_counter <= mode_arguments.size())
                {
                    std::vector<std::string>buffer;
                    buffer.insert(buffer.begin(), 
                        mode_arguments.begin() + argument_counter,
                            mode_arguments.end());
                    mode_arguments.clear();
                    mode_arguments = buffer;
                }
                return;
        }
    }

    // All modes hav been read
    modes.clear();
    return;
    
    std::cout << "\n\n(AFTER ADD_MODE SWITCH):\nmodes: " << modes
              << "\nmode_arguments: ";
    size_t i = 0;
    while (i < mode_arguments.size())
    {
        std::cout << mode_arguments[i] << " ";
        i++;
    }
    std::cout << "\n";
    std::cout << "->> the_mode is pointing at \"" << *the_mode << "\"\n\n";
}

void Channel::cancel_mode(std::string& modes, std::vector<std::string>& mode_arguments, std::string& canceled_modes, std::string& canceled_chanops)
{
    // Only "-o" needs mode argument

    std::cout << "=> cancel_mode func MODES : " << modes << "\n";

    size_t argument_counter = 0; 
    size_t arg_total = mode_arguments.size();
    std::string other_gr_mate; // for -o
    std::string::iterator the_mode = modes.begin();

    while (the_mode != modes.end())
    {
        ++the_mode;
        int mode_letter = *the_mode;
        switch (mode_letter)
        {
            case INVITE:
            if (i_mode_)
            {
                i_mode_ = false;
                canceled_modes += "i";
                // all_modifs |= 1;
            }
            break;
            case KEY:
            if (k_mode_)
            {
                k_mode_ = false;
                canceled_modes += "k";
                // all_modifs |= 2;
            }
            break;
            case LENGTH:
            if (l_mode_)
            {
                l_mode_ = false;
                max_length_ = 0;
                canceled_modes += "l";
                // all_modifs |= 4;
            }
            break;
            case OPER:
            // whether the other user was a chanop or not
            if (argument_counter < arg_total)
            {
                std::cout << "(CANCEL MODE) -o called on "<< other_gr_mate << "\n";
                other_gr_mate = mode_arguments[argument_counter];
                if (is_chnl_usr(other_gr_mate))
                {
                    std::map<int, std::string>::iterator ch_lit;
                    ch_lit = chanop_list_.begin();
                    while (ch_lit != chanop_list_.end())
                    {
                        if (ch_lit->second == other_gr_mate)
                        {
                            // all_modifs |= 8;
                            chanop_list_.erase(ch_lit->first);
                            std::cout << "=> cancel_mode: " << ch_lit->second
                                      << " is NOT chanop anymore\n";
                            canceled_modes += "o";
                            canceled_chanops + other_gr_mate + " ";
                            break;
                        }                        
                        ++ch_lit;
                    }
                }
                argument_counter++;
            } 
            break;
            case TOPIC:
                if (t_mode_)
                {
                    t_mode_ = false;
                    canceled_modes += "t";
                    // all_modifs |= 16;
                }
                break;
            case PLUS_SIGN:
                // Put modes.begin() on the plus sign
                std::string modes_starting_with_plus;
                modes_starting_with_plus.insert(modes_starting_with_plus.begin(),
                                            the_mode, modes.end());
                modes = modes_starting_with_plus;

                if (argument_counter <= mode_arguments.size())
                {
                    std::vector<std::string>buffer;
                    buffer.insert(buffer.begin(), 
                        mode_arguments.begin() + argument_counter,
                            mode_arguments.end());
                    mode_arguments.clear();
                    mode_arguments = buffer;
                }
                return;
        }
    }
    // All modes have been read
    modes.clear();
    return;
}

void Channel::show_channel_modes(const std::string& user_name, std::string& server_reply)
{
    std::ostringstream channel_creation_moment;
    std::stringstream mode_arguments;
    std::ostringstream show_modes;
    show_modes << ":MiniIRCd 324 "
               << user_name << " "
               << channel_name_ << " +";
    if (i_mode_)
        show_modes << "i";
    if (k_mode_)
    {
        show_modes << "k";
        mode_arguments << key_ << " ";
    }
    if (l_mode_)
    {
        show_modes << "l";
        mode_arguments << max_length_ << " ";
    }
    if (t_mode_)
        show_modes << "t";

    channel_creation_moment << ":MiniIRCd 329 "
                            << user_name << " "
                            << channel_name_ << " "
                            << creation_time_;

    server_reply = show_modes.str() + " " + mode_arguments.str() + "\r\n"
                 + channel_creation_moment.str();
    return ;
}

// PART

void Channel::channel_part(const User parting_user)
{
    std::cout << "=> channel_part on " << parting_user.nick << "\n";
    
    std::map<int, std::string>::iterator map_it;

    map_it = user_list_.find(parting_user.usr_fd);
    if (map_it != user_list_.end())
    {
        user_list_.erase(parting_user.usr_fd);
        std::cout << "=> channel_part: " << parting_user.nick
                  << " is NOT channel user anymore\n";
    }
    else
        return ;
    map_it = chanop_list_.find(parting_user.usr_fd);
    if (map_it != chanop_list_.end())
    {
        chanop_list_.erase(parting_user.usr_fd);
        std::cout << "=> channel_part: " << parting_user.nick
                  << " is NOT chanop anymore\n";
    }

    std::set<std::string>::iterator set_it;
    set_it = invited_users_.find(parting_user.nick);
    if (set_it != invited_users_.end())
        invited_users_.erase(parting_user.nick);
    
    // all_fds_.erase(parting_user.usr_fd);
    --length_;
}

// INVITE

bool Channel::channel_invite(const std::string inviter_nick, const std::string user_nick, std::ostringstream& server_reply)
{
    if (!is_chnl_usr(inviter_nick))
    {
        server_reply << ":MiniIRCd 442 "
                     << inviter_nick << " "
					 << get_chnl_name()
					 << " :You're not on that channel";
		return (false);
    }
    if (i_mode_ && !is_chnl_op(inviter_nick))
    {
        server_reply << ":MiniIRCd 482 "
                     << inviter_nick << " "
					 << get_chnl_name()
					 << " :You're not channel operator";
		return (false);
    }
    if (is_chnl_usr(user_nick))
    {
	    // "<client> <nick> <channel> :is already on channel"
        server_reply << ":MiniIRCd 443 "
                     << inviter_nick << " "
					 << user_nick
					 << " :is already on channel " << get_chnl_name();
		return (false);
    }

    server_reply << ":MiniIRCd 341 "
	             << inviter_nick << " "
	             << user_nick << " "
	             << get_chnl_name();    
    invited_users_.insert(user_nick);
    return (true);
}

// TOPIC

bool Channel::channel_change_topic(const std::string& user_nick, std::string new_topic, std::ostringstream& os)
{
    if (t_mode_ && !is_chnl_op(user_nick))
    {
        os << ":MiniIRCd 482 "
           << get_chnl_name()
           << " :You're not channel operator";
        return (false);
    }

    topic_ = new_topic;
    os << ":MiniIRCd 332 "
	   << user_nick << " "
	   << get_chnl_name()
	   << " :" << topic_;
    return (true);
}
