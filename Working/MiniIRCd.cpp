/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MiniIRCd.cpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:58:49 by dgerhard          #+#    #+#             */
/*   Updated: 2026/01/24 21:47:59 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// MY COMMENT AGAIN

#include "MiniIRCd.hpp"
#include "IRCParser.hpp"

#include <sstream>
#include <stdexcept>
// #include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h> 
#include <poll.h>
#include <errno.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdio.h>

// #include <iostream>
// #include <sstream>
// #include <algorithm>


volatile sig_atomic_t MiniIRCd::shutdown = 0;

static void signal_handler(int signum) {
	(void)signum;
	MiniIRCd::shutdown = 1;
}

MiniIRCd::MiniIRCd(const std::string& port, const std::string& password)
	: oper_password_("operpass"), port_(port), server_password_(password), listenfd_(-1) {}

MiniIRCd::~MiniIRCd() {
	if (listenfd_ != -1)
		close(listenfd_);
}

int MiniIRCd::make_listen() {
	struct addrinfo hints, *res, *rp;
	int listenfd = -1, yes = 1;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;
	if (getaddrinfo(NULL, port_.c_str(), &hints, &res) != 0)
		return -1;
	for (rp = res; rp; rp = rp->ai_next) {
		listenfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
		if (listenfd < 0)
			continue;
		setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
		if (bind(listenfd, rp->ai_addr, rp->ai_addrlen) == 0)
			break;
		close(listenfd);
		listenfd = -1;
	}
	freeaddrinfo(res);
	if (listenfd < 0)
		return -1;
	if (listen(listenfd, LISTEN_BACKLOG) < 0) {
		close(listenfd);
		return -1;
	}
	fcntl(listenfd, F_SETFL, O_NONBLOCK);
	return listenfd;
}

int MiniIRCd::find_pollfd_index(const int& fd) {
	for (size_t i = 0; i < pfds_.size(); ++i) {
		if (pfds_[i].fd == fd) return (int)i;
	}
	return -1;
}

void MiniIRCd::flush_outgoing(const int& idx) {
	if (idx < 0 || (size_t)idx >= pfds_.size()) return;
	int fd = pfds_[idx].fd;
	User &u = users_.at(fd);
	while (!u.outbuf.empty()) {
		ssize_t n = ::send(fd, u.outbuf.data(), u.outbuf.size(), MSG_NOSIGNAL);
		if (n > 0) {
			u.outbuf.erase(0, (size_t)n);
			continue;
		}
		if (n == -1) {
			if (errno == EINTR) continue;
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				// socket not writable now; keep data in outbuf and wait for next POLLOUT
				return;
			}
			// unrecoverable error -> close client
			std::cerr << "flush_outgoing: send error fd=" << fd << " errno=" << errno << "\n";
			// best-effort cleanup: simulate quit (use existing handler)
			handle_quit("leaving", fd, idx);
			return;
		}
		// n == 0 means peer closed -> cleanup
		handle_quit("leaving", fd, idx);
		return;
	}
	// if we drained the buffer, stop listening for POLLOUT
	pfds_[idx].events &= ~POLLOUT;
	pfds_[idx].events |= POLLIN;
}

void MiniIRCd::sendLine(const int& fd, const std::string& line)
{
	std::string out = line + "\r\n";
	if (out.empty()) return;
	
	User u = users_.at(fd);
	ssize_t n = ::send(fd, out.data(), out.size(), MSG_NOSIGNAL);
	if (n > 0) {
		if ((size_t)n == out.size()) {
			return; // fully sent
		}
		// partial send: buffer remainder
		u.outbuf.append(out.data() + n, out.size() - (size_t)n);
	} else if (n == -1) {
		if (errno == EINTR) {
			// try again once
			n = ::send(fd, out.data(), out.size(), MSG_NOSIGNAL);
			if (n > 0) {
				if ((size_t)n == out.size()) return;
				u.outbuf.append(out.data() + n, out.size() - (size_t)n);
			} else if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
				u.outbuf.append(out);
			} else {
				std::cerr << "sendLine: unrecoverable send error fd=" << fd << " errno=" << errno << "\n";
				int idx = find_pollfd_index(fd);
				handle_quit("leaving", fd, idx);
				return;
			}
		} else if (errno == EAGAIN || errno == EWOULDBLOCK) {
			// socket would block: queue entire message
			u.outbuf.append(out);
		} else {
			std::cerr << "sendLine: unrecoverable send error fd=" << fd << " errno=" << errno << "\n";
			int idx = find_pollfd_index(fd);
			handle_quit("leaving", fd, idx);
			return;
		}
	} else {
		// n == 0: peer closed
		int idx = find_pollfd_index(fd);
		handle_quit("leaving", fd, idx);
		return;
	}

	// ensure we will be notified when socket becomes writable
	int idx = find_pollfd_index(fd);
	if (idx >= 0) {
		pfds_[idx].events |= POLLOUT;
	}
}

static void debug_print_raw(const std::string &label, const std::string &s) {
	// print printable chars and hex for others (helps to see CR/LF/extra bytes)
	std::cerr << label << ": ";
	for (size_t i = 0; i < s.size(); ++i) {
		unsigned char c = static_cast<unsigned char>(s[i]);
		if (c >= 0x20 && c <= 0x7e) std::cerr << s[i];
		else {
			char buf[8];
			snprintf(buf, sizeof(buf), "\\x%02x", c);
			std::cerr << buf;
		}
	}
	std::cerr << std::endl;
}

// static std::string nick_or_fd(const User& u) {
// 	if (!u.nick.empty()) return u.nick;
// 	std::ostringstream os; os << "fd " << u.usr_fd; return os.str();
// }

// void MiniIRCd::send_numeric(int fd, const std::string& target, int code, const std::string& msg) {
// 	std::ostringstream os;
// 	std::string tgt = target.empty() ? "*" : target;
// 	std::string text = msg;
// 	if (!text.empty() && text[0] == ':') text = text.substr(1);
// 	os << ":" << "miniircd" << " " << std::setw(3) << std::setfill('0') << (code)
// 		<< " " << tgt << " :" << text;
// 	sendLine(fd, os.str());
// }

bool MiniIRCd::existing_user(const std::string& user_nickname, int& fd)
{
	fd = -1;
	usr_it_ = users_.begin();
	while (usr_it_ != users_.end())
	{
		if (usr_it_->second.nick == user_nickname)
		{	
			fd = usr_it_->second.usr_fd;
			return (true);
		}
		++usr_it_;
	}
	return (false);
}

void MiniIRCd::handle_ping(const IRCMessage& msg, const int& fd)
{
	if (!msg.trailing.empty()) {
		std::ostringstream os; os << "PONG :" << msg.trailing;
		sendLine(fd, os.str());
	} else if (!msg.params.empty()) {
		std::ostringstream os; os << "PONG :" << msg.params[0];
		sendLine(fd, os.str());
	}
}

// NICK

bool MiniIRCd::nickname_verified(std::string& newnick, const int& fd)
{
	if (!((newnick[0] >= 'A' && newnick[0] <= 'Z')
		|| (newnick[0] >= 'a' && newnick[0] <= 'z')))
	{
		sendLine(fd, ":MiniIRCd 432 " + newnick + " :Erroneus nickname " + newnick);
		return false;
	}
	
	newnick.resize(MAX_NICKLEN);
	for (size_t i = 0; i < newnick.size(); ++i)
	{
		char ch = newnick[i];
		if (!isalnum(ch) &&
				(ch != '[' && ch != ']' &&
				ch != '{' && ch != '}' &&
				ch != '|' && ch != '\\'
			))
		{
			newnick.resize(i);
			break;
		}
	}
	return true;
}

void MiniIRCd::handle_nick(const IRCMessage& msg, const int& fd)
{
	std::cout << "\n=> handle_nick\n\n";
	
	std::string newnick;
	std::string orignick;
	std::ostringstream os;

	if (!msg.params.empty())
		newnick = msg.params[0];
	else
	{
		// for '/nick "" '
		sendLine(fd, ":MiniIRCd 431 * :No nickname given");
		return;
	}

	if (newnick[0] == ':')
		newnick = newnick.substr(1);
	
	if (existing_user(newnick, *(int[]){42}))
	{
		os << ":MiniIRCd 433 * ";
		os << newnick;
		os << " :Nickname is already in use";
		sendLine(fd, os.str());
		return ;
	}
	
	User& u = users_.at(fd);
	if (!server_password_.empty() && !u.pass_ok)
	{
		sendLine(fd, ":MiniIRCd 464 * :Password required to set your nickname");
		return ;
	}
	// nickname syntax verification
	if (!nickname_verified(newnick, fd))
		return ;

	orignick = u.nick;
	u.nick = newnick;
	// First registration
	if (orignick.empty() && !u.registered && !newnick.empty())
	{
		IRCMessage msg_for_user;
		msg_for_user.params.push_back(newnick); 
		msg_for_user.trailing = newnick;
		
		// The first nickname is set only if user registration succeeded
		if (handle_user(msg_for_user, fd))
		{
			os << ":" << newnick << " NICK :" << newnick;
			sendLine(fd, os.str());
		}
		else
		{
			u.nick = "";
			return ; 
		}
	}
	else // Tell the other users that smbdy changed his nick
	{
		std::ostringstream nick_change;

		this->usr_it_ = users_.begin();
		while (this->usr_it_ != users_.end())
		{
			int another_user = this->usr_it_->first;
			nick_change.str("");
			nick_change.clear();
			nick_change << ":" << orignick;
			nick_change << "!~" << u.user;
			nick_change << "@localhost NICK :";
			nick_change << newnick;
			sendLine(another_user, nick_change.str());
			this->usr_it_++;

			//update the list of nicknames of each channel, where this user is
			std::set<std::string>::iterator set_it;
			set_it = u.joined_channels.begin();
			while (set_it != u.joined_channels.end())
			{
				std::map<std::string, Channel>::iterator channel_finder;
				channel_finder = channels_.find(*set_it);
				if (channel_finder != channels_.end())
				{
					Channel& one_channel = channel_finder->second;
    				one_channel.update_members_lists(newnick, fd);
				}
				++set_it;
			}   
		}
		   
	}

	// SUCCESS, update nick_map_
	// if (!orignick.empty())
	// 	nick_map_.erase(orignick);
	// nick_map_[newnick] = fd;
	// chnl_members_ not updated
	return ;
	
}

// USER

/* Syntax example :
   USER username 0 * username
   USER <username> <mode> <unused> <realname>
   The <username> is stored in msg.params[0], the <realname> in msg.trailing.
   The following parameters don't matter :
   <mode> : 0-8 , 0 = no special mode .
   <unused> : often written as "*" . */

bool MiniIRCd::handle_user(const IRCMessage& msg, const int& fd)
{
	// if (msg.params.size() < 3) {
	if (msg.params.empty() || msg.trailing.empty()) {
		sendLine(fd, ":MiniIRCd 461 USER :Not enough parameters");
		return false;
	}
		
	User& u = users_.at(fd);
	if (!server_password_.empty() && !u.pass_ok) {
		sendLine(fd, ":MiniIRCd 464 * :Password required");
		return false;
	}

	u.user = msg.params[0];
	u.real = msg.trailing;
	if (!u.nick.empty() && !u.registered)
	{
		u.registered = true;
		std::ostringstream os;
		os << ":MiniIRCd 001 ";
		os << u.real;
		os << " :\033[94m";
		os << "Welcome to MiniIRCd, ";
		os << u.real << "!";
		os << "\033[37m";
		sendLine(fd, os.str());
		// Whether we send only 001 message
		// or all the "welcome sequence" 001-005
		// won't change IRSSI behaviour : it's only informative
		return true;
	}
	return false;
}

// JOIN

bool MiniIRCd::channelname_verified(std::string& channel_name)
{
	if (channel_name.size() > CHANNELLEN)
		channel_name.resize(CHANNELLEN);
	
	for (size_t i = 0; i < channel_name.size(); ++i)
	{
		if (channel_name[i] < 33 || channel_name[i] > 126
			|| channel_name[i] == ',')
		{
			if (i == 0)
				return (false);
			channel_name.substr(0, i);
		}
	}
	return (true);
}

bool MiniIRCd::join_has_error(std::string& channel_name, const int& fd)
{
	std::ostringstream	os;
	if (channel_name.empty())
	{
		os << ":MiniIRCd 461 " << fd
		   << " JOIN :Not enough parameters";
		sendLine(fd, os.str());
		return (true);
	}
	
	//max channel name length (including #) is 20 characters
	if (!channelname_verified(channel_name))
	{
		os << ":MiniIRCd 476 " << fd
		   << " " << channel_name
		   << " JOIN :Bad Channel Name";
		sendLine(fd, os.str());
		return (true);
	}

	User user = users_.at(fd);
	if (user.joined_channels.size() == CHANLIMIT)
	{
		os << ":MiniIRCd 405 " << fd
		   << " " << channel_name
		   << " :You have joined too many channels";
		sendLine(fd, os.str());
		return (true);
	}
	
	return (false);
}

bool MiniIRCd::join_new_channel(const std::string& channel_name, const User& new_user)
{
	std::cout << "\n==> " << new_user.nick << " joined a NEW channel : " << channel_name << "\n";
	channels_[channel_name] = Channel(channel_name, new_user);
	// chnl_members_[channel_name].push_back(fd);
	return (true);
}

bool MiniIRCd::join_channel(Channel& existing_channel, const User& new_user, const std::string& key, std::string& detected_error)
{
	std::cout << "=> join_channel " << existing_channel.get_chnl_name() << ", key: " << key << "\n";
	
	bool join_success;
	join_success = existing_channel.channel_join(new_user, key, detected_error);
	if (!join_success)
		return (false);

	std::cout << "\n==> " << new_user.nick << " joined a channel : "
	          << existing_channel.get_chnl_name() << "\n";
	return (true);
}

void MiniIRCd::joined_channel_info(const bool new_chanop, const Channel& joined_channel, const User& new_user)
{
	std::string chan = joined_channel.get_chnl_name();

	if (new_chanop)
	{
		std::ostringstream msg_for_chanop;
		msg_for_chanop << ":MiniIRCd MODE " << chan << " +o " << new_user.usr_fd;
		sendLine(new_user.usr_fd, msg_for_chanop.str());
	}

	if (!joined_channel.get_chnl_topic().empty())
	{
		std::ostringstream topic;
		topic.str("");
		topic.clear();
		topic << ":MiniIRCd 332 " << new_user.nick << " " << chan << " :" << joined_channel.get_chnl_topic();
		sendLine(new_user.usr_fd, topic.str());
	}

	std::ostringstream names;
	names << ":MiniIRCd 353 " << new_user.nick
	      << " = " << chan << " :" << joined_channel.get_members_names();
	sendLine(new_user.usr_fd, names.str());
	
	std::ostringstream endnames;
	endnames << ":MiniIRCd 366 " << new_user.nick << " " << chan << " :End of /NAMES list.";
	sendLine(new_user.usr_fd, endnames.str());

	/* No need to send channel's creation time here, because
	   IRSSI will ask for it with MODE just after joining.

	std::ostringstream crea_time;
	crea_time << ":MiniIRCd 329 " << new_user.nick << " " << chan << " " << joined_channel.creation_time();
	sendLine(new_user.usr_fd, crea_time.str()); */
	return;
}

void MiniIRCd::single_join(std::string channel_name, const std::string key, const int& fd)
{
	std::cout << "\n\n=> single_join " << channel_name << ", key: " << key << "\n";
	
	if (join_has_error(channel_name, fd))
	{
		std::cout << "=> join_has_error " << channel_name << ", key: " << key << "\n";
		return;
	}

	if (channel_name[0] != '#')
		channel_name = "#" + channel_name;
	
	User& usr = users_.at(fd);
	bool new_chanop = false;
	std::string detected_error = "";
	this->chnls_it_ = channels_.find(channel_name);
	
	if (this->chnls_it_ == channels_.end())
		new_chanop = join_new_channel(channel_name, usr);
	else
	{
		if (!join_channel(this->chnls_it_->second, usr, key, detected_error))
		{
			sendLine(fd, detected_error);
			return;
		}
		// chnl_members_[channel_name].push_back(fd);
	}

	// Warn all channel members :
	std::ostringstream joinmsg;
	joinmsg << ":" << usr.get_host_mask()
	        << " JOIN :" << channel_name;
	
	// for (size_t k = 0; k < chnl_members_[chan].size(); ++k)
		// sendLine(chnl_members_[chan][k], joinmsg.str());
		
	channels_[channel_name].alert_all_users(joinmsg.str());
	joined_channel_info(new_chanop, channels_[channel_name], usr);
	usr.joined_channels.insert(channel_name);
	
	std::cout << "=> singel_join " << usr.nick << "'s channel list is " << usr.joined_channels.size() << " long\n";
	return;	
}

void MiniIRCd::handle_join(const IRCMessage& msg, const int& fd)
{
	if (msg.params.empty())
	{
		single_join("", "", fd);
		return;
	}
	
	std::string delimiter = ",";
	std::string channels = msg.params[0];
	std::string keys;
	if (msg.params.size() >= 2)
		keys = msg.params[1];
	
	/* Parsing for possible syntax, with several channel names:
	   "JOIN #channel1,#channel2,#channel3 key1,x,key3" */
	while (!channels.empty())
	{
		std::string one_channel;
		std::string one_key;
		size_t k;
		size_t i;
		i = channels.find(delimiter);
		one_channel = channels.substr(0, i);
		k = keys.find(delimiter);
		one_key = keys.substr(0, k);

		single_join(one_channel, one_key, fd);
		
		if (one_channel.empty() || i == std::string::npos)
			break;

		channels = channels.substr(i);
		if (!channels.empty() && channels[0] == ',')
			channels = channels.substr(1);
		
		if (k != std::string::npos)
		{
			keys = keys.substr(k);
			if (!keys.empty() && keys[0] == ',')
				keys = keys.substr(1);
		}
	}
	return;
}


// PART

/* If the user types "/part " without a word starting whith "#"
   IRSSI considers that the user wants to quit the actual channel
   So "/part channel reason" -> "channel reason" will be considered
   as trailing, not /part's argument */

void MiniIRCd::handle_part(const IRCMessage& msg, const int& fd)
{
	if (msg.params.empty())
	{
		sendLine(fd, ":MiniIRCd 461 PART :Not enough parameters");
		return;
	}

	std::string delimiter = ",";
	std::string channels = msg.params[0];
	std::string reason = "for no apparent reason...";
	if (!msg.trailing.empty())
		reason = msg.trailing;
	
	/* Parsing for possible syntax, with several channel names:
	   "PART #channel1,#channel2,#channel3 :reason to part from these channels(or none)" */
	while (!channels.empty())
	{
		std::string one_channel;
		size_t i;
		i = channels.find(delimiter);
		one_channel = channels.substr(0, i);

		single_part(one_channel, reason, fd);
		
		if (one_channel.empty() || i == std::string::npos)
			break;

		channels = channels.substr(i);
		if (!channels.empty() && channels[0] == ',')
			channels = channels.substr(1);
	}
	return;	
}

void MiniIRCd::single_part(std::string channel_name, const std::string& reason, const int& fd)
{
	std::cout << "=> single_part called on " << channel_name << "\n";
	
	if (channel_name.empty())
		return;

	// if (channel_name[0] != '#')
	// 	channel_name = "#" + channel_name;
	
	User& usr = users_.at(fd);
	if (channels_.find(channel_name) == channels_.end())
	{
		std::cout << "=> single_part ERROR this channel doesn't exist: " << channel_name << "\n";
		
		std::ostringstream	os;
		os << ":MiniIRCd 403 " << usr.nick << " "
		   << channel_name << " :No such channel";
		sendLine(fd, os.str());
		return;
	}
	// Such channel exists
	Channel& this_channel = channels_.at(channel_name);
	if (!this_channel.is_chnl_usr(usr.nick))
	{
		std::cout << "=> single_part ERROR user not in channel " << channel_name << "\n";

		std::stringstream	os;
		os << ":MiniIRCd 442 " << usr.nick << " "
			<< channel_name
			<< " :You're not even in there";
		sendLine(fd, os.str());
		return;
	}

	std::ostringstream part_msg;
	part_msg << ":" << usr.get_host_mask() << " PART " << channel_name;
	if (!reason.empty()) {
		part_msg << " :" << reason;
	}

	this_channel.alert_all_users(part_msg.str());
	this_channel.channel_part(usr);
	usr.joined_channels.erase(this_channel.get_chnl_name());

	if ((std::string(this_channel.get_members_names())).empty())
	{
		std::cout << "=> single_part SUCCESS : " << channel_name << " is empty!" << "\n";

		channels_.erase(this_channel.get_chnl_name());
		// chnl_members_.erase(this_channel.get_chnl_name());
	}


	// Update channel listw in MiniIRCd
	// std::vector<int>members = chnl_members_[channel_name];
	// std::vector<int> new_members;
	// for (size_t k = 0; k < members.size(); ++k) {
	// 	if (members[k] != fd) {
	// 		new_members.push_back(members[k]);
	// 	}
	// }
	// members.swap(new_members);

	// this_channel.channel_part(usr);
	// if (members.empty()) {
	// 	chnl_members_.erase(this->chnl_mem_it_);
	// 	channels_.erase(channel_name);
	// }

	std::cout << "=> single_part SUCCESS : " <<  usr.nick << " parted " << channel_name << "\n";
}

// PRIVMSG

void MiniIRCd::privmsg_to_channel(const User& sender, const std::string& target, const std::string& text)
{
	chnls_it_ = channels_.find(target);
	if (chnls_it_ == channels_.end())
	{
		std::ostringstream no_such_channel;
		no_such_channel << ":MiniIRCd 403 "
						<< sender.nick << " "
						<< target << " :No such channel"; 
		sendLine(sender.usr_fd, no_such_channel.str());
		return;
	}

	Channel recieving_channel = chnls_it_->second;
	std::ostringstream msg_to_channel;
	msg_to_channel << ":" << sender.get_host_mask()
					   << " PRIVMSG " << target
					   << " :" << text;

	// std::vector<int>& v = chnl_members_[recieving_channel.get_chnl_name()];
	// for (size_t k = 0; k < v.size(); ++k)
	// {
	// 	if (v[k] == sender.usr_fd)
	// 		continue;
	// 	msg_to_channel << ":" << sender.nick << " PRIVMSG " << target << " :" << text;
	// 	sendLine(v[k], msg_to_channel.str());
	// };
	// for (size_t k = 0; k < v.size(); ++k)
	// {
	// 	if (v[k] == fd)
	// 		continue;
	// 	os << ":" << nick_or_fd(sender) << " PRIVMSG " << target << " :" << text;
	// 	sendLine(v[k], os.str());
	// }
	
	recieving_channel.alert_all_users(msg_to_channel.str(), sender.usr_fd);
	return;
}

void MiniIRCd::privmsg_to_user(const User& sender, const std::string& target, const std::string& text)
{
	// this->nicks_it_ = nick_map_.find(target);
	int target_fd = -1;
	if (existing_user(target, target_fd))
	{
		std::ostringstream no_such_user;
		// Creates a private conversation anyway
		no_such_user << ":MiniIRCd 401 "
					 << sender.get_host_mask()
					 << " :" << target;
		sendLine(sender.usr_fd, no_such_user.str());
		return;
	}

	std::ostringstream msg_to_user;
	msg_to_user << ":" << sender.get_host_mask()
				<< " PRIVMSG " << target
				<< " :" << text; 
	sendLine(target_fd, msg_to_user.str());
	return;
}

void MiniIRCd::handle_privmsg(const IRCMessage& msg, const int& fd)
{
	/* IRSSI doesn't trigger errors 411, 412 (for not enough params)
	   other errors (404 - private channel, 402 - no such server, etc.)
	   are out of the scope for this project. */

	std::string target = msg.params[0];
	std::string text = msg.trailing;
	User& sender = users_.at(fd);

	if (target.size() > 0 && target[0] == '#')
		privmsg_to_channel(sender, target, text);
	else
		privmsg_to_user(sender, target, text);
	return;
}

// QUIT

void MiniIRCd::handle_quit(const std::string& reason, int fd, const int i)
{
	User& usr = users_.at(fd);
	
	std::cout << "=> handle_quit called on " << usr.nick << "\n";



	std::ostringstream quit_message;
	quit_message << ":" << usr.get_host_mask() << " QUIT :Quit: " << reason;

	// Iterate through all the channels of the server, where the user is
	// and alert them that this user has quitted
	std::set<std::string>::iterator set_it;

	std::cout << "=> handle_quit : " << usr.nick << " has joined " << usr.joined_channels.size()
			  << " channels\n";


	set_it = usr.joined_channels.begin();
	while (set_it != usr.joined_channels.end())
	{
		chnls_it_ = channels_.find(*set_it);
		if (chnls_it_ == channels_.end())
			continue;

		Channel& ch = chnls_it_->second;
		
		std::cout << "=> handle_quit : " << usr.nick << " quitting is broadcosted on channel "
					<< ch.get_chnl_name() << "\n";

		ch.alert_all_users(quit_message.str(), fd);
		// single_part(ch.get_chnl_name(), reason, fd);
		ch.channel_part(usr);
		std::set<std::string>::iterator to_remove = set_it;
		++set_it;
		usr.joined_channels.erase(to_remove);
		
		if ((std::string(ch.get_members_names())).empty())
		{
			channels_.erase(ch.get_chnl_name());
			// chnl_members_.erase(ch.get_chnl_name());
		}
	}

	// Sent to the user who quitted :
	sendLine(fd, "ERROR :Closing Link: " + reason);

	
	// Clean server's database :
	// nicks_it_ = nick_map_.find(usr.nick);
	// if (nicks_it_ != nick_map_.end())
	// 	nick_map_.erase(usr.nick);
	users_.erase(fd);
	pfds_.erase(pfds_.begin() + i);
	close(fd);
}

// KILL

bool MiniIRCd::handle_kill(const IRCMessage& msg, const int& killer_fd)
{
	std::string aimed_nick = msg.params[0];
	User& killer_usr = users_.at(killer_fd);
	std::stringstream os;

	// Not oper
	if (!killer_usr.is_oper)
	{
		os << ":MiniIRCd 481 " + killer_usr.nick + " :Permission denied -> you're not an IRC operator";
		sendLine(killer_fd, os.str());
		return false;
	}
	// Parameters
	if (msg.params.size() < 1 || msg.trailing.empty())
	{
		os << ":MiniIRCd 461 " <<  killer_usr.nick << " KILL :Not enough parameters";
		sendLine(killer_fd, os.str());
		return false;
	}

	// If it wants to kill a non existing user
	int aimed_fd = -1;	
	if (!existing_user(aimed_nick, aimed_fd))
	{
		os << ":MiniIRCd 401 " << killer_usr.nick  << " :" << aimed_nick;
		sendLine(killer_fd, os.str());
		return false;
	}
	
	User& aimed_usr = users_.at(aimed_fd);
	// or kill himself or another operator
	if (killer_usr.nick == aimed_nick || aimed_usr.is_oper)
	{
		sendLine(killer_fd, ":MiniIRCd 483 KILL :You can't kill yourself or another operator!");
		return false;
	}

	// Permission to kill granted!
	std::string reason = "Killed by " + killer_usr.nick + " : " + msg.trailing;
	for (size_t it = 1; it < pfds_.size(); ++it)
	{
		if (pfds_[it].fd == aimed_fd)
		{
			handle_quit(reason, aimed_fd, (int)it);
			return (true);
		}
	}
	return (false);
}

// CAP

void MiniIRCd::handle_cap(const IRCMessage& msg, const int& fd)
{
	std::string sub = msg.params.size() ? msg.params[0] : "";
	std::string args = !msg.trailing.empty() ? msg.trailing : (msg.params.size() > 1 ? msg.params[1] : "");

	const std::string supported = "End of CAP LS negotiation";

	if (sub == "LS") {
		std::ostringstream	os;
		os << "CAP * LS :" << supported;
		sendLine(fd, os.str());
	} else if (sub == "REQ") {
		std::istringstream iss(args);
		std::string cap;
		std::vector<std::string> ack, nak;
		while (iss >> cap) {
			if (!cap.empty() && supported.find(cap) != std::string::npos) ack.push_back(cap);
			else nak.push_back(cap);
		}
		if (!ack.empty()) {
			std::ostringstream os; os << "CAP * ACK :";
			for (size_t i=0;i<ack.size();++i) { if (i) os << ' '; os << ack[i]; }
			sendLine(fd, os.str());
		}
		if (!nak.empty()) {
			std::ostringstream os; os << "CAP * NAK :";
			for (size_t i=0;i<nak.size();++i) { if (i) os << ' '; os << nak[i]; }
			sendLine(fd, os.str());
		}
	} else if (sub == "END") {
	} else {
		sendLine(fd, std::string(":miniircd NOTICE * :Unknown CAP subcommand"));
	}
}

// WHO

void MiniIRCd::handle_who(const IRCMessage& msg, const int& fd)
{
	User& requester = users_.at(fd);
	if (msg.params.empty()) {
		std::ostringstream	os;
		os << ":miniircd 461 " << requester.nick << " WHO :Not enough parameters";
		sendLine(fd, os.str());
		return;
	}
	std::string chan = msg.params[0];
	if (chan[0] !=  '#') chan = "#" + chan;

	// std::map<std::string, std::vector<int> >::iterator it = chnl_members_.find(chan);
	this->chnl_mem_it_ = chnl_members_.find(chan);
	if (this->chnl_mem_it_ == chnl_members_.end()) {
		std::ostringstream	os;
		os << ":miniircd 403 " << requester.nick << " " << chan << " :No such channel";
		sendLine(fd, os.str());
		return;
	}
	const std::vector<int>& members = this->chnl_mem_it_->second;
	for (size_t k = 0; k < members.size(); ++k) {
		User& m = users_.at(members[k]);
		std::ostringstream reply;
		reply << ":miniircd 352 " << requester.nick << " " << chan << " ~" << m.user
			  << " " << "localhost miniircd " << m.nick
			  << " H :0 " << m.real;
		sendLine(fd, reply.str());
	}
	std::ostringstream	os;
	os << ":miniircd 315 " << requester.nick << " " << chan << " :End of WHO list";
	sendLine(fd, os.str());
}

// PASS

bool MiniIRCd::handle_pass(const IRCMessage& msg, const int& fd, const int& i)
{
	if (msg.params.empty()) {
		sendLine(fd, "461 PASS :Not enough parameters");
		return false ;
	}
	std::string pw = msg.params[0];
	if (!pw.empty() && pw[0] == ':') pw = pw.substr(1);

	if (server_password_.empty()) {
		users_[fd].pass_ok = true;
		return true;
	}

	if (pw == server_password_) {
		users_[fd].pass_ok = true;
		return true;
	} else {
		sendLine(fd, "464 * :Password incorrect");
		handle_quit("leaving", fd, i);
		return false;
	}
}

// OPER

void MiniIRCd::handle_oper(const IRCMessage& msg, const int& fd)
{
	/* ERR_NOTREGISTERED (451) is useless because IRSSI sets the nickname automatically */

	User& u = users_.at(fd);
	std::stringstream	os;
	if (msg.params.size() < 2)
	{
		os << ":MiniIRCd 461 " << u.nick
		   << " OPER :Not enough parameters";
		sendLine(u.usr_fd, os.str());
		return ;
	}
	if (msg.params[0] != "MiniIRCd" && msg.params[0] != "miniircd")
	{
		os << ":MiniIRCd 464 " << u.nick << " :Incorrect server name";
		sendLine(u.usr_fd, os.str());
		return ;
	}
	if (msg.params[1] != OPER_PASSWORD)
	{
		os << ":MiniIRCd 464 " << u.nick << " :Password incorrect";
		sendLine(u.usr_fd, os.str());
		return;
	}

	u.is_oper = true;
	os << ":MiniIRCd 381 "
		<< u.nick
		<< " :You are now an IRC operator";
	sendLine(u.usr_fd, os.str());

	os.str("");
	os.clear();
	os << ":MiniIRCd 221 "
		<< u.usr_fd << " +o ";
	sendLine(u.usr_fd, os.str());
	return ;
}




void MiniIRCd::handle_mode(const IRCMessage& msg, const int& fd)
{	
	/* MODE is also sent on users by IRSSI : "/mode user_nickname +i".
	   But in this project, only channel modes are dealt with. */
	if (msg.params.empty() || (!msg.params.empty() && msg.params[0][0] != '#'))
		return;
	
	if (channels_.find(msg.params[0]) == channels_.end())
	{
		std::ostringstream no_such_channel;
		no_such_channel << ":MiniIRCd 403 "
					    << fd << " "
						<< msg.params[0]
						<< " :No such channel";
		sendLine(fd, no_such_channel.str());
		return;
	}
	
	Channel& the_channel = channels_.at(msg.params[0]);
	User user = users_.at(fd);

	std::cout << "(MODE) " << user.nick << " called MODE on " << msg.params[0] << "\n";

	std::string server_reply;
	std::vector<std::string> mode_params;
	mode_params.insert(mode_params.begin(), msg.params.begin() + 1, msg.params.end());
	
	the_channel.channel_mode(mode_params, user, server_reply);
	if (!server_reply.empty())
		sendLine(fd, server_reply);
// 	bool res;
// 	std::string chnl_res;
// 	res = this->chnls_it_->second.channel_mode(msg.params, actual_user.nick, chnl_res);
// 	if (!res)
// 		sendLine(actual_user.usr_fd, chnl_res);
// 	else {
// 		// std::map<std::string, std::vector<int> >::iterator chnl_mem_it; 
// 		this->chnl_mem_it_ = this->chnl_members_.find(this->chnls_it_->second.get_chnl_name());
// 		if (this->chnl_mem_it_ != chnl_members_.end()) {
// 			std::vector<int>& v = this->chnl_mem_it_->second;
// 			for (size_t k = 0; k < v.size(); ++k)
// 				sendLine(v[k], chnl_res);
// 		}
// 	}
// 	// } else {
// 		std::string unfound_wrd = *(msg.params.begin());
// 		if (unfound_wrd.at(0) != '#')
// 			return ;
// 		// ERR_NOSUCHCHANNEL (403)
// 		std::string error_msg = "403 " + actual_user.nick + " " + *(msg.params.begin()) + " :No such channel";
// 		sendLine(actual_user.usr_fd, error_msg);
// 	// }
	
// // } else { // redundant
// 	std::string unfound_wrd = *(msg.params.begin());
// 	if (unfound_wrd.at(0) != '#')
// 		return ;
// 	// ERR_NOSUCHCHANNEL (403)
// 	std::string error_msg = "403 " + actual_user.nick + " " + *(msg.params.begin()) + " :No such channel";
// 	sendLine(actual_user.usr_fd, error_msg);
// // }

// 	return ;
}

void MiniIRCd::handle_topic(const IRCMessage& msg, const int& client_fd)
{
	std::string new_topic;
	std::ostringstream os;
	User u = users_.at(client_fd);
	if (msg.params.empty())
	{
		os << ":MiniIRCd 461 ";
		os << u.nick << " ";
		os << "TOPIC :Not enough parameters";
		sendLine(client_fd, os.str());
		return ;
	}

	if (channels_.find(msg.params[0]) == channels_.end())
	{
		os << ":MiniIRCd 403 ";
		os << u.nick << " ";
		os << msg.params[0];
		os << " :No such channel";
		sendLine(client_fd, os.str());
		return ;
	}
	
	Channel& c = channels_.at(msg.params[0]);
	if (!c.is_chnl_usr(u.nick))
	{
		// "<client> <channel> :You're not on that channel"
		os << ":MiniIRCd 442 ";
		os << u.nick << " ";
		os << c.get_chnl_name();
		os << " :You're not on that channel";
		sendLine(client_fd, os.str());
		return ;
	}

	new_topic = msg.trailing;
	if (msg.params.size() == 1 && new_topic.empty())
	{
		// only showing the topic
		if (c.get_chnl_topic().empty())
		{
			// RPL_NOTOPIC (331)
			// "<client> <channel> :No topic is set"
			os << ":MiniIRCd 331 "
			   << u.nick << " "
			   << c.get_chnl_name()
			   << " :No topic is set";
			sendLine(client_fd, os.str());
			return ;
		}
		else
		{
			// RPL_TOPIC (332)
			// "<client> <channel> :<topic>"
			os << ":MiniIRCd 332 "
			   << u.nick << " "
			   << c.get_chnl_name() << " :"
			   << c.get_chnl_topic();
			sendLine(client_fd, os.str());
			return ;
		}
	}
	else
	{
		// Changing topic
		if (!c.channel_change_topic(u.nick, new_topic, os))
			sendLine(client_fd, os.str());
		else
			c.alert_all_users(os.str());
		//IT REPLACES THIS:
		
		// std::vector<int> all_chnl_membs = chnl_members_.at(chnl_name);
		// std::vector<int>::iterator membs_it = all_chnl_membs.begin();
		// // Alert all members that channel topic changed
		// while (membs_it < all_chnl_membs.end())
		// {
		// 	sendLine(*membs_it, os.str());
		// 	membs_it++;
		// }
	}

	return ;
}


// KICK #channel user_C(,user_B,...) :reason to be kicked!
// IRSSI, will send KICK cmd to all users separately
void MiniIRCd::handle_kick(const IRCMessage& msg, const int& kicker_fd)
{
	std::cout << "=> handle_kick:\n";

	std::ostringstream os;
	User kicker = users_.at(kicker_fd);

	if (msg.params.size() < 2)
	{
		std::cout << "ERR_NEEDMOREPARAMS (461)\n";
		//ERR_NEEminiircdDMOREPARAMS (461)
		// "<client> <command> :Not enough parameters"
		os << ":MiniIRCd 461 ";
		os << kicker.nick;
		os << " KICK :Not enough parameters";
		sendLine(kicker_fd, os.str());
		return ;
	}
	
	std::string target_chnl = msg.params[0];

	// Valid channel?
	chnls_it_ = channels_.find(target_chnl);
	if (chnls_it_ == channels_.end()) {
		std::cout << "ERR_NOSUCHCHANNEL (403)\n";
		// ERR_NOSUCHCHANNEL (403)
		// "<client> <channel> :No such channel"
		os << ":MiniIRCd 403 ";
		os << kicker.nick << " ";
		os << target_chnl << " :No such channel";
		sendLine(kicker_fd, os.str()); 
		return ;
	}

	Channel& c = channels_.at(target_chnl);
	// Is the kicker on that channel?
	if (!c.is_chnl_usr(kicker.nick)) {
		std::cout << "ERR_NOTONCHANNEL (442)\n";

		// ERR_NOTONCHANNEL (442)
		// "<client> <channel> :You're not on that channel"
		os << ":MiniIRCd 442 ";
		os << kicker.nick << " ";
		os << target_chnl << " :You're not on that channel";
		sendLine(kicker_fd, os.str()); 
		return ;
	}

	// Is the kicker chanop?
	if (!c.is_chnl_op(kicker.nick)) {
		std::cout << "ERR_CHANOPRIVSNEEDED (482)\n";
		
		// ERR_CHANOPRIVSNEEDED (482)
		// "<client> <channel> :You're not channel operator"
		os << ":MiniIRCd 482 ";
		os << kicker.nick << " ";
		os << target_chnl << " :You're not channel operator";
		sendLine(kicker_fd, os.str()); 
		return ;
	}


	usr_it_ = users_.begin();
	while (usr_it_ != users_.end())
	{
		if (usr_it_->second.nick == msg.params[1])
			break;
		++usr_it_;
	}
	
	// Does the target nick exist?
	if (usr_it_ == users_.end())
	{
		std::cout << "ERR_NOSUCHNICK (401)\n";

		// ERR_NOSUCHNICK (401)
		// "<client> <nickname> :No such nick/channel"
		os << ":MiniIRCd 401 ";
		os << kicker.nick << " ";
		os << msg.params[1];
		os << " :No such nick/channel";
		sendLine(kicker_fd, os.str());
		return ;
	}
	User& target_user = usr_it_->second;


	// Is the target in the channel?
	if (!c.is_chnl_usr(target_user.nick))
	{
		std::cout << "ERR_USERNOTINCHANNEL (441)\n";

		// ERR_USERNOTINCHANNEL (441)
		// "<client> <nick> <channel> :They aren't on that channel"
		os << ":MiniIRCd 441 ";
		os << kicker.nick << " ";
		os << target_user.nick << " ";
		os << target_chnl << " :They aren't on that channel";
		sendLine(kicker_fd, os.str());
		return ;
	}

	// :dan!d@localhost KICK #Melbourne alice :dan
	// message sent to all channel members:
	os << ":" << kicker.get_host_mask();
	os << " KICK " << target_chnl << " ";
	os << target_user.nick << " :";
	if (msg.trailing.empty())
		os << "for no apparent reason...";
	else
	 	os << msg.trailing;

	// THIS :
	c.alert_all_users(os.str());
	c.channel_part(target_user);
	target_user.joined_channels.erase(c.get_chnl_name());

	// REPLACES THIS:
	
	// std::vector<int> all_chnl_members = chnl_members_.at(target_chnl);
	// std::vector<int>::iterator m_fd = all_chnl_members.begin();

	// int counter = 0;
	// while (m_fd != all_chnl_members.end()) {
	// 	counter++;
	// 	sendLine(*m_fd, os.str());
	// 	m_fd++;
	// }

	// find kicked uer's instance, to send it to channel_part()
	// usr_it_ = users_.begin();
	// while (usr_it_ != users_.end())
	// {
	// 	if (usr_it_->second.nick == target_usr)
	// 	{
	// 		return;
	// 	}
	// 	++usr_it_;
	// }
	if ((std::string(c.get_members_names())).empty())
	{
		channels_.erase(c.get_chnl_name());
		// chnl_members_.erase(c.get_chnl_name());
	}
}

void MiniIRCd::handle_invite(const IRCMessage& msg, const int& inviter_fd)
{
	if (msg.params.size() < 2)
	{
		std::ostringstream need_more_params;
		need_more_params << ":MiniIRCd 461 INVITE :Not enough parameters";
		sendLine(inviter_fd, need_more_params.str());
		return ;
	}
	chnls_it_ = channels_.find(msg.params[1]);
	if (chnls_it_ == channels_.end())
	{
		std::ostringstream no_such_channel;
		no_such_channel << ":MiniIRCd 403 " << inviter_fd << " "
		                << msg.params[1] << " :No such channel";
		sendLine(inviter_fd, no_such_channel.str());
		return ;
	}

	Channel& c = chnls_it_->second;
	std::ostringstream reply_to_the_inviter;
	
	User inviter = users_.at(inviter_fd);
	int invited_fd = -1; 
	existing_user(msg.params[0], invited_fd);
	User invited = users_.at(invited_fd);
	bool invitation_succeeded;
	
	invitation_succeeded = c.channel_invite(inviter.nick, invited.nick, reply_to_the_inviter);
	sendLine(inviter.usr_fd, reply_to_the_inviter.str());
	if (invitation_succeeded)
	{
		std::ostringstream msg_to_the_invited;
		msg_to_the_invited << ":" << inviter.get_host_mask();
		msg_to_the_invited << " INVITE ";
		msg_to_the_invited << invited.nick << " ";
		msg_to_the_invited << msg.params[1] << " ";
		sendLine(invited_fd, msg_to_the_invited.str());
	}
	return ;
}


void	MiniIRCd::handle_command(const std::string& cmd, const IRCMessage msg,
		const int& client_fd, User& actual_user, const int& i) {
	(void) actual_user;
	if (cmd == "PING") {
		handle_ping(msg, client_fd);
	} else if (cmd == "CAP") {
		handle_cap(msg, client_fd);
	} else if (cmd == "PASS") {
		if (!handle_pass(msg, client_fd, i))
			throw std::runtime_error("Wrong Password");
	} else if (cmd == "NICK") {
		handle_nick(msg, client_fd);
	} else if (cmd == "USER") {
		handle_user(msg, client_fd);
	} else if (cmd == "OPER") {
		handle_oper(msg, client_fd);
	} else if (cmd == "JOIN") {
		// /!\ Join should handle several channels with eventual pswds
		// example : JOIN #channel,#channel2 pswd,pswd2(or nothing as pswd)
		// https://modern.ircdocs.horse/#join-message 
		// How to handle it inside IRCMessage?
		handle_join(msg, client_fd);
	} else if (cmd == "PART") {
		handle_part(msg, client_fd);
	} else if (cmd == "WHO") {
		handle_who(msg, client_fd);
	} else if (cmd == "WHOIS") {
		std::ostringstream os;
		usr_it_ = users_.find(client_fd);
		if (usr_it_ == users_.end())
		{
			// ERR_NOSUCHNICK (401) 
			std::cout << "Réponse négative à WHOIS:\n";
			os << ":miniircd 401 ";
			os << msg.params[0];
			os << " :No such nick/channel";
			sendLine(client_fd, os.str());
			std::cout << os.str() << std::endl;

			os.str("");
			os.clear();
		}
		else {
			std::cout << "Réponse à WHOIS:\n";
			// RPL_WHOISREGNICK (307)
			os << ":miniircd 3O7 " << msg.params[0] << " :has identified for this nick";
			sendLine(client_fd, os.str());
			std::cout << os.str() << std::endl;

			os.str("");
			os.clear();

			// RPL_ENDOFWHOIS (318)
			os << ":miniircd 318 ";
			os << msg.params[0];
			os << " :End of /WHOIS list";
			sendLine(client_fd, os.str());
			std::cout << os.str() << std::endl;

			os.str("");
			os.clear();
		} 

	} else if (cmd == "PRIVMSG") {
		handle_privmsg(msg, client_fd);
	} else if (cmd == "MODE") {
		// MODE can also be called on users 
		// we should ignore it.
		// ex : "MODE dan +i" = Setting the "invisible" user mode on dan.

		// in handle_mode() params :
		// I am using an instance of User instead of just his fd (client_fd).
		// Beacause I will need client's fd to send him replies from the server(sendLine),
		// and in each Channel, users are stored by their names : the Channel
		// will need to print their names and send to other users, know who is invited...
		handle_mode(msg, client_fd);
	} else if (cmd == "TOPIC") {
		handle_topic(msg, client_fd);
	} else if (cmd == "INVITE") {
		handle_invite(msg, client_fd);
	} else if (cmd == "KICK") {
		handle_kick(msg, client_fd);
	} else if (cmd == "QUIT") {
		handle_quit(msg.trailing, client_fd, i);
		throw std::runtime_error("quit break");
	} else if (cmd == "KILL") {
		if (handle_kill(msg, client_fd))
			throw std::runtime_error("kill break");
	} else {
		sendLine(client_fd, std::string(":miniircd NOTICE * :Unknown command ") + cmd);
	}
}

int MiniIRCd::run() {

	//SIGNAL PROTECTION
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = signal_handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);



	listenfd_ = make_listen();
	if (listenfd_ < 0) {
		std::cerr << "listen failed\n";
		return 1;
	}

	std::cout << "listening on port " << port_ << "\n";

	pfds_.push_back(pollfd());
	// the server's main socket is on pfds_[0]:
	pfds_[0].fd = listenfd_; pfds_[0].events = POLLIN;

	
	while (!shutdown) {
		//if incoming connection, poll[0].revents will be set to POLLIN
		int rc = poll(&pfds_[0], pfds_.size(), -1);
		if (rc < 0) {
			if (errno == EINTR) {
				if (shutdown) break;
				continue;
			}
			break;
		}
		// incoming new connection :
		if (pfds_[0].revents & POLLIN) {
			int newfd = accept(listenfd_, NULL, NULL);
			if (newfd >= 0) {
				fcntl(newfd, F_SETFL, O_NONBLOCK);
				User usr(newfd);
				users_[newfd] = usr;
				struct pollfd p; p.fd = newfd; p.events = POLLIN; p.revents = 0;
				pfds_.push_back(p);
				std::cout << "accept fd = " << newfd << "\n";
			}
		}
		//iterate through each client and check what their status is :
		for (int i = (int)pfds_.size() - 1; i >= 1; --i)
		{
			// SOLUTION TEMPORAIRE ?
			// mettre try/catch ici supprime le problème
			// de recv() = -1, sur un autre client, que celui
			// qui a été killed, apres un handle_kill()
			
			try
			{
				int client_fd = pfds_[i].fd;
				short re = pfds_[i].revents;
				if (re == 0)
					continue;
				if (re & (POLLERR | POLLHUP | POLLNVAL))
					re = POLLIN;
				if (re & POLLIN) {
					char buf[1024];
					ssize_t n = recv(client_fd, buf, sizeof(buf), 0);
					if (n <= 0) {
						User usr = users_.at(client_fd);

						// Apres kill, ça itere sur les clients qui n'ont rien envoyé:
						// n == -1
						
						std::string quitmsg = (usr.registered ? usr.nick : std::string("guest")) + " has quit";
						
						// erase the fd of the user who quitted the server
						// from each channel :
						for (this->chnl_mem_it_ = chnl_members_.begin(); this->chnl_mem_it_ != chnl_members_.end(); ++this->chnl_mem_it_) {
							std::vector<int> channel_fds = this->chnl_mem_it_->second;
							for (size_t k = 0; k < channel_fds.size(); ++k) {
								if (channel_fds[k] == client_fd)
									continue;
								// tell other users of this channel, that smbdy has quit :
								std::ostringstream os;
								os << ":" << usr.get_host_mask() << " QUIT :" << quitmsg;
								sendLine(channel_fds[k], os.str());
							}

							std::vector<int> channel_new_fds;
							for (size_t k = 0;k < channel_fds.size(); ++k) {
								if (channel_fds[k] != client_fd)
									channel_new_fds.push_back(channel_fds[k]);
							}
							channel_fds.swap(channel_new_fds);
						}
						// And erase quitted user from server's list
						// if (!usr.nick.empty()) {
						// 	std::cout << usr.nick << " erased from nick_map\n";
						// 	nick_map_.erase(usr.nick);
						// }
						users_.erase(client_fd);
						pfds_.erase(pfds_.begin() + i);
						close(client_fd);

						std::cout << "fd " << client_fd << " disconnected\n";
						continue;
					} else {
						User actual_user = users_.at(client_fd);
						actual_user.inbuf.append(buf, buf + n);
						size_t pos;
						while ((pos = actual_user.inbuf.find("\r\n")) != std::string::npos ||
							(pos = actual_user.inbuf.find("\n")) != std::string::npos) {
							std::string line = actual_user.inbuf.substr(0, pos);
							size_t erase_len = 1; 
							if (actual_user.inbuf.size() > pos && actual_user.inbuf[pos] == '\r') {
								if (actual_user.inbuf.size() > pos+1 && actual_user.inbuf[pos+1] == '\n') erase_len = 2;
							} else {
								erase_len = 1;
							}
							actual_user.inbuf.erase(0, pos + erase_len);

							if (line.size() > MAXLINE) line = line.substr(0, MAXLINE);
							debug_print_raw("RECV raw", line);

							IRCMessage msg = parseLine(line);
							std::string cmd = msg.command;
							for (size_t u=0; u<cmd.size(); ++u) cmd[u] = toupper(cmd[u]);
								handle_command(cmd, msg, client_fd, actual_user, i);
						}
					}
				} // end POLLIN
				if (re & POLLOUT)
					flush_outgoing(i);
			}
			catch (std::exception &e)
			{
				if (e.what())
					std::cout << e.what() << "\n";
				break;
			}
		} // end clients loop
		
	} // main loop
	close(listenfd_);
	return 0;
}
