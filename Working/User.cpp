/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   User.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 14:36:35 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/30 11:08:21 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "User.hpp"
#include "MiniIRCd.hpp"
#include <cctype>
#include <sys/socket.h>
#include <sys/select.h>
#include <iostream>

User::User(void) {
	passwordSet_ = false;
	nicknameSet_ = false;
	usernameSet_ = false;
	welcomeSent_ = false;
	invisible_ = false;
	to_send_ = "";
}

User::User(unsigned int fd) {
	fd_ = fd;
	passwordSet_ = false;
	nicknameSet_ = false;
	usernameSet_ = false;
	welcomeSent_ = false;
	invisible_ = false;
	to_send_ = "";
}

User::User(std::string nickname, unsigned int fd, std::string username) {
	nickname_ = nickname;
	nicknameSet_ = true;
	username_ = username;
	usernameSet_ = true;
	fd_ = fd;
	passwordSet_ = false;
	welcomeSent_ = false;
	invisible_ = false;
	to_send_ = "";
}

User::User(const User &other) {
	*this = other;
}

User	&User::operator=(const User &other) {
	fd_ = other.getFd();
	invisible_ = other.isInvisible();
	passwordSet_ = other.isPasswordSet();
	nicknameSet_ = other.isNicknameSet();
	usernameSet_ = other.isUsernameSet();
	welcomeSent_ = other.isWelcomeSent();
	nickname_ = other.getNickname();
	username_ = other.getUsername();
	currChannel_ = other.getCurrChannel();
	joinedChannels_ = other.joinedChannels_;
	return (*this);
}

int	User::getFd(void) const {
	return fd_;
}

bool	User::isInvisible(void) const {
	return invisible_;
}

bool	User::isPasswordSet(void) const {
	return passwordSet_;
}

bool	User::isNicknameSet(void) const {
	return nicknameSet_;
}

bool	User::isUsernameSet(void) const {
	return usernameSet_;
}

bool	User::isWelcomeSent(void) const {
	return welcomeSent_;
}

std::string	User::getNickname(void) const {
	return nickname_;
}

std::string	User::getUsername(void) const {
	return username_;
}

unsigned int	User::getCurrChannel(void) const {
	return currChannel_;
}

bool	User::isAuth(void) {
	return (nicknameSet_ && usernameSet_ && passwordSet_);
}

std::list<unsigned int>	&User::getJoinedChannels(void) {
	return joinedChannels_;
}

void	User::setFd(int fd) {
	fd_ = fd;
}

void	User::setInvisible(bool isInvisible) {
	invisible_ = isInvisible;
}

void	User::setPasswordSet(bool passwordSet) {
	passwordSet_ = passwordSet;
}

void	User::setNicknameSet(bool nicknameSet) {
	nicknameSet_ = nicknameSet;
}

void	User::setUsernameSet(bool usernameSet) {
	usernameSet_ = usernameSet;
}

void	User::setWelcomeSent(bool welcomeSent) {
	welcomeSent_ = welcomeSent;
}

void	User::setNickname(std::string nickname) {
	nickname_ = nickname;
	nicknameSet_ = true;
}

void	User::setUsername(std::string username) {
	username_ = username;
	usernameSet_ = true;
}

void	User::setCurrChannel(unsigned int channel) {
	currChannel_ = channel;
}

bool	User::sendMessages(MiniIRCd *server) {
	if (to_send_.length() == 0)
		return false;

	int	sent_bytes = send(fd_, to_send_.c_str(), to_send_.size(), 0);

	if (sent_bytes == -1) {
		if (nicknameSet_) {
			std::cout << "Couldn't send message to : " << nickname_ << "\n";
		} else
			std::cout << "Couldn't send message to : fd[" << fd_ << "]\n";
		return false;
	}
	if (nicknameSet_) {
		std::cout << nickname_ << "-> " << to_send_.substr(0, sent_bytes) << "\n";
	} else {
		std::cout << "[" << fd_ << "]-> " << to_send_.substr(0, sent_bytes)  << "\n";
	}

	to_send_.erase(0, sent_bytes);

	if (to_send_.length() == 0)
		server->monitorWriteEvent(fd_, false);
	return true;
}

bool	User::bufferMessage(MiniIRCd *server, std::string msg) {
	to_send_ += msg;
	server->monitorWriteEvent(fd_, true);
	to_send_ += "\r\n";
	return true;
}

void	User::addJoinedChannel(unsigned int channel) {
	joinedChannels_.push_back(channel);
}

void	User::removeJoinedChannel(unsigned int channel) {
	joinedChannels_.remove(channel);
}

bool	User::isValidNickname(const std::string &nick) const {
	if (nick.empty() || nick.size() > MAX_NICKLEN) return false;
	if (!std::isalpha(nick[0])) return false;
	for (size_t i = 0; i < nick.size(); ++i) {
		char	c = nick[i];
		if (!std::isprint(c)) return false;
		if (!(std::isalnum(c) || c == '-' || c == '_' || c == '\\' || c == '|' || c == '[' || c == ']'))
			return false;
	}
	return true;
}

bool	User::isValidUsername(const std::string &username) const {
	if (username.empty() || username.size() > MAX_NICKLEN) return false;
	if (!std::isalpha(username[0])) return false;
	for (size_t i = 0; i < username.size(); ++i) {
		char	c = username[i];
		if (!std::isprint(c)) return false;
		if (!(std::isalnum(c) || c == '-' || c == '_' || c == '\\' || c == '|' || c == '[' || c == ']'))
			return false;
	}
	return true;
}

std::string User::getHostMask(void) const {
	std::string nick = nickname_.empty() ? "*" : nickname_;
	std::string user = username_.empty() ? "user" : username_;
	return nick + "!~" + user + "@localhost";
}

User::~User(void) {}
