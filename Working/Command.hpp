/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Command.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 17:07:21 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/21 16:46:02 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "IRCParser.hpp"
#include "User.hpp"

// ##############		MACROS		############## //
// Helpers
#define GET_NICK(u) ((u)->getNickname().empty() ? "*" : (u)->getNickname())

// Errors
#define ERR_NOSUCHCHANNEL(srv, usr, chan) usr->bufferMessage(srv, ":miniircd 403 " GET_NICK(usr) " " + chan + ":No such channel")
#define ERR_NOTONCHANNEL(srv, usr, chan) usr->bufferMessage(srv, ":miniircd 442 " GET_NICK(usr) " " + chan + ":You're not on that channel")
#define ERR_NEEDMOREPARAMS(srv, usr, cmd) usr->bufferMessage(srv, ":miniircd 461 " GET_NICK(usr) " " + cmd + " :Not enough parameters")

// Replies

class Command {
public:
	static bool			handle_ping(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_pass(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_nick(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_user(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_join(MiniIRCd *server, User *user, const IRCMessage msg);
	static std::string	handle_part(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_privmsg(MiniIRCd *server, User *user, const IRCMessage msg);
	static void			handle_quit(MiniIRCd *server, User *user, const IRCMessage msg);
	static void			handle_cap(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_who(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_mode(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_oper(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_kill(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_invite(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_kick(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_topic(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_whois(MiniIRCd *server, User *user, const IRCMessage msg);
private:
	Command();
	Command(const Command &other);
	Command	&operator=(const Command &other);
	~Command();
};
