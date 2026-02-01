/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Command.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 17:07:21 by rbaticle          #+#    #+#             */
/*   Updated: 2026/02/01 13:48:10 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "IRCParser.hpp"
#include "User.hpp"

// ##############		MACROS		############## //
// Helpers
#define MAX_CHANNELS_PER_USER 5
#define GET_NICK(u) ((u)->getNickname().empty() ? "*" : (u)->getNickname())

// Errors
#define ERR_NOSUCHNICK(srv, usr, nick) (usr->bufferMessage(srv, ":miniircd 401 " + GET_NICK(usr) + " " + nick + " :No such nick/channel"))
#define ERR_NOSUCHCHANNEL(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 403 " + GET_NICK(usr) + " " + chan + ":No such channel"))
#define ERR_CANNOTSENDTOCHAN(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 404 " + GET_NICK(usr) + " " + chan + " :Cannot send to channel"))
#define ERR_TOOMANYCHANNELS(srv, usr) (usr->bufferMessage(srv, ":miniircd 405 " + GET_NICK(usr) + " :You have joined too many channels"))
#define ERR_NORECIPIENT(srv, usr) (usr->bufferMessage(srv, ":miniircd 411 " + GET_NICK(usr) + " :No recipient given (PRIVMSG)"))
#define ERR_NOTEXTTOSEND(srv, usr) (usr->bufferMessage(srv, ":miniircd 412 " + GET_NICK(usr) + " :No text to send"))
#define ERR_NOCMD(srv, usr, cmd) (usr->bufferMessage(srv, ":miniircd 421 " + GET_NICK(usr) + " " + cmd + " :Unknown command"))
#define ERR_NONICKNAMEGIVEN(srv, usr) (usr->bufferMessage(srv, ":miniircd 431 " + GET_NICK(usr) + " :No nickname given"))
#define ERR_ERRONEUSNICKNAME(srv, usr, nick) (usr->bufferMessage(srv, ":miniircd 432 " + GET_NICK(usr) + " " + nick + " :Erroneus nickname"))
#define ERR_ERRONEUSUSERNAME(srv, usr) (usr->bufferMessage(srv, ":miniircd 432 " + GET_NICK(usr) + " :Erroneus username"))
#define ERR_NICKNAMEINUSE(srv, usr, nick) (usr->bufferMessage(srv, ":miniircd 433 * " + nick + " :Nickname is already in use"))
#define ERR_USERNOTINCHANNEL(srv, usr, nick, chan) (usr->bufferMessage(srv, ":miniircd 441 " + GET_NICK(usr) + " " + nick + " " + chan + " :They aren't on that channel"))
#define ERR_NOTONCHANNEL(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 442 " + GET_NICK(usr) + " " + chan + ":You're not on that channel"))
#define ERR_USERONCHANNEL(srv, usr, nick, chan) (usr->bufferMessage(srv, ":miniircd 443 " + GET_NICK(usr) + " " + nick + " " + chan + " :is already on channel"))
#define ERR_NEEDMOREPARAMS(srv, usr, cmd) (usr->bufferMessage(srv, ":miniircd 461 " + GET_NICK(usr) + " " + cmd + " :Not enough parameters"))
#define ERR_ALREADYREGISTERED(srv, usr) (usr->bufferMessage(srv, ":miniircd 462 " + GET_NICK(usr) + " :You may not reregister"))
#define ERR_PASSWDMISMATCH_USER(srv, usr) (usr->bufferMessage(srv, ":miniircd 464 " + GET_NICK(usr) + " :Password required"))
#define ERR_PASSWDMISMATCH(srv, usr) (usr->bufferMessage(srv, ":miniircd 464 " + GET_NICK(usr) + " :Password incorrect"))
#define ERR_CHANNELISFULL(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 471 " + GET_NICK(usr) + " " + chan + " :Cannot join channel (+l)"))
#define ERR_INVITEONLYCHAN(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 473 " + GET_NICK(usr) + " " + chan + " :Cannot join channel (+i)"))
#define ERR_UNKNOWNMODE(srv, usr, mode) (usr->bufferMessage(srv, ":miniircd 472 " + GET_NICK(usr) + " " + mode + " :is unknown mode char"))
#define ERR_BADCHANNELKEY(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 475 " + GET_NICK(usr) + " " + chan + " :Cannot join channel (+k)"))
#define ERR_BADCHANNAME(srv, usr, name) (usr->bufferMessage(srv, ":miniircd 479 " + GET_NICK(usr) + " " + name + " :Illegal channel name"))
#define ERR_NOPRIVILEGES(srv, usr) (usr->bufferMessage(srv, ":miniircd 481 " + GET_NICK(usr) + " :Permission denied - You're not an IRC operator"))
#define ERR_CHANOPRIVSNEEDED(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 482 " + GET_NICK(usr) + " " + chan + " :You're not channnel operator"))
#define ERR_CANTKILLOTHEROP(srv, usr) (usr->bufferMessage(srv, ":miniircd 483 " + GET_NICK(usr) + " :You cant kill yourself or another operator!"))
#define ERR_USERDONTMATCH(srv, usr) (usr->bufferMessage(srv, ":miniircd 502 " + GET_NICK(usr) + " :Cannot change mode for other users"))

// Replies
#define RPL_WELCOME(srv, usr) (usr->bufferMessage(srv, ":miniircd 001 " + GET_NICK(usr) + " :Welcome to miniircd, made by Jeanne, Dean and Raphaël"))
#define RPL_YOURHOST(srv, usr) (usr->bufferMessage(srv, ":miniircd 002 " + GET_NICK(usr) + " :Your host is miniircd, running version 1.0"))
#define RPL_CREATED(srv, usr, date) (usr->bufferMessage(srv, ":miniircd 003 " + GET_NICK(usr) + " :This server was created " + date))
#define RPL_MYINFO(srv, usr) (usr->bufferMessage(srv, ":miniircd 004 " + GET_NICK(usr) + " miniircd 1.0 o o"))
#define RPL_WHOISUSER(srv, requester, target, user, real) (requester->bufferMessage(srv, ":miniircd 311 " + GET_NICK(requester) + " " + target + " ~" + user + " localhost * :" + real))
#define RPL_WHOISSERVER(srv, requester, target, server, info) (requester->bufferMessage(srv, ":miniircd 312 " + GET_NICK(requester) + " " + target + " MiniIRCd :" + info))
#define RPL_ENDOFWHO(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 315 " + GET_NICK(usr) + " " + chan + " :End of WHO list"))
#define RPL_ENDOFWHOIS(srv, requester, target) (requester->bufferMessage(srv, ":miniircd 318 " + GET_NICK(requester) + " " + target + " :End of /WHOIS list"))
#define RPL_CHANNELMODEIS(srv, usr, chan, modes) (usr->bufferMessage(srv, ":miniircd 324 " + GET_NICK(usr) + " " + chan + " " + modes))
#define RPL_CREATIONTIME(srv, usr, chan, time) (usr->bufferMessage(srv, ":miniircd 329 " + GET_NICK(usr) + " " + chan + " " + time))
#define RPL_NOTOPIC(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 331 " + GET_NICK(usr) + " " + chan + " :No topic is set"))
#define RPL_TOPIC(srv, usr, chan, topic) (usr->bufferMessage(srv, ":miniircd 332 " + GET_NICK(usr) + " " + chan + " :" + topic))
#define RPL_TOPICWHOTIME(srv, usr, chan, creator, time) (usr->bufferMessage(srv, ":miniircd 333 " + GET_NICK(usr) + " " + chan + " " + creator + " " + time))
#define RPL_INVITING(srv, usr, nick, chan) (usr->bufferMessage(srv, ":miniircd 341 " + GET_NICK(usr) + " " + nick + " " + chan))
#define RPL_NAMEREPLY(srv, usr, chan, names) (usr->bufferMessage(srv, ":miniircd 353 " + GET_NICK(usr) + " = " + chan + " :" + names))
#define RPL_ENDOFNAMES(srv, usr, chan) (usr->bufferMessage(srv, ":miniircd 366 " + GET_NICK(usr) + " " + chan + " :End of /NAMES list"))
#define RPL_YOUREOPER(srv, usr) (usr->bufferMessage(srv, ":miniircd 381 " + GET_NICK(usr) + " :You are now an IRC operator"))

class Command {
public:
	static bool			handle_ping(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_pass(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_nick(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_user(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_join(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_part(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_privmsg(MiniIRCd *server, User *user, const IRCMessage msg);
	static void			handle_quit(MiniIRCd *server, User *user, const IRCMessage msg);
	static void			handle_cap(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_who(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_mode(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_oper(MiniIRCd *server, User *user, const IRCMessage msg);
	static void			handle_kill(MiniIRCd *server, User *user, const IRCMessage msg);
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
