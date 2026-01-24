/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MiniIRCd.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:53:18 by dgerhard          #+#    #+#             */
/*   Updated: 2026/01/24 20:01:08 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <string>
#include <map>
#include <vector>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <csignal>
#include <cctype>

#define MAX_NICKLEN 10
#define OPER_PASSWORD "operpass"
#define MAXLINE 512
#define LISTEN_BACKLOG 16
#define MAX_EAGAIN_RETRIES 5
#define CHANNELLEN 20
#define CHANLIMIT 5

struct IRCMessage;
class Channel;
class User;

// struct Client {
// 	int fd;
// 	std::string nick;
// 	std::string user;
// 	std::string real;
// 	bool registered;
// 	bool pass_ok;
// 	std::string inbuf;
// 	std::string outbuf;
// 	Client(): fd(-1), registered(false), pass_ok(false) {}
// };

class MiniIRCd {
public:
	static volatile sig_atomic_t shutdown;

	MiniIRCd(const std::string& port, const std::string& password = " ");
	~MiniIRCd();
	
	int run(); // blocking run loop, returns 0 on clean exit

private:
	std::string oper_password_;
	std::string port_;
	std::string server_password_;
	int listenfd_;

	// std::map<std::string, int> nick_map_;
	// std::map<std::string, int>::iterator nicks_it_;
	std::vector<struct pollfd> pfds_;

	std::map<int, User> users_;
	std::map<int, User>::iterator usr_it_;

	// channel's name + list of its members' fds
	std::map<std::string, std::vector<int> > chnl_members_;
	std::map<std::string, std::vector<int> >::iterator chnl_mem_it_;
	// list of channels, listed by names
	std::map<std::string, Channel> channels_;
	std::map<std::string, Channel>::iterator chnls_it_;


	// So we won't need nick_map_ anymore:
	bool existing_user(const std::string& user_nickname, int& fd);
	
	int find_pollfd_index(const int& fd);
	void flush_outgoing(const int& idx);
	void sendLine(const int& fd, const std::string& line);
	// void send_numeric(int fd, const std::string& target, int code, const std::string& msg);

	int make_listen();
	void handle_ping(const IRCMessage& msg, const int& fd);
	bool handle_pass(const IRCMessage& msg, const int& fd, const int& i);
	void handle_nick(const IRCMessage& msg, const int& fd);
	bool nickname_verified(std::string& newnick, const int& fd);
	bool handle_user(const IRCMessage& msg, const int& fd);
	void handle_join(const IRCMessage& msg, const int& fd);
	void single_join(std::string channel_name, const std::string key, const int& fd);
	void joined_channel_info(const bool new_chanop, const Channel& joined_channel, const User& new_user);
	bool join_has_error(std::string& channel_name, const int& fd);
	bool channelname_verified(std::string& channel_name);
	bool join_new_channel(const std::string& channel_name, const User& new_user);
	bool join_channel(Channel& existing_channel, const User& new_user, const std::string& key, std::string& detected_error);
	void handle_part(const IRCMessage& msg, const int& fd);
	void single_part(std::string channel_name, const std::string& reason, const int& fd);

	void handle_privmsg(const IRCMessage& msg, const int& fd);
	void privmsg_to_channel(const User& sender, const std::string& target, const std::string& text);
	void privmsg_to_user(const User& sender, const std::string& target, const std::string& text);

	void handle_quit(const std::string& reason, int fd, const int i);
	void handle_cap(const IRCMessage& msg, const int& fd);
	void handle_who(const IRCMessage& msg, const int& fd);
	void handle_mode(const IRCMessage& msg, const int& fd);
	void handle_oper(const IRCMessage& msg, const int& fd);
	bool handle_kill(const IRCMessage& msg, const int& killer_fd);
	void handle_invite(const IRCMessage& msg, const int& inviter_fd);
	void handle_kick(const IRCMessage& msg, const int& kicker_fd);
	void handle_topic(const IRCMessage& msg, const int& client_fd);
	void handle_command(const std::string& cmd, const IRCMessage msg, const int& client_fd, User& actual_user, const int& i);
};

#include "Channel.hpp"
#include "User.hpp"
#include "IRCParser.hpp"

