/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Command.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 17:08:15 by rbaticle          #+#    #+#             */
/*   Updated: 2026/02/09 19:08:10 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Command.hpp"
#include "IRCParser.hpp"
#include "MiniIRCd.hpp"
#include "User.hpp"
#include "Utils.hpp"
#include <cstdlib>
#include <iostream>
#include <sstream>

bool	Command::handle_ping(MiniIRCd *server, User *user, const IRCMessage msg) {
	std::string	token;

	if (!msg.trailing.empty())
		token = msg.trailing;
	else if (!msg.params.empty())
		token = msg.params[0];
	else
		return false;
	user->bufferMessage(server, ":MiniIRCd PONG MiniIRCd :" + msg.params[0]);
	return true;
}

bool	Command::handle_nick(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (!user->isPasswordSet())
	{
		user->bufferMessage(server, ":MiniIRCd ERROR :Password reauired to authenticate!");
		return false;
	}
	if (msg.params.empty()) {
		ERR_NONICKNAMEGIVEN(server, user);
		return false;
	}
	
	std::string newnick = msg.params[0];
	std::string oldnick = user->getNickname();
	if (newnick[0] == ':')
		newnick = newnick.substr(1);

	if (!user->isValidNickname(newnick)) {
		ERR_ERRONEUSNICKNAME(server, user, newnick);
		return false;
	}

	User	*existing = server->getUserByNickname(newnick);
	if (existing != NULL && (existing == user))
		return false;
	if (existing != NULL && existing != user) {
		ERR_NICKNAMEINUSE(server, user, newnick);
		return false;
	}

	if (!server->getPassword().empty() && !user->isPasswordSet()) {
		ERR_PASSWDMISMATCH_USER(server, user);
		return false;
	}

	std::string nickMsg;
	user->setNickname(newnick);

	if (oldnick.empty() && !user->isAuth())
	{
		IRCMessage msg_for_user;
		msg_for_user.params.push_back(newnick); 
		msg_for_user.trailing = newnick;
		if (handle_user(server, user, msg_for_user))
			nickMsg = ":" + newnick + " NICK :" + newnick;
		else
		{
			user->setNickname("");
		 	return false;	
		}
	}
	else
		nickMsg = ":" + oldnick + "!" + user->getUsername() + "@localhost NICK :" + newnick;

	user->bufferMessage(server, nickMsg);
	server->addNickname(newnick, user->getFd());

	if (!oldnick.empty()) {
		std::vector<Channel *> channels = server->getChannels();
		for (std::vector<Channel *>::iterator it = channels.begin(); it != channels.end(); it++) {
			if ((*it)->isMember(user)) {
				(*it)->broadcast(server, user, nickMsg); 
			}
		}
	}
	return true;
}
bool	Command::handle_user(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (user->getNickname().empty())
		return false; 
	if (!server->getPassword().empty() && !user->isPasswordSet()) {
		ERR_PASSWDMISMATCH_USER(server, user);
		server->disconnectUser(user->getFd());
		return false;
	}

	if (msg.params[0].empty() || msg.trailing.empty()) {
		ERR_NEEDMOREPARAMS(server, user, "USER");
		return false;
	}

	if (user->isUsernameSet()) {
		ERR_ALREADYREGISTERED(server, user);
		return true; // Do not disconnect but ignore command
	}

	std::string	username = msg.params[0];
	std::string	realname = msg.trailing;

	if (!user->isValidUsername(username)) {
		ERR_ERRONEUSUSERNAME(server, user);
		return false;
	}

	user->setUsername(username);

	if (!user->isWelcomeSent() && user->isAuth()) {
		RPL_WELCOME(server, user);
		RPL_YOURHOST(server, user);
		RPL_CREATED(server, user, server->getCreationTime());
		RPL_MYINFO(server, user);
		user->setWelcomeSent(true);
	}
	return true;
}

bool	Command::handle_join(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty()) {
		ERR_NEEDMOREPARAMS(server, user, "JOIN");
		return false;
	}

	std::vector<std::string>	channels = split(msg.params[0], ',');
	std::vector<std::string>	keys;
	if (msg.params.size() > 1)
		keys = split(msg.params[1], ',');

	for (size_t i = 0; i < channels.size(); i++) {
		std::string	chanName = channels[i];
		std::string	key = (i < keys.size()) ? keys[i] : "";

		if (!isValidChannelName(chanName)) {
			ERR_BADCHANNAME(server, user, chanName); // 479
			continue;
		}

		if (user->getJoinedChannels().size() >= MAX_CHANNELS_PER_USER) {
			ERR_TOOMANYCHANNELS(server, user, chanName);
			// return false;
			continue;
		}

		Channel	*chan = server->getChannelByName(chanName);
		if (chan == NULL) {
			server->addChannel(chanName, user, key);
			chan = server->getChannelByName(chanName);
			chan->addMember(user);
			chan->addOperator(user);
		} else {
			if (chan->isInviteMode() && !chan->isInvited(user)) {
				ERR_INVITEONLYCHAN(server, user, chanName);
				continue;
			}
			if (!chan->getPassword().empty() && chan->getPassword() != key) {
				ERR_BADCHANNELKEY(server, user, chanName);
				continue;
			}
			if (chan->getUserLimit() != -1 && (int)chan->getMembers().size() >= chan->getUserLimit()) {
				ERR_CHANNELISFULL(server, user, chanName);
				continue;
			}
			chan->addMember(user);
		}

		user->addJoinedChannel(chan->getId());
		chan->removeInvited(user);
		chan->broadcast(server, NULL, ":" + user->getHostMask() + " JOIN :" + chanName);

		if (!chan->getTopic().empty()) {
			RPL_TOPIC(server, user, chanName, chan->getTopic());
			RPL_TOPICWHOTIME(server, user, chanName, chan->getTopicCreator(), chan->getTopicTime());
		}
		RPL_NAMEREPLY(server, user, chanName, chan->getNames());
		RPL_ENDOFNAMES(server, user, chanName);
	}
	return true;
}

// If the user types "/part " without a word starting whith "#"
// IRSSI considers that the user wants to quit the actual channel
// So "/part channel reason" -> "channel reason" will be considered
// as trailing, not /part's argument
bool	Command::handle_part(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty()) {
		ERR_NEEDMOREPARAMS(server, user, "PART");
		return false;
	}
	std::vector<std::string> channels = split(msg.params[0], ',');
	std::string reason = msg.trailing.empty()? "for no apparent reason..." : msg.trailing;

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
		chan->removeOperator(user);
		user->removeJoinedChannel(chan->getId());

		if (chan->getMembers().empty()) {
			std::cout << "delete chan : " << chan->getName() << "\n";
			server->deleteChannel(chan);
		}
	}
	return true;
}

bool	Command::handle_privmsg(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty()) {
		ERR_NORECIPIENT(server, user); // 411
		return false;
	}
	if (msg.params.size() < 2 && msg.trailing.empty()) {
		ERR_NOTEXTTOSEND(server, user); // 412
		return false;
	}

	std::string target = msg.params[0];
	std::string text = msg.params.size() > 1 ? msg.params[1] : msg.trailing;

	if (text.length() > 510) // 512
		return true;

	if (target[0] == '#') {
		Channel	*chan = server->getChannelByName(target);
		if (!chan) {
			ERR_CANNOTSENDTOCHAN(server, user, target);
			return false;
		}
		chan->broadcast(server, user, ":" + user->getHostMask() + " PRIVMSG " + target + " :" + text);
	} else {
		User	*targetUser = server->getUserByNickname(target);
		if (!targetUser) {
			ERR_NOSUCHNICK(server, user, target);
			return false;
		}
		targetUser->bufferMessage(server, ":" + user->getHostMask() + " PRIVMSG " + target + " :" + text);
	}
	return true;
}

void Command::handle_quit(MiniIRCd *server, User *user, const IRCMessage msg) {
	std::string reason = msg.trailing.empty() ? "leaving" : msg.trailing;
	std::string	quitMsg = ":" + user->getHostMask() + " Quit :" + reason;

	std::cout << "=> handle_quit\n";

	std::vector<Channel *>	chans = server->getChannels();
	for (std::vector<Channel *>::iterator it = chans.begin(); it != chans.end(); it++) {
		if ((*it)->isMember(user)) {
			(*it)->broadcast(server, NULL, quitMsg);
			std::cout << (*it)->getName() << "\n(channel user list is "
					  << (*it)->getMembers().size()  << ")\n";
			std::cout << (*it)->getName() << "(channel oper list is "
					  << (*it)->getOperators().size()  << ")\n";
			(*it)->removeMember(user);
			std::cout << "Remove user " << user->getNickname()
					  << " from channel "
					  << (*it)->getName()
					  << "\n(channel user list is "
					  << (*it)->getMembers().size()  << ")\n"
					  << "\n(channel oper list is "
					  << (*it)->getOperators().size()  << ")\n";
	
			if ((*it)->getMembers().empty() && (*it)->getOperators().empty())
			{
				server->deleteChannel(*it);
				std::cout << "Channel " << (*it)->getName()
						  << " deleted, after "
						  << user->getNickname() << " quits.\n";
			}
		}
		user->removeJoinedChannel((*it)->getId());
	}
}

void	Command::handle_kill(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (!server->isOperator(user)) {
		ERR_NOPRIVILEGES(server, user);
		return ;
	}
	if (msg.params.size() < 2 && msg.trailing.empty()) {
		ERR_NEEDMOREPARAMS(server, user, "KILL");
		return ;
	}

	std::string	targetNick = msg.params[0];
	User	*target = server->getUserByNickname(targetNick);

	if (!target) {
		ERR_NOSUCHNICK(server, user, targetNick);
		return ;
	}
	if (server->isOperator(target)) {
		ERR_CANTKILLOTHEROP(server, user);
		return ;
	}

	std::ostringstream killMsg;
	killMsg << ":MiniIRCd ERROR :You have been killed by "
			<< user->getNickname() << " :"
			<< msg.trailing;
	target->bufferMessage(server, killMsg.str());
	killMsg.str("");
	killMsg.clear();
	killMsg << "Killed by "
			<< user->getNickname()<< " :"
			<< msg.trailing;
	server->disconnectUser(target->getFd(), killMsg.str());
}

void	Command::handle_cap(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty())
		return;

	std::string sub = msg.params.size() ? msg.params[0] : "";
	if (sub == "LS")
		user->bufferMessage(server, ":MiniIRCd CAP * LS :End of CAP LS negotiation");
	else if (sub == "END")
		return;
	else
		user->bufferMessage(server, ":MiniIRCd NOTICE * :Unknown CAP subcommand");
}

bool	Command::handle_who(MiniIRCd *server, User *user, const IRCMessage msg)
{
	if (msg.params.empty())
		return false;
	std::string	mask = msg.params[0];

	if (mask[0] == '#') {
		Channel	*chan = server->getChannelByName(mask);
		if (!chan) {
			ERR_NOSUCHCHANNEL(server, user, mask);
			return false;
		}
		std::list<User *>	members = chan->getMembers();
		for (std::list<User *>::iterator it = members.begin(); it != members.end(); it++) {
			User	*u = *it;
			std::string	flags = chan->isOperator(u) ? "@" : (u->isInvisible() ? "" : "");
			std::string	reply = ":MiniIRCd 352 " + GET_NICK(user) + " " + mask + " ~" + u->getUsername() + " localhost MiniIRCd " + u->getNickname() + " H :0 " + u->getUsername();
			user->bufferMessage(server, reply);
		}
		RPL_ENDOFWHO(server, user, mask);
	}
	return true;
}


bool	Command::handle_pass(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (user->isPasswordSet()) {
		ERR_ALREADYREGISTERED(server, user);
		return true;
	}
	if (msg.params.empty() && !server->getPassword().empty()) {
		ERR_NEEDMOREPARAMS(server, user, "PASS");
		return false;
	}

	if (server->getPassword().empty() || msg.params[0] == server->getPassword()) {
		user->setPasswordSet(true);
		return true;
	} else {
		ERR_PASSWDMISMATCH(server, user);
		return false;
	}
}

bool	Command::handle_oper(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.size() < 2) {
		ERR_NEEDMOREPARAMS(server, user, "OPER");
		return false;
	}
	if (msg.params[0] != "MiniIRCd"
		&& msg.params[0] != "miniircd"
		&& msg.params[0] != "MINIIRCD") {
		ERR_NOSUCHSERVER(server, user);
		return false;
	}
	if (msg.params[1] == server->getOperPassword()) {
		server->addOperator(user);
		RPL_YOUREOPER(server, user);
	} else {
		ERR_PASSWDMISMATCH(server, user);
	}
	return true;
}


bool	Command::handle_mode(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty())
		return false;

	std::string	target = msg.params[0];

	if (target[0] == '#') {
		Channel	*chan = server->getChannelByName(target);
		if (!chan) {
			ERR_NOSUCHCHANNEL(server, user, target);
			return false;
		}

		if (msg.params.size() == 1) {
			std::string	modes = "+";
			std::string	modeArgs = "";

			if (chan->isInviteMode())
				modes += "i";
			if (chan->isTopicMode())
				modes += "t";
			if (!chan->getPassword().empty()) {
				modes += "k";
				if (chan->isMember(user))
					modeArgs += chan->getPassword() + " ";
			}

			int	limit = chan->getUserLimit();
			if (limit > 0) {
				modes += "l";
				std::ostringstream	oss;
				oss << limit;
				if (chan->isMember(user))
					modeArgs += oss.str();
			}
			if (!modeArgs.empty())
				modes += " " + modeArgs;
 
			RPL_CHANNELMODEIS(server, user, target, modes);
			RPL_CREATIONTIME(server, user, target, chan->getCreationTime());
			return true;
		}

		if (!chan->isMember(user)) {
			ERR_NOTONCHANNEL(server, user, target);
			return false;
		}

		std::string	modesStr = msg.params[1];
		std::vector<std::string>	args(msg.params.begin() + 2, msg.params.end());

		if (modesStr == "b")
			return true;

		if (!chan->isOperator(user)) {
			ERR_CHANOPRIVSNEEDED(server, user, target);
			return false;
		}

		size_t	argIdx = 0;
		bool	adding = true;

		std::string	plus_modes;
		std::string	plus_args;
		std::string	minus_modes;
		std::string	minus_args;

		for (size_t i = 0; i < modesStr.size(); i++) {
			char c = modesStr[i];

			if (c == '+') {
				adding = true;
			} else if (c == '-') {
				adding = false;
			} else {
				switch (c) {
					case 'i': 
						chan->setInviteMode(adding);
						if (adding && plus_modes.find("i") == std::string::npos) plus_modes += "i";
						else if (minus_modes.find("i") == std::string::npos) minus_modes += "i";
						break;
					case 't': 
						chan->setTopicMode(adding);
						if (adding && plus_modes.find("t") == std::string::npos) plus_modes += "t";
						else if (minus_modes.find("t") == std::string::npos) minus_modes += "t";
						break;
					case 'o': 
						if (argIdx < args.size()) {
							std::string	targetNick = args[argIdx++];
							User	*targetUser = server->getUserByNickname(targetNick);

							if (targetUser && chan->isMember(targetUser)) {
								if (adding && plus_modes.find("o") == std::string::npos) {
									chan->addOperator(targetUser);
									plus_modes += "o";
									plus_args += targetNick + " ";
								} else if (minus_modes.find("o") == std::string::npos) {
									chan->removeOperator(targetUser);
									minus_modes += "o";
									minus_args += targetNick + " ";
								}
							}
						}
						break;
					case 'k': 
						if (adding && plus_modes.find("k") == std::string::npos) {
							if (argIdx < args.size()) {
								std::string	newKey = args[argIdx++];
								chan->setPassword(newKey);
								plus_modes += "k";
								plus_args += newKey + " ";
							}
						} else if (minus_modes.find("k") == std::string::npos) {
							chan->setPassword("");
							minus_modes += "k";
						}
						break;
					case 'l': 
						if (adding && plus_modes.find("l") == std::string::npos) {
							if (argIdx < args.size()) {
								int	limit = std::atoi(args[argIdx++].c_str());
								if (limit != 0) {
									chan->setUserLimit(limit);
									plus_modes += "l";
									std::ostringstream os;
									os << limit << " ";
									plus_args += os.str();
								}
							}
						} else if (minus_modes.find("l") == std::string::npos) {
							chan->setUserLimit(-1);
							minus_modes += "l";
						}
						break;
					case 'b': 
						break;
					default: ERR_UNKNOWNMODE(server, user, std::string(1, c)); break;
				}
			}
		}

		if (!plus_modes.empty() || !minus_modes.empty()) {
			std::ostringstream	oss;
			oss << ":" << user->getHostMask() << " MODE " << target;

			if (!plus_modes.empty())
				oss << " +" << plus_modes << " " << plus_args;
			if (!minus_modes.empty())
				oss << " -" << minus_modes << " " << minus_args;

			std::string	broadcastMsg = oss.str();
			size_t	end = broadcastMsg.find_last_not_of(" ");
			if (end != std::string::npos)
				broadcastMsg = broadcastMsg.substr(0, end + 1);
			chan->broadcast(server, NULL, broadcastMsg);
		}
	} else {
		User	*targetUser = server->getUserByNickname(target);
		if (!targetUser) {
			ERR_NOSUCHNICK(server, user, target);
			return false;
		}

		if (targetUser != user) {
			ERR_USERDONTMATCH(server, user);
			return false;
		}

		if (msg.params.size() < 2)
			return true;

		std::string	modesStr = msg.params[1];
		bool	adding = true;

		for (size_t i = 0; i < modesStr.size(); i++) {
			char	c = modesStr[i];

			if (c == '+')
				adding = true;
			else if (c == '-')
				adding = false;
			else if (c == 'i') {
				if (adding)
					user->setInvisible(true);
				else
					user->setInvisible(false);

				user->bufferMessage(server, ":MiniIRCd MODE " + user->getNickname() + " :" + std::string(adding ? "+i" : "-i"));
			}
		}
	}

	return true;
}

bool	Command::handle_kick(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.size() < 2) {
		ERR_NEEDMOREPARAMS(server, user, "KICK");
		return false;
	}
	std::string	chanName = msg.params[0];
	std::string	targetNick = msg.params[1];
	std::string	reason = msg.trailing.empty() ? "for no apparent reason..." : msg.trailing;

	Channel	*chan = server->getChannelByName(chanName);
	if (!chan) {
		ERR_NOSUCHCHANNEL(server, user, chanName);
		return false;
	}
	if (!chan->isMember(user)) {
		ERR_NOTONCHANNEL(server, user, chanName);
		return false;
	}
	if (!chan->isOperator(user)) {
		ERR_CHANOPRIVSNEEDED(server, user, chanName);
		return false;
	}
	User	*target	= server->getUserByNickname(targetNick);
	if (!target || !chan->isMember(target)) {
		ERR_USERNOTINCHANNEL(server, user, targetNick, chanName);
		return false;
	}

	std::string	msgStr = ":" + user->getHostMask() +  " KICK " + chanName + " " + targetNick + " :" + reason;
	chan->broadcast(server, NULL, msgStr);
	chan->removeMember(target);
	target->removeJoinedChannel(chan->getId());
	return true;
}

bool	Command::handle_topic(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty()) {
		ERR_NEEDMOREPARAMS(server, user, "TOPIC");
		return false;
	}
	std::string	chanName = msg.params[0];
	Channel	*chan = server->getChannelByName(chanName);

	if (!chan) {
		ERR_NOSUCHCHANNEL(server, user, chanName);
		return false;
	}

	// Get topic
	if (msg.trailing.empty()) {
		if (chan->getTopic().empty())
			RPL_NOTOPIC(server, user, chanName);
		else {
			RPL_TOPIC(server, user, chanName, chan->getTopic());
			RPL_TOPICWHOTIME(server, user, chanName, chan->getTopicCreator(), chan->getTopicTime());
		}
		return true;
	}

	// Set topic
	if (!chan->isTopicMode() && !chan->isMember(user)) {
		ERR_NOTONCHANNEL(server, user, chanName);
		return false;
	}
	
	if (chan->isTopicMode() && !chan->isOperator(user)) {
		ERR_CHANOPRIVSNEEDED(server, user, chanName);
		return false;
	}

	std::string	newTopic = msg.trailing;
	chan->setTopic(newTopic, user->getHostMask());
	chan->broadcast(server, NULL, ":" + user->getHostMask() + " TOPIC " + chanName + " :" + newTopic);
	return true;
}

bool	Command::handle_invite(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.size() < 2) {
		ERR_NEEDMOREPARAMS(server, user, "INVITE");
		return false;
	}
	std::string	targetNick = msg.params[0];
	std::string	chanName = msg.params[1];
	Channel	*chan = server->getChannelByName(chanName);

	if (!chan) {
		ERR_NOSUCHCHANNEL(server, user, chanName);
		return false;
	}
	if (!chan->isMember(user)) {
		ERR_NOTONCHANNEL(server, user, chanName);
		return false;
	}
	if (chan->isInviteMode() && !chan->isOperator(user)) {
		ERR_CHANOPRIVSNEEDED(server, user, chanName);
		return false;
	}
	User	*target = server->getUserByNickname(targetNick);
	if (!target) {
		ERR_NOSUCHNICK(server, user, targetNick);
		return false;
	}
	if (chan->isMember(target)) {
		ERR_USERONCHANNEL(server, user, targetNick, chanName);
		return false;
	}

	chan->addInvited(target);
	target->bufferMessage(server, ":" + user->getHostMask() + " INVITE " + targetNick + " :" + chanName);
	RPL_INVITING(server, user, targetNick, chanName);
	return true;
}

bool	Command::handle_whois(MiniIRCd *server, User *user, const IRCMessage msg) {
	if (msg.params.empty())
		return false;
	std::string	nick = msg.params[0];
	User	*target = server->getUserByNickname(nick);

	if (!target) {
		ERR_NOSUCHNICK(server, user, nick);
		return false;
	}

	RPL_WHOISUSER(server, user, target->getNickname(), target->getUsername(), target->getUsername());
	RPL_WHOISSERVER(server, user, target->getNickname(), "MiniIRCd", server->getCreationTime());
	RPL_ENDOFWHOIS(server, user, target->getNickname());
	return true;
}

Command::~Command(void) {}
