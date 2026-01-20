/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MiniIRCd.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:53:18 by dgerhard          #+#    #+#             */
/*   Updated: 2026/01/20 20:03:26 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <string>
#include <map>
#include <vector>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <csignal>

#define MAX_NICKLEN 10
#define OPER_PASSWORD "operpass"
#define MAXLINE 512
#define LISTEN_BACKLOG 16
#define MAX_EAGAIN_RETRIES 5
#define CHANNELLEN 20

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

	std::map<std::string, int> nick_map_;
	std::map<std::string, int>::iterator nicks_it_;
	std::vector<struct pollfd> pfds_;

	std::map<int, User> users_;
	std::map<int, User>::iterator usr_it_;

	// channel's name + list of its members' fds
	std::map<std::string, std::vector<int> > chnl_members_;
	std::map<std::string, std::vector<int> >::iterator chnl_mem_it_;
	// list of channels, listed by names
	std::map<std::string, Channel> channels_;
	std::map<std::string, Channel>::iterator chnls_it_;

	int find_pollfd_index(int fd);
	void flush_outgoing(int idx);
	void sendLine(int fd, const std::string& line);
	// void send_numeric(int fd, const std::string& target, int code, const std::string& msg);

	int make_listen();
	void handle_ping(const IRCMessage& msg, const int& fd);
	bool handle_pass(const IRCMessage& msg, const int& fd, int i);
	void handle_nick(const IRCMessage& msg, const int& fd);
	bool nickname_verified(std::string& newnick, int fd);
	bool handle_user(const IRCMessage& msg, const int& fd);
	void handle_join(const IRCMessage& msg, const int& fd);
	void single_join(std::string chan, std::string key, const int fd);
	bool join_channel(Channel& existing_channel, const std::string user_nick, const std::string key, std::string& detected_error);
	void join_channel_info(bool new_chanop, Channel joined_channel, int fd, const std::string nick);
	bool join_has_error(std::string& channel_name, const int fd);
	bool channelname_verified(std::string& channel_name);
	bool join_new_channel(const std::string channel_name, const std::string user_name, const int fd);
	void handle_part(const IRCMessage& msg, const int& fd);
	void handle_privmsg(const IRCMessage& msg, const int& fd);
	void handle_quit(const std::string reason, const int fd, int i);
	void handle_cap(const IRCMessage& msg, const int& fd);
	void handle_who(const IRCMessage& msg, const int& fd);
	void handle_mode(User& actual_user, IRCMessage msg);
	void handle_oper(const IRCMessage& msg, const int fd);
	bool handle_kill(const int killer_fd, const IRCMessage& msg);
	void handle_invite(const IRCMessage& msg, const int inviter_fd);
	void handle_kick(const IRCMessage& msg, const int kicker_fd);
	void handle_topic(const IRCMessage& msg, const int client_fd);
	void handle_command(const std::string cmd, const IRCMessage msg, int client_fd, User actual_user, int i);

};

#include "Channel.hpp"
#include "User.hpp"
#include "IRCParser.hpp"

