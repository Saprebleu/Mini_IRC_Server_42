/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   User.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 14:36:35 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/21 16:59:47 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "User.hpp"
#include "MiniIRCd.hpp"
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

std::string User::getHostMask(void) const {
	std::string nick = nickname_.empty() ? "*" : nickname_;
	std::string user = username_.empty() ? "user" : username_;
	return nick + "!~" + user + "@localhost";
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
}

void	User::setUsername(std::string username) {
	username_ = username;
}

void	User::setCurrChannel(unsigned int channel) {
	currChannel_ = channel;
}

bool	User::sendMessages(MiniIRCd *server) {
	if (to_send_.length() == 0)
		return false;
	if (send(fd_, to_send_.c_str(), to_send_.size(), 0) == -1) {
		if (nicknameSet_) {
			std::cout << "Couldn't send message to : " << nickname_ << "\n";
		} else
			std::cout << "Couldn't send message to : fd[" << fd_ << "]\n";
		return false;
	}
	if (nicknameSet_) {
		std::cout << "Message sent to " << nickname_ << " : " << to_send_ << "\n";
	}
	to_send_ = "";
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

User::~User(void) {}
