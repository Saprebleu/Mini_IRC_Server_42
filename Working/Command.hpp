/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Command.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 17:07:21 by rbaticle          #+#    #+#             */
/*   Updated: 2026/02/17 12:17:02 by jayzatov         ###   ########.fr       */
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
#define ERR_NOSUCHNICK(srv, usr, nick) (usr->bufferMessage(srv, ":MiniIRCd 401 " + GET_NICK(usr) + " " + nick + " :No such nick/channel"))
#define ERR_NOSUCHSERVER(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 402 " + GET_NICK(usr) + " :No such server"))
#define ERR_NOSUCHCHANNEL(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 403 " + GET_NICK(usr) + " " + chan + " :No such channel"))
#define ERR_CANNOTSENDTOCHAN(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 404 " + GET_NICK(usr) + " " + chan + " :Cannot send to channel"))
#define ERR_TOOMANYCHANNELS(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 405 " + GET_NICK(usr) + " :" + chan))
#define ERR_NORECIPIENT(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 411 " + GET_NICK(usr) + " :No recipient given (PRIVMSG)"))
#define ERR_NOTEXTTOSEND(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 412 " + GET_NICK(usr) + " :No text to send"))
#define ERR_NOCMD(srv, usr, cmd) (usr->bufferMessage(srv, ":MiniIRCd 421 " + GET_NICK(usr) + " " + cmd + " :Unknown command"))
#define ERR_NONICKNAMEGIVEN(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 431 " + GET_NICK(usr) + " :No nickname given"))
#define ERR_ERRONEUSNICKNAME(srv, usr, nick) (usr->bufferMessage(srv, ":MiniIRCd 432 " + GET_NICK(usr) + " " + nick + " :Erroneus nickname"))
#define ERR_ERRONEUSUSERNAME(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 432 " + GET_NICK(usr) + " :Erroneus username"))
#define ERR_NICKNAMEINUSE(srv, usr, nick) (usr->bufferMessage(srv, ":MiniIRCd 433 * " + nick + " :Nickname is already in use"))
#define ERR_USERNOTINCHANNEL(srv, usr, nick, chan) (usr->bufferMessage(srv, ":MiniIRCd 441 " + GET_NICK(usr) + " " + nick + " " + chan + " :They aren't on that channel"))
#define ERR_NOTONCHANNEL(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 442 " + GET_NICK(usr) + " " + chan + " :You're not on that channel"))
#define ERR_USERONCHANNEL(srv, usr, nick, chan) (usr->bufferMessage(srv, ":MiniIRCd 443 " + GET_NICK(usr) + " " + nick + " " + chan + " :is already on channel"))
#define ERR_NEEDMOREPARAMS(srv, usr, cmd) (usr->bufferMessage(srv, ":MiniIRCd 461 " + GET_NICK(usr) + " " + cmd + " :Not enough parameters"))
#define ERR_ALREADYREGISTERED(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 462 " + GET_NICK(usr) + " :You may not reregister again"))
#define ERR_PASSWDMISMATCH_USER(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 464 " + GET_NICK(usr) + " :Password required"))
#define ERR_PASSWDMISMATCH(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 464 " + GET_NICK(usr) + " :Password incorrect"))
#define ERR_CHANNELISFULL(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 471 " + GET_NICK(usr) + " " + chan + " :Cannot join channel (+l)"))
#define ERR_INVITEONLYCHAN(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 473 " + GET_NICK(usr) + " " + chan + " :Cannot join channel (+i)"))
#define ERR_UNKNOWNMODE(srv, usr, mode) (usr->bufferMessage(srv, ":MiniIRCd 472 " + GET_NICK(usr) + " " + mode + " :is unknown mode char"))
#define ERR_BADCHANNELKEY(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 475 " + GET_NICK(usr) + " " + chan + " :Cannot join channel (+k)"))
#define ERR_BADCHANNAME(srv, usr, name) (usr->bufferMessage(srv, ":MiniIRCd 479 " + GET_NICK(usr) + " " + name + " :Illegal channel name"))
#define ERR_NOPRIVILEGES(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 481 " + GET_NICK(usr) + " :Permission denied - You're not an IRC operator"))
#define ERR_CHANOPRIVSNEEDED(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 482 " + GET_NICK(usr) + " " + chan + " :You're not channnel operator"))
#define ERR_CANTKILLOTHEROP(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 483 " + GET_NICK(usr) + " :You cant kill yourself or another operator!"))
#define ERR_USERDONTMATCH(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 502 " + GET_NICK(usr) + " :Cannot change mode for other users"))

// Replies
#define RPL_WELCOME(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 001 " + GET_NICK(usr) + " :\033[94mWelcome to MiniIRCd, made by Jeanne, Dean and Raphaël\033[37m"))
#define RPL_YOURHOST(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 002 " + GET_NICK(usr) + " :Your host is MiniIRCd, running version 1.0"))
#define RPL_CREATED(srv, usr, date) (usr->bufferMessage(srv, ":MiniIRCd 003 " + GET_NICK(usr) + " :This server was created " + date))
#define RPL_MYINFO(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 004 " + GET_NICK(usr) + " MiniIRCd 1.0 o o"))
#define RPL_WHOISUSER(srv, requester, target, user, real) (requester->bufferMessage(srv, ":MiniIRCd 311 " + GET_NICK(requester) + " " + target + " ~" + user + " localhost * :" + real))
#define RPL_WHOISSERVER(srv, requester, target, server, info) (requester->bufferMessage(srv, ":MiniIRCd 312 " + GET_NICK(requester) + " " + target + " MiniIRCd :" + info))
#define RPL_ENDOFWHO(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 315 " + GET_NICK(usr) + " " + chan + " :End of WHO list"))
#define RPL_ENDOFWHOIS(srv, requester, target) (requester->bufferMessage(srv, ":MiniIRCd 318 " + GET_NICK(requester) + " " + target + " :End of /WHOIS list"))
#define RPL_CHANNELMODEIS(srv, usr, chan, modes) (usr->bufferMessage(srv, ":MiniIRCd 324 " + GET_NICK(usr) + " " + chan + " " + modes))
#define RPL_CREATIONTIME(srv, usr, chan, time) (usr->bufferMessage(srv, ":MiniIRCd 329 " + GET_NICK(usr) + " " + chan + " " + time))
#define RPL_NOTOPIC(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 331 " + GET_NICK(usr) + " " + chan + " :No topic is set"))
#define RPL_TOPIC(srv, usr, chan, topic) (usr->bufferMessage(srv, ":MiniIRCd 332 " + GET_NICK(usr) + " " + chan + " :" + topic))
#define RPL_TOPICWHOTIME(srv, usr, chan, creator, time) (usr->bufferMessage(srv, ":MiniIRCd 333 " + GET_NICK(usr) + " " + chan + " " + creator + " " + time))
#define RPL_INVITING(srv, usr, nick, chan) (usr->bufferMessage(srv, ":MiniIRCd 341 " + GET_NICK(usr) + " " + nick + " " + chan))
#define RPL_NAMEREPLY(srv, usr, chan, names) (usr->bufferMessage(srv, ":MiniIRCd 353 " + GET_NICK(usr) + " = " + chan + " :" + names))
#define RPL_ENDOFNAMES(srv, usr, chan) (usr->bufferMessage(srv, ":MiniIRCd 366 " + GET_NICK(usr) + " " + chan + " :End of /NAMES list"))
#define RPL_YOUREOPER(srv, usr) (usr->bufferMessage(srv, ":MiniIRCd 381 " + GET_NICK(usr) + " :You are now an IRC operator"))

class Command {
public:
	static bool			handle_ping(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_pass(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_nick(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_user(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_join(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_part(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_privmsg(MiniIRCd *server, User *user, const IRCMessage msg);
	static bool			handle_notice(MiniIRCd *server, User *user, const IRCMessage msg);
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
