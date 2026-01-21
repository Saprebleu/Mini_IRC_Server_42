/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Command.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 17:08:15 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/21 16:43:37 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Command.hpp"
#include "IRCParser.hpp"
#include "MiniIRCd.hpp"
#include "User.hpp"
#include <iostream>
#include <sstream>

bool Command::handle_ping(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (!msg.trailing.empty())
		return false;
	user->bufferMessage(server, ":miniircd PONG :" + msg.params[0]);
	return true;
}

bool Command::handle_nick(MiniIRCd *server, User *user, const IRCMessage msg) {

	std::string newnick;
	if (!msg.params.empty())
		newnick = msg.params[0];
	if (newnick.empty()) {
		sendLine(fd, "431 * :No nickname given");
	}
	else {
		if (newnick[0] == ':')
			newnick = newnick.substr(1);

		if (nick_map_.find(newnick) != nick_map_.end()) {
			std::ostringstream os;
			os << "433 * " + newnick + " :Nickname is already in use";
			sendLine(fd, os.str());
		} else {
			User& u = users_.at(fd);
			if (!server_password_.empty() && !u.pass_ok) {
				sendLine(fd, "464 * :Password required");
				return ;
			}
			std::string orignick = u.nick;
			if (!u.nick.empty())
				nick_map_.erase(orignick);

			u.nick = newnick;
			nick_map_[newnick] = fd;
			// if (!u.user.empty() && !u.registered)
			// {
			u.registered = true;
			// 	send_numeric(fd, u.nick, 001, ":Welcome to miniircd, made by Jeanne and Dean");
			// }
			// else
			// {
			// Tell the other users that smbdy changed his nick
			this->usr_it_ = users_.begin();
			while (this->usr_it_ != users_.end()) {
				std::ostringstream nick_change;
				nick_change << ":" << orignick << "!~" << u.user << "@localhost NICK :" << newnick;
				sendLine(this->usr_it_->first, nick_change.str());
				this->usr_it_++;
			}
			// Confirm to the user himself
			if (u.nick.empty()) {
				std::ostringstream	os;
				os << nick_or_fd(u) << " NICK : " + newnick;
				sendLine(fd, os.str());
			} else {
				std::ostringstream	os;
				os << orignick + " NICK : " + newnick;
				sendLine(fd, os.str());
			}

			send_numeric(fd, u.nick, 001, ":Welcome to miniircd, made by Jeanne and Dean");
			// }
		}
	}
}

void Command::handle_user(MiniIRCd *server, User *user, const IRCMessage msg)
{
	if (msg.params.size() < 3) {
		sendLine(fd, "461 USER :Not enough parameters");
		return;
	}

	User& u = users_.at(fd);
	if (!server_password_.empty() && !u.pass_ok) {
		sendLine(fd, "464 * :Password required");
		return ;
	}

	u.user = msg.params[0];
	if (!msg.trailing.empty())
		u.real = msg.trailing;
	if (!u.nick.empty() && !u.registered) {
		u.registered = true;
		send_numeric(fd, u.nick, 001, ":Welcome to miniircd, made by Jeanne and Dean");
	}
}

void Command::handle_join(MiniIRCd *server, User *user, const IRCMessage msg)
{
	if (msg.params.empty())
		sendLine(fd, ":miniircd 461 JOIN :Not enough parameters");
	else {
		User usr = users_.at(fd);
		bool new_chanop = false;
		//max channel name length (including #) is 200 characters
		std::string chan = msg.params[0];
		if (chan.empty()) {
			// ERR_NEEDMOREPARAMS (461)
			std::ostringstream	os;
			os << ":miniircd 461 " << nick_or_fd(usr) << " JOIN :Not enough parameters";
			sendLine(fd, os.str());
			return ;
		}

		if (chan[0] != '#')
			chan = std::string("#") + chan;

		this->chnls_it_ = channels_.find(chan);
		bool join_success = true;
		std::string detected_error = "";

		// This channel doesn't exist yet
		if (this->chnls_it_ == channels_.end()) {
			std::cout << usr.nick << " joined " << chan << "\n";
			// Update 2 of the server's lists
			channels_[chan] = Channel(chan, usr.nick);
			chnl_members_[chan].push_back(fd);
			new_chanop = true;
			// No errors expected
		} else {
			Channel& existing_channel = this->chnls_it_->second;
			join_success = existing_channel.channel_join(usr.nick, "", detected_error);
			if (!join_success) {
				sendLine(fd, detected_error);
				return;
			}
			chnl_members_[chan].push_back(fd);
			std::cout << usr.nick << " joined " << chan << "\n";

		}

		// Warn all channel members :
		std::ostringstream joinmsg;
		// joinmsg << ":" << usr.nick << " JOIN :" << chan;
		joinmsg << ":" << usr.get_host_mask() << " JOIN :" << chan;
		for (size_t k = 0; k < chnl_members_[chan].size(); ++k)
			sendLine(chnl_members_[chan][k], joinmsg.str());

		// If it is a chanop
		if (new_chanop) {
			std::ostringstream os;
			os << ":miniircd MODE " << chan << " +o " << usr.nick;
			sendLine(fd, os.str());
		}

		// Send topic to the new channel member - RPL_TOPIC (332)
		Channel& chnl = channels_.at(chan);
		if (!chnl.get_chnl_topic().empty()) {
			std::ostringstream os;
			os << ":miniircd 332 " << usr.nick << " " << chan << " :" << chnl.get_chnl_topic();
			sendLine(fd, os.str());
		}

		// Send list of chanel members to the new member
		std::ostringstream names;
		names << ":miniircd 353 " << (usr.nick.empty() ? "*" : usr.nick) << " = " << chan << " :";
		for (size_t k = 0; k < chnl_members_[chan].size(); ++k) {
			std::string prefix = "";
			User& a_user = users_.at(chnl_members_[chan][k]);
			bool is_chanop = chnl.is_chnl_op(a_user.nick);
			if (is_chanop)
				prefix = "@";
			names << (a_user.nick.empty() ? nick_or_fd(a_user) : prefix + a_user.nick) << (k + 1 < chnl_members_[chan].size() ? " " : "");
		}
		sendLine(fd, names.str());

		std::ostringstream endnames;
		endnames << ":miniircd 366 " << (usr.nick.empty() ? "*" : usr.nick) << " " << chan << " :End of /NAMES list.";
		sendLine(fd, endnames.str());



	}
}

// If the user types "/part " without a word starting whith "#"
// IRSSI considers that the user wants to quit the actual channel
// So "/part channel reason" -> "channel reason" will be considered
// as trailing, not /part's argument
std::string	Command::handle_part(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty()) {
		ERR_NEEDMOREPARAMS(server, user, "PART");
		return "";
	}
	std::vector<std::string> channels = split(msg.params[0], ',');
	std::string reason = msg.trailing;

	for (size_t i = 0; i < channels.size(); ++i) {
		std::string name = channels[i];
		Channel *chan = server->getChannelByName(name);

		if (!chan) {
			ERR_NOSUCHCHANNEL(server, user, name);
			continue;
		}
		if (!chan->isMember(user)) {
			ERR_NOTONCHANNEL(server, user, name);
			continue;
		}

		std::string partMsg = ":" + user->getHostMask() + " PART " + name + " :" + reason;
		chan->broadcast(server, NULL, partMsg);

		chan->removeMember(user);
		user->removeJoinedChannel(chan->getId());

		if (chan->getMembers().empty() && chan->getOperators().empty())
			server->deleteChannel(chan);
	}
	return channels[0];
}

void Command::handle_privmsg(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty()) {
		sendLine(fd, "411 :No recipient given");
		return ;
	}
	std::string target = msg.params[0];
	std::string text = msg.trailing;

	// std::map<int, User>::iterator usr_finder;
	this->usr_it_ = users_.find(fd);
	if (this->usr_it_ == users_.end()) 
		return ; // fd corresponds to no user

	User& sender = this->usr_it_->second;
	// send msg to a channel
	if (target.size() > 0 && target[0] == '#') {
		this->chnl_mem_it_ = this->chnl_members_.find(target);
		if (this->chnl_mem_it_ == this->chnl_members_.end()) {
			// Attempt to send messages to non existing channel
			return;
		}

		std::vector<int>& v = this->chnl_mem_it_->second;
		for (size_t k = 0; k < v.size(); ++k) {
			if (v[k] == fd)
				continue;
			std::ostringstream pm;
			pm << ":" << nick_or_fd(sender) << " PRIVMSG " << target << " :" << text;
			sendLine(v[k], pm.str());
		}
	} else {
		// send msg to another user
		// std::map<std::string, int>::iterator it = nick_map_.find(target);
		this->nicks_it_ = nick_map_.find(target);
		if (this->nicks_it_ == nick_map_.end()) {
			std::ostringstream	os;
			os << "401 " << target << " :No such nick/channel";
			sendLine(fd, os.str());
		} else {
			int od = this->nicks_it_->second;
			std::ostringstream pm;
			pm << ":" << nick_or_fd(sender) << " PRIVMSG " << target << " :" << text;
			sendLine(od, pm.str());
		}
	}
}

// better to just use const int fd, instead of its reference -> valgrind problems
void Command::handle_quit(MiniIRCd *server, User *user, const IRCMessage msg)
{
	User u = users_.at(fd);
	std::ostringstream q;
	// q << ":" << nick_or_fd(u) << " QUIT :Client Quit";
	q << ":" << u.get_host_mask() << " QUIT :Client Quit";
	for (chnl_mem_it_ =chnl_members_.begin(); chnl_mem_it_!=chnl_members_.end(); ++chnl_mem_it_) {
		std::cout << "Eject user from channel " << chnl_mem_it_->first << std::endl;
		std::vector<int>& v = chnl_mem_it_->second;
		for (size_t k = 0; k < v.size(); ++k)
			if (v[k] != fd)
				sendLine(v[k], q.str()); // alert all group members
			else
				v.erase(v.begin() + k); // erase quitted user's fd
	}
	sendLine(fd, "ERROR :Closing Link");
	close(fd);
	nicks_it_ = nick_map_.find(u.nick);
	if (nicks_it_ != nick_map_.end()) {
		std::cout << u.nick << " erased from nick_map\n";
		nick_map_.erase(u.nick);
	}


	// std::map<int, User>::iterator u_it;
	// u_it = users_.find(fd);
	// if (u_it != users_.end())
	users_.erase(fd);
	// u_it = opers_.find(fd);
	// if (u_it != opers_.end())
	opers_.erase(fd);
	pfds_.erase(pfds_.begin() + i);
	std::cout << "fd " << fd << " quit\n";


	// std::cout << "AFTER QUIT : \n";
	// std::map<int, User>::iterator u_it = this->users_.begin();
	// std::cout << "list of users_ (" << this->users_.size() << ") :\n";
	// while (u_it != this->users_.end())
	// {
	// 	std::cout << u_it->second.nick << std::endl;
	// 	u_it++;
	// }
	// u_it = this->opers_.begin();
	// std::cout << "list of opers_ (" << this->opers_.size() << ") :\n";
	// while (u_it != this->opers_.end())
	// {
	// 	std::cout << u_it->second.nick << std::endl;
	// 	u_it++;
	// }
	// std::cout << "pfds size : " << pfds_.size() << "\n";
}

void Command::handle_kill(MiniIRCd *server, User *user, const IRCMessage msg)
{
	// Not oper

	this->usr_it_ = opers_.find(killer_fd);
	if (this->usr_it_ == opers_.end()) {
		std::cout << "kill error 1\n";

		std::stringstream	os;
		os << "481 " + nick_or_fd(killer_fd) + " :Permission Denied- You're not an IRC operator";
		sendLine(killer_fd, os.str());
		return ;
	}
	// Parameters
	if (msg.params.size() < 1 || msg.trailing.empty()) {
		std::cout << "kill error 2: msg.params[0]: " << msg.params[0] << "\n";
		std::cout << "msg.params.size() : " << msg.params.size()  << "\n";

		std::stringstream	os;
		os << "461 " <<  this->usr_it_->second.nick << " KILL :Not enough parameters";
		sendLine(killer_fd, os.str());
		return ;
	}
	// If it wants to kill a non existing user
	// std::map<std::string, int>::iterator nick_it;
	this->nicks_it_ = this->nick_map_.find(msg.params[0]);
	if (this->nicks_it_ == nick_map_.end()) {
		std::cout << "kill error 3\n";

		// ERR_NOSUCHNICK (401)
		std::ostringstream	os;
		os << "401 " << this->usr_it_->second.nick << msg.params[0] << " :No such nickname";
		sendLine(killer_fd, os.str());
		return ;
	}

	// or kill himself or another operator
	this->usr_it_ = opers_.find(this->nicks_it_->second);
	if (this->usr_it_ != opers_.end() || this->nicks_it_->second == killer_fd) {
		std::cout << "kill error 4\n";

		sendLine(killer_fd, "483 KILL :You cant kill yourself or another operator!");
		return ;
	}

	// All OK, can kill
	std::stringstream	os;
	os << "ERROR :You are kicked out of the server : " << msg.trailing;
	sendLine(this->nicks_it_->second, os.str());
	int victim_fd = -1;
	for (size_t k = 0; k < pfds_.size(); ++k) {
		if (pfds_[k].fd == this->nicks_it_->second) {
			victim_fd = (int)k;
			break;
		}
	}
	if (victim_fd != -1) {
		// std::cout << "AFTER KILL:\n";
		handle_quit(MiniIRCd *server, User *user, const IRCMessage msg);
	} else
	std::cout << "handle_kill victim_fd not found\n";
}

void Command::handle_cap(MiniIRCd *server, User *user, const IRCMessage msg)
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

void Command::handle_who(MiniIRCd *server, User *user, const IRCMessage msg)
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


bool Command::handle_pass(MiniIRCd *server, User *user, const IRCMessage msg)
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
		handle_quit(MiniIRCd *server, User *user, const IRCMessage msg);
		return false;
	}
}

void Command::handle_oper(MiniIRCd *server, User *user, const IRCMessage msg)
{
	// Useless because IRSSI sets the nickname automatically:
	// if (!actual_user.nick.empty() && !actual_user.registered)
	// {
	// 	// ERR_NOTREGISTERED (451)
	// 	sendLine(actual_user.usr_fd, "451 * :You have not registered");
	// 	return ;
	// }
	std::stringstream	os;

	if (msg.params.size() < 2) {
		// ERR_NEEDMOREPARAMS (461)
		os << "461 " << actual_user.nick << " OPER :Not enough parameters";
		sendLine(actual_user.usr_fd, os.str());
		return ;
	}

	if (msg.params[1] == this->oper_password_) {
		this->opers_[actual_user.usr_fd] = actual_user;
		// RPL_YOUREOPER (381)
		os << "381 " << actual_user.nick << " :You are now an IRC operator";
		sendLine(actual_user.usr_fd, os.str());
	} else {
		// ERR_PASSWDMISMATCH (464)
		os << "464 " << actual_user.nick << " :Password incorrect";
		sendLine(actual_user.usr_fd, os.str());
	}

}


void Command::handle_mode(MiniIRCd *server, User *user, const IRCMessage msg)
{
	if (!this->channels_.empty()) {
		this->chnls_it_ = this->channels_.find(*(msg.params.begin()));

		if (this->chnls_it_ != channels_.end()) {
			// std::cout << "Channel \"" << this->chnls_it_->first << "\" found in Server \n";

			// Erasing channel name from msg.params
			std::rotate(msg.params.begin(), msg.params.begin() + 1, msg.params.end());
			msg.params.pop_back();

			bool res;
			std::string chnl_res;
			res = this->chnls_it_->second.channel_mode(msg.params, actual_user.nick, chnl_res);
			if (!res)
				sendLine(actual_user.usr_fd, chnl_res);
			else {
				// std::map<std::string, std::vector<int> >::iterator chnl_mem_it; 
				this->chnl_mem_it_ = this->chnl_members_.find(this->chnls_it_->second.get_chnl_name());
				if (this->chnl_mem_it_ != chnl_members_.end()) {
					std::vector<int>& v = this->chnl_mem_it_->second;
					for (size_t k = 0; k < v.size(); ++k)
						sendLine(v[k], chnl_res);
				}
			}
		} else {
			std::string unfound_wrd = *(msg.params.begin());
			if (unfound_wrd.at(0) != '#')
				return ;
			// ERR_NOSUCHCHANNEL (403)
			std::string error_msg = "403 " + actual_user.nick + " " + *(msg.params.begin()) + " :No such channel";
			sendLine(actual_user.usr_fd, error_msg);
		}
	} else { // redundant
		std::string unfound_wrd = *(msg.params.begin());
		if (unfound_wrd.at(0) != '#')
			return ;
		// ERR_NOSUCHCHANNEL (403)
		std::string error_msg = "403 " + actual_user.nick + " " + *(msg.params.begin()) + " :No such channel";
		sendLine(actual_user.usr_fd, error_msg);
	}
}
// KICK #channel user_C(,user_B,...) :reason to be kicked!
// IRSSI, will send KICK cmd to all users separately
void Command::handle_kick(MiniIRCd *server, User *user, const IRCMessage msg) {
	std::cout << "=> handle_kick:\n";

	std::ostringstream os;
	User kicker = users_.at(kicker_fd);

	if (msg.params.size() < 2) {
		std::cout << "ERR_NEEDMOREPARAMS (461)\n";
		//ERR_NEEDMOREPARAMS (461)
		// "<client> <command> :Not enough parameters"

		os << ":miniircd 461 ";
		os << kicker.nick;
		os << " KICK :Not enough parameters";
		sendLine(kicker_fd, os.str());
		return ;
	}

	std::cout << "msg.params[0] " << msg.params[0] << std::endl;
	std::cout << "msg.params[1] " << msg.params[1] << std::endl;
	if (!msg.trailing.empty())
		std::cout << "msg.trailing " << msg.trailing << std::endl;

	std::string target_chnl = msg.params[0];
	std::string target_usr = msg.params[1];

	// Valid channel?
	chnls_it_ = channels_.find(target_chnl);
	if (chnls_it_ == channels_.end()) {
		std::cout << "ERR_NOSUCHCHANNEL (403)\n";
		// ERR_NOSUCHCHANNEL (403)
		// "<client> <channel> :No such channel"
		os << ":miniircd 403 ";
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
		os << ":miniircd 442 ";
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
		os << ":miniircd 482 ";
		os << kicker.nick << " ";
		os << target_chnl << " :You're not channel operator";
		sendLine(kicker_fd, os.str()); 
		return ;
	}

	// Does the target nick exist?
	nicks_it_ = nick_map_.find(target_usr);
	if (nicks_it_ == nick_map_.end()) {
		std::cout << "ERR_NOSUCHNICK (401)\n";

		// ERR_NOSUCHNICK (401)
		// "<client> <nickname> :No such nick/channel"
		os << ":miniircd 401 ";
		os << kicker.nick << " ";
		os << target_usr;
		os << " :No such nick/channel";
		sendLine(kicker_fd, os.str());
		return ;
	}

	// Is the target in the channel?
	if (!c.is_chnl_usr(target_usr)) {
		std::cout << "ERR_USERNOTINCHANNEL (441)\n";

		// ERR_USERNOTINCHANNEL (441)
		// "<client> <nick> <channel> :They aren't on that channel"
		os << ":miniircd 441 ";
		os << kicker.nick << " ";
		os << target_usr << " ";
		os << target_chnl << " :They aren't on that channel";
		sendLine(kicker_fd, os.str());
		return ;
	}

	// :dan!d@localhost KICK #Melbourne alice :dan
	// message sent to all channel members:
	os << ":" << kicker.get_host_mask();
	os << " KICK " << target_chnl << " ";
	os << target_usr << " :";
	if (msg.trailing.empty())
		os << target_usr;
	else
		os << msg.trailing;

	std::vector<int> all_chnl_members = chnl_members_.at(target_chnl);
	std::vector<int>::iterator m_fd = all_chnl_members.begin();

	int counter = 0;
	while (m_fd != all_chnl_members.end()) {
		counter++;
		sendLine(*m_fd, os.str());
		m_fd++;
	}
	std::cout << "KICKING MSG:\n" << os.str()
		<< "sent to " << counter << " users of " << c.get_chnl_name()
		<< "\n";

	c.channel_part(target_usr);
}

void Command::handle_topic(MiniIRCd *server, User *user, const IRCMessage msg) {
	// std::cout << "=> handle_topic, params: ";
	// std::cout << msg.params.size() << "\n";
	// if (msg.params.size() == 1)
	// 	std::cout << msg.params[0] << "\n";
	// std::cout << "=> handle_topic, trailing: "; 
	// std::cout << msg.trailing.size() << "\n";

	std::ostringstream os;
	std::ostringstream os_t;
	User u = users_.at(client_fd);

	if (msg.params.empty()) {
		// std::cout << "TOPIC: ERR_NEEDMOREPARAMS (461)\n";

		// ERR_NEEDMOREPARAMS (461)
		// "<client> <command> :Not enough parameters"
		os << ":miniircd 461 ";
		os << u.nick << " ";
		os << "TOPIC :Not enough parameters";
		sendLine(client_fd, os.str());
		return ;
	}
	std::string chnl_name = msg.params[0];

	chnls_it_ = channels_.find(chnl_name);
	if (chnls_it_ == channels_.end()) {
		// std::cout << "TOPIC: ERR_NOSUCHCHANNEL (403)\n";

		// ERR_NOSUCHCHANNEL (403)
		// "<client> <channel> :No such channel"
		os << ":miniircd 403 ";
		os << u.nick << " ";
		os << chnl_name;
		os << " :No such channel";
		sendLine(client_fd, os.str());
		return ;
	}

	Channel& c = chnls_it_->second;
	if (!c.is_chnl_usr(u.nick)) {
		// std::cout << "TOPIC: ERR_NOTONCHANNEL (442)\n";

		// ERR_NOTONCHANNEL (442)
		// "<client> <channel> :You're not on that channel"
		os << ":miniircd 442 ";
		os << chnl_name;
		os << " :You're not on that channel";
		sendLine(client_fd, os.str());
		return ;
	}

	// only showing the topic
	if (msg.params.size() == 1 && msg.trailing.empty())
	{
		// std::cout << "TOPIC: Show topic\n";

		if (c.get_chnl_topic().empty())
		{

			// RPL_NOTOPIC (331)
			// "<client> <channel> :No topic is set"
			os << ":miniircd 331 ";
			os << u.nick << " ";
			os << chnl_name;
			os << " :No topic is set";
			sendLine(client_fd, os.str());
			return ;
		}
		else
	{
			// RPL_TOPIC (332)
			// "<client> <channel> :<topic>"
			os << ":miniircd 332 ";
			os << u.nick << " ";

			os << chnl_name << " :";
			os << c.get_chnl_topic();
			sendLine(client_fd, os.str());

			// RPL_TOPICWHOTIME (333)
			// "<client> <channel> <nick> <setat>"
			os_t << ":miniircd 333 ";
			os_t << u.nick << " ";

			os_t << c.get_chnl_topic_time();
			sendLine(client_fd, os_t.str());

			return ;
		}
	} else {
		// std::cout << "TOPIC: Change topic !\n";

		// changing topic and alerting all channel members
		// std::string new_topic = msg.trailing;

		if (!c.channel_topic(u.nick, msg.trailing, os)) {
			sendLine(client_fd, os.str());
			return ;
		}

		// os << ":miniircd 332 ";
		// // "<client> <channel> :<topic>"
		// os << u.nick << " ";

		// os << chnl_name << " :";
		// os << c.get_chnl_topic();

		// :irc.example.com 333 nick #bar topic-setter 1487418032
		os_t << ":miniircd 333 ";
		os_t << u.nick << " ";
		// "<client> <channel> <nick> <setat>"
		os_t << c.get_chnl_topic_time();

		std::cout << "TOPIC CHANGED\n";
		std::cout << os.str() << "\n";
		std::cout << os_t.str() << "\n";

		std::vector<int> all_chnl_membs = chnl_members_.at(c.get_chnl_name());
		std::vector<int>::iterator membs_it = all_chnl_membs.begin();

		while (membs_it < all_chnl_membs.end()) {
			sendLine(*membs_it, os.str());
			sendLine(*membs_it, os_t.str());
			membs_it++;
		}

	}
}

void Command::handle_invite(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.size() == 1) {
		// ERR_NEEDMOREPARAMS (461)
		// std::cout << "INVITE ERROR 461\n";
		sendLine(inviter_fd, ":miniircd 461 INVITE :Not enough parameters");
		return ;
	}

	nicks_it_ = nick_map_.find(msg.params[0]);
	if (msg.params.size() > 2 || nicks_it_ == nick_map_.end()) {
		// std::cout << "INVITE ERROR no such user/ too many params\n";
		return ;
	}

	std::stringstream	os;

	chnls_it_ = channels_.find(msg.params[1]);
	if (chnls_it_ == channels_.end()) {
		// ERR_NOSUCHCHANNEL (403)
		// std::cout << "INVITE ERROR 403\n";

		os << ":miniircd 403 " << msg.params[1] << " :No such channel";
		sendLine(inviter_fd, os.str());
		return ;
	}

	Channel& c = chnls_it_->second;
	if (!c.is_chnl_usr(users_.at(inviter_fd).nick)) {
		// std::cout << "INVITE ERROR 442\n";

		// ERR_NOTONCHANNEL (442)
		//  "<client> <channel> :You're not on that channel"
		os << ":miniircd 442 " << msg.params[0] << " " << c.get_chnl_name() << " :You're not on that channel";
		sendLine(inviter_fd, os.str());
		return ;
	}

	if (!c.is_chnl_op(users_.at(inviter_fd).nick)) {
		// std::cout << "INVITE ERROR 482\n";

		// ERR_CHANOPRIVSNEEDED (482)
		// "<client> <channel> :You're not channel operator"
		os << ":miniircd 482 " << msg.params[1] << " :You're not channel operator";
		sendLine(inviter_fd, os.str());
		return ;
	}

	if (c.is_chnl_usr(msg.params[0])) {
		// std::cout << "INVITE ERROR 443\n";

		// ERR_USERONCHANNEL (443)
		// "<client> <nick> <channel> :is already on channel"
		os << ":miniircd 443 " << msg.params[0] << " " << msg.params[1] << " :is already on channel";
		sendLine(inviter_fd, os.str());
		return ;
	}

	c.channel_invite(msg.params[0]);

	// RPL_INVITING (341)
	// "<client> <nick> <channel>"

	User inviter = users_.at(inviter_fd);
	int invited_fd = nick_map_.at(msg.params[0]);
	User invited = users_.at(invited_fd);

	os.str("");
	os.clear();
	os << ":" << inviter.get_host_mask();
	os << " INVITE ";
	os << invited.nick << " ";
	os << msg.params[1] << " ";
	sendLine(invited_fd, os.str());

	os.str("");
	os.clear();

	os << ":miniircd ";
	os << "341 ";
	os << inviter.nick << " ";
	os << msg.params[0] << " ";
	os << msg.params[1];
	sendLine(inviter_fd, os.str());
	return ;
}

bool	Command::handle_whois(MiniIRCd *server, User *user, const IRCMessage msg) {
	std::ostringstream os;
	usr_it_ = users_.find(fd);
	if (usr_it_ == users_.end())
	{
		// ERR_NOSUCHNICK (401) 
		std::cout << "Réponse négative à WHOIS:\n";
		os << ":miniircd 401 ";
		os << msg.params[0];
		os << " :No such nick/channel";
		sendLine(fd, os.str());
		std::cout << os.str() << std::endl;

		os.str("");
		os.clear();
	}
	else {
		std::cout << "Réponse à WHOIS:\n";
		// RPL_WHOISREGNICK (307)
		os << ":miniircd 3O7 " << msg.params[0] << " :has identified for this nick";
		sendLine(fd, os.str());
		std::cout << os.str() << std::endl;

		os.str("");
		os.clear();

		// RPL_ENDOFWHOIS (318)
		os << ":miniircd 318 ";
		os << msg.params[0];
		os << " :End of /WHOIS list";
		sendLine(fd, os.str());
		std::cout << os.str() << std::endl;

		os.str("");
		os.clear();
	} 
}

Command::~Command(void) {}
