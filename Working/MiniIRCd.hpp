/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MiniIRCd.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:53:18 by dgerhard          #+#    #+#             */
/*   Updated: 2026/02/17 11:40:04 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <netinet/in.h>
#include <string>
#include <map>
#include <set>
#include <vector>
#include <csignal>
#include "User.hpp"
#include "Channel.hpp"


class MiniIRCd {
public:
	static volatile bool	shutdown;

	MiniIRCd(void);
	MiniIRCd(const std::string& port, const std::string& password = " ");
	MiniIRCd(const MiniIRCd &other);

	const std::string			&getPassword(void) const;
	std::map<std::string, int>	getNickMap(void) const;
	std::map<int, User *>		getUsers(void) const;
	std::vector<Channel *>		getChannels(void) const;
	User						*getUserByNickname(const std::string &nickname);
	User						*getUserByFd(int fd);
	Channel						*getChannelById(int id);
	Channel						*getChannelByName(std::string name);
	std::string					getOperPassword(void) const;
	std::string					getCreationTime(void) const;
	bool						isOperator(User *user) const;
	
	void						addOperator(User *user);
	void						addNickname(std::string nickname, int fd);
	bool						addChannel(std::string channelName, User *creator, std::string password);

	void						monitorWriteEvent(int fd, bool enable);

	void						run(); // Run loop throw exception on error
	void						disconnectUser(int fd, const std::string& reason = std::string("leaving"));
	void						deleteChannel(Channel *channel);

	~MiniIRCd();

private:
	std::vector<struct pollfd>	pollfds_;
	int							server_socket_;
	int							max_chan_id_;
	sockaddr_in					socket_infos_;
	std::string					oper_password_;
	std::string					port_;
	std::string					server_password_;
	std::string					created_time_;
	std::map<std::string, int>	nick_map_;
	std::map<int, User *>		users_;
	std::vector<Channel *>		channels_;
	std::set<int>				operators_;

	void	newUser(void);
	bool	readUser(int fd);

	void	setCreatedTime(void);

	bool	handle_command(int fd, std::string cmd);

};

class SocketErrorException : public std::exception {
public:
	const char *what() const throw();
};

class BindErrorException : public std::exception {
public:
	const char *what() const throw();
};

class ListenErrorException : public std::exception {
public:
	const char *what() const throw();
};

class AcceptErrorException : public std::exception {
public:
	const char *what() const throw();
};

class NonBlockErrorException : public std::exception {
public:
	const char *what() const throw();
};

class PollErrorException : public std::exception {
public:
	const char *what() const throw();
};
