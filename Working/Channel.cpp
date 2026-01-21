/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/19 15:02:48 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/19 18:14:03 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Channel.hpp"
#include "MiniIRCd.hpp"
#include "Command.hpp"
#include <iostream>

Channel::Channel(void) {}

Channel::Channel(unsigned int id, std::string name) {
	id_ = id;
	name_ = name;
	invite_mode_ = false;
	t_mode_ = true;
	password_ = "";
	topic_ = "";
	user_limit_ = -1;
}

bool	Channel::isInviteMode(void) const {
	return invite_mode_;
}

bool	Channel::isTopicMode(void) const {
	return t_mode_;
}

unsigned int	Channel::getId(void) const {
	return id_;
}

int	Channel::getUserLimit(void) const {
	return user_limit_;
}

std::vector<User *>	Channel::getOperators(void) const {
	return operators_;
}

std::list<User *>	Channel::getMembers(void) const {
	return members_;
}

std::string	Channel::getTopic(void) const {
	return topic_;
}

std::string	Channel::getName(void) const {
	return name_;
}

std::string	Channel::getPassword(void) const {
	return password_;
}

std::string	Channel::getNames(void) {
	std::string	res = "";
	std::list<User *>::iterator	it;
	for (it = members_.begin(); it != members_.end(); it++) {
		if (it != members_.begin())
			res += " ";
		if (isOperator(*it)) {
			res += "@";
			res += (*it)->getNickname();
		} else
			res += (*it)->getNickname();
	}
	return res;
}

void	Channel::setInviteMode(bool invite_mode) {
	invite_mode_ = invite_mode;
}

void	Channel::setTopicMode(bool t_mode) {
	t_mode_ = t_mode;
}

void	Channel::setId(int id) {
	id_ = id;
}

void	Channel::setName(std::string name) {
	name_ = name;
}

void	Channel::setPassword(std::string password) {
	password_ = password;
}

void	Channel::addOperator(User *op) {
	operators_.push_back(op);
}

void	Channel::removeOperator(User *op) {
	for (std::vector<User *>::iterator it = operators_.begin(); it != operators_.end(); it++) {
		if (*it == op) {
			operators_.erase(it);
			return ; // TODO: check if possible to add twice the same oprator
		}
	}
}

bool	Channel::addMember(User *user) {
	for (std::list<User *>::iterator it = members_.begin(); it != members_.end(); it++) {
		if ((*it)->getNickname() == user->getNickname())
			return false;
	}
	members_.push_back(user);
	return true;
}

void	Channel::removeMember(User *user) {
	for (std::list<User *>::iterator it = members_.begin(); it != members_.end(); it++) {
		if ((*it)->getNickname() == user->getNickname()) {
			members_.erase(it);
			return ;
		}
	}
}

void	Channel::addInvited(User *user) {
	invited_.push_back(user);
}

void	Channel::removeInvited(User *user) {
	for (std::vector<User *>::iterator it = invited_.begin(); it != invited_.end(); it++) {
		if ((*it)->getNickname() == user->getNickname()) {
			invited_.erase(it);
			return ;
		}
	}
}

void	Channel::setUserLimit(int limit) {
	user_limit_ = limit;
}

bool	Channel::isMember(User *user) {
	for (std::list<User *>::iterator it = members_.begin(); it != members_.end(); it++) {
		if ((*it)->getNickname() == user->getNickname())
			return true;
	}
	return false;
}

bool	Channel::isOperator(User *user) {
	for (std::vector<User *>::iterator it = operators_.begin(); it != operators_.end(); it++) {
		if ((*it)->getNickname() == user->getNickname())
			return true;
	}
	return false;
}

bool	Channel::isInvited(User *user) {
	for (std::vector<User *>::iterator it = invited_.begin(); it != invited_.end(); it++) {
		if ((*it)->getNickname() == user->getNickname())
			return true;
	}
	return false;
}

bool	Channel::broadcast(MiniIRCd *server, User *sender, std::string message) {
	if (members_.empty())
		return false;
	for (std::list<User *>::iterator it = members_.begin(); it != members_.end(); it++) {
		if (!sender || (*it)->getNickname() != sender->getNickname())
			(*it)->bufferMessage(server, message);
	}
	return true;
}

bool	Channel::disconnectUser(MiniIRCd *server, User *user, std::string reason) {
	std::cout << user->getNickname() << " has left " << name_ << "\n";
	removeMember(user);
	removeOperator(user);
	removeInvited(user);
	user->removeJoinedChannel(id_);
	if (members_.empty() && operators_.empty())
		return false;
	if (reason.length() == 0)
		broadcast(server, NULL, PARTNOREASON(user->getNickname(), user->getUsername(), name_));
	else
		broadcast(server, NULL, PART(user->getNickname(), user->getUsername(), name_, reason));
	return true;
}

User	*Channel::findMember(std::string user_nickname) {
	for	(std::list<User *>::iterator it = members_.begin(); it != members_.end(); it++) {
		if ((*it)->getNickname() == user_nickname)
			return *it;
	}
	return NULL;
}

Channel::~Channel(void) {}
