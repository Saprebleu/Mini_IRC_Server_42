/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   User.hpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 14:36:12 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/29 10:09:05 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <string>
#include <list>

class MiniIRCd;

#define MAX_NICKLEN 10

class User {
public :
	User(void);
	User(unsigned int fd);
	User(std::string nickname, unsigned int fd, std::string username);
	User(const User &other);
	User	&operator=(const User &other);

	int						getFd(void) const;
	bool					isInvisible(void) const;
	bool					isPasswordSet(void) const;
	bool					isNicknameSet(void) const;
	bool					isUsernameSet(void) const;
	bool					isWelcomeSent(void) const;
	std::string				getNickname(void) const;
	std::string				getUsername(void) const;
	unsigned int			getCurrChannel(void) const;
	bool					isAuth(void);
	std::list<unsigned int> &getJoinedChannels(void);

	void					setFd(int fd);
	void					setInvisible(bool isInvisible);
	void					setPasswordSet(bool passwordSet);
	void					setNicknameSet(bool nicknameSet);
	void					setUsernameSet(bool usernameSet);
	void					setWelcomeSent(bool welcomeSent);
	void					setNickname(std::string nickname);
	void					setUsername(std::string username);
	void					setCurrChannel(unsigned int channel);

	bool					sendMessages(MiniIRCd *server);
	bool					bufferMessage(MiniIRCd *server, std::string msg);
	void					addJoinedChannel(unsigned int channel);
	void					removeJoinedChannel(unsigned int channel);
	bool					isValidNickname(const std::string &nick) const;
	bool					isValidUsername(const std::string &username) const;
	std::string				getHostMask(void) const; // nick!~user@host

	~User(void);

private:
	int						fd_;
	bool					invisible_;
	bool					passwordSet_;
	bool					nicknameSet_;
	bool					usernameSet_;
	bool					welcomeSent_;
	std::string				nickname_;
	std::string				username_;
	std::string				to_send_;
	unsigned int			currChannel_;
	std::list<unsigned int>	joinedChannels_;
};
