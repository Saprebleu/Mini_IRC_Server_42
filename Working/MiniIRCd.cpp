/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MiniIRCd.cpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dgerhard <dgerhard@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:58:49 by dgerhard          #+#    #+#             */
/*   Updated: 2026/01/27 17:05:51 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// MY COMMENT AGAIN

#include "MiniIRCd.hpp"
#include "IRCParser.hpp"
#include "Utils.hpp"
#include "Command.hpp"

#include <asm-generic/socket.h>
#include <ctime>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h> 
#include <poll.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <cstdlib>
#include <algorithm>
#include <csignal>

#include <iostream>

volatile sig_atomic_t MiniIRCd::shutdown = 0;

static void signal_handler(int signum) {
	(void)signum;
	MiniIRCd::shutdown = 1;
}

MiniIRCd::MiniIRCd(const std::string& port, const std::string& password) : oper_password_("operpass"),
						port_(port), server_password_(password) {
	socklen_t	size;

	socket_infos_.sin_family = AF_INET;
	socket_infos_.sin_port = htons(std::atoi(port_.c_str()));
	socket_infos_.sin_addr.s_addr = inet_addr("127.0.0.1");
	size = sizeof(socket_infos_);

	server_socket_ = socket(AF_INET, SOCK_STREAM, 0);
	if (server_socket_ == -1)
		throw SocketErrorException();

	setCreatedTime();
	std::cout << "Server started, listening on port " << port_ << "\n";

	int	opt = 1;
	setsockopt(server_socket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	int	bind_res = bind(server_socket_, (const sockaddr *)&socket_infos_, size);
	if (bind_res == -1)
		throw BindErrorException();

	if (listen(server_socket_, 20) == -1)
		throw ListenErrorException();

	std::signal(SIGINT, signal_handler);
	std::signal(SIGTERM, signal_handler);

	struct pollfd	new_pfd;
	new_pfd.fd = server_socket_;
	new_pfd.events = POLLIN;
	new_pfd.revents = 0;
	pollfds_.push_back(new_pfd);

	max_chan_id_ = 0;
}

MiniIRCd::MiniIRCd(const MiniIRCd &other) {
	*this = other;
}

const std::string	&MiniIRCd::getPassword(void) const {
	return server_password_;
}

std::set<std::string>	MiniIRCd::getNicknames(void) const {
	return nicknames_;
}

std::map<std::string, int>	MiniIRCd::getNickMap(void) const {
	return nick_map_;
}

std::map<int, User *>	MiniIRCd::getUsers(void) const {
	return users_;
}

std::vector<Channel *>	MiniIRCd::getChannels(void) const {
	return channels_;
}

User	*MiniIRCd::getUserByNickname(const std::string &nickname) {
	std::map<int, User *>::iterator it;
	for (it = users_.begin(); it != users_.end(); it++) {
		if (it->second->getNickname() == nickname)
			return it->second;
	}
	return NULL;
}

User	*MiniIRCd::getUserByFd(int fd) {
	std::map<int, User *>	users = getUsers();
	std::map<int, User *>::iterator	it;

	it = users.find(fd);
	if (it == users.end())
		return NULL;
	return it->second;
}

Channel	*MiniIRCd::getChannelById(int id) {
	std::vector<Channel *>::iterator	it;
	for (it = channels_.begin(); it != channels_.end(); it++) {
		if ((*it)->getId() == static_cast<unsigned int>(id))
			return *it;
	}
	return NULL;
}

Channel	*MiniIRCd::getChannelByName(std::string name) {
	std::vector<Channel *>::iterator	it;
	for (it = channels_.begin(); it != channels_.end(); it++) {
		if ((*it)->getName() == name)
			return *it;
	}
	return NULL;
}

std::string	MiniIRCd::getOperPassword(void) const {
	return oper_password_;
}

std::string	MiniIRCd::getCreationTime(void) const {
	return created_time_;
}

bool	MiniIRCd::isOperator(User *user) const {
	if (operators_.find(user->getFd()) != operators_.end())
		return true;
	return false;
}

void	MiniIRCd::addOperator(User *user) {
	operators_.insert(user->getFd());
}

void	MiniIRCd::addNickname(std::string nickname, int fd) {
	nicknames_.insert(nickname);
	nick_map_.insert(std::make_pair(nickname, fd));
}

bool	MiniIRCd::addChannel(std::string channelName, User *creator, std::string password) {
	std::vector<Channel *>::iterator	it;
	if (getChannelByName(channelName) != NULL)
		return false;
	max_chan_id_++;
	Channel	*new_chan = new Channel(max_chan_id_, channelName);
	if (new_chan == NULL)
		return false;
	new_chan->addOperator(creator);
	new_chan->addMember(creator);
	new_chan->setPassword(password);
	channels_.push_back(new_chan);
	return true;
}

void	MiniIRCd::monitorWriteEvent(int fd, bool enable) {
	for (size_t i = 0; i < this->pollfds_.size(); i++) {
		if (this->pollfds_[i].fd == fd) {
			if (enable)
				this->pollfds_[i].events |= POLLOUT;
			else
				this->pollfds_[i].events &= ~POLLOUT;
			return;
		}
	}
}

void	MiniIRCd::deleteChannel(Channel *channel) {
	std::vector<Channel *>::iterator	it = std::find(channels_.begin(), channels_.end(), channel);
	if (it != channels_.end()) {
		channels_.erase(it);
		delete channel;
	}
}

void	MiniIRCd::newUser(void) {
	int	accept_fd = accept(server_socket_, NULL, NULL);
	if (accept_fd== -1)
		throw AcceptErrorException();

	struct pollfd	new_pfd;
	new_pfd.fd = accept_fd;
	new_pfd.events = POLLIN;
	new_pfd.revents = 0;
	pollfds_.push_back(new_pfd);

	users_.insert((std::make_pair(accept_fd, new User(accept_fd))));
	std::cout << "New connection on 127.0.0.1\n";
}

void	MiniIRCd::disconnectUser(int fd) {
	User	*user = users_[fd];
	if (user == NULL)
		return;

	std::string reason = "Client Quit";
	std::string	quitMsg = ":" + user->getHostMask() + " QUIT :" + reason;

	user->bufferMessage(this, quitMsg);

	std::list<unsigned int> joined_chans = user->getJoinedChannels();
	for (std::list<unsigned int>::iterator it = joined_chans.begin(); it != joined_chans.end(); it++) {
		unsigned int chan_id = *it;
		Channel *channel = getChannelById(chan_id);

		if (channel) {
			channel->broadcast(this, user, quitMsg);

			channel->removeMember(user);
			if (channel->isOperator(user))
				channel->removeOperator(user);

			if (channel->getMembers().empty() && channel->getOperators().empty()) {
				std::cout << "Channel " << channel->getName() << " destroyed\n";
				deleteChannel(channel);
			}
		}
	}

	if (operators_.find(fd) != operators_.end())
		operators_.erase(fd);

	user->bufferMessage(this, "ERROR :Closing Link: (Remote host closed connection)");
	user->sendMessages(this);

	for (std::vector<struct pollfd>::iterator it = pollfds_.begin(); it != pollfds_.end(); it++) {
		if (it->fd == fd) {
			pollfds_.erase(it);
			break;
		}
	}

	std::string	nickname = user->getNickname();

	close(fd); 
	nick_map_.erase(nickname);
	delete user;
	users_.erase(fd);

	if (nickname.empty()) {
		std::cout << "Client [" << fd << "] disconnected\n";
	} else
		std::cout << nickname << " disconnected\n";
}

bool	MiniIRCd::readUser(int fd) {
	char	buf[1024];
	int		bytes_read = 0;
	std::string msg;

	msg.reserve(1024);

	while (msg.find("\r\n") == std::string::npos) {
		bytes_read = recv(fd, buf, sizeof(buf), 0);
		if (bytes_read <= 0)
			break;

		msg.append(buf, bytes_read);
	}

	if (bytes_read <= 0) {
		disconnectUser(fd);
		return false;
	}

	std::vector<std::string>	lines = split(msg, '\n');

	if (users_[fd]->isAuth()) {
		std::cout << users_[fd]->getNickname() << ": " << msg << "\n";
	} else
		std::cout << "[" << fd << "]: " << msg << "\n";

	for (std::vector<std::string>::iterator it = lines.begin(); it != lines.end(); it++) {
		if (!handle_command(fd, *it))
			break;
	}
	return true;
}

void	MiniIRCd::setCreatedTime(void) {
	time_t	now = time(0);
	std::string	timestr = ctime(&now);

	if (!timestr.empty() && timestr[timestr.size() - 1] == '\n')
		timestr.erase(timestr.size() - 1);

	created_time_ = timestr;
}

void MiniIRCd::run() {
	while (!shutdown) {
		int	ret = poll(pollfds_.data(), pollfds_.size(), -1);
		if (ret == -1 && !shutdown)
			throw PollErrorException();

		for (size_t i = pollfds_.size(); !shutdown && i > 0; i--) {
			size_t	index = i - 1;
			if (pollfds_[index].revents & (POLLHUP | POLLERR | POLLNVAL)) {
				if (pollfds_[index].fd != server_socket_)
					disconnectUser(pollfds_[index].fd);
				continue;
			}

			if (pollfds_[index].revents & POLLIN) {
				if (pollfds_[index].fd == server_socket_)
					newUser();
				else if (!readUser(pollfds_[index].fd))
					continue;
			}

			if (index >= pollfds_.size())
				continue;

			if (pollfds_[index].revents & POLLOUT) {
				User	*u = getUserByFd(pollfds_[index].fd);
				if (u)
					u->sendMessages(this);
			}
		}
	}
}

bool	MiniIRCd::handle_command(int fd, std::string msg) {
	IRCMessage	cmd = parseLine(msg);
	if (cmd.command == "PING") {
		return (Command::handle_ping(this, users_[fd], cmd));
	} else if (cmd.command == "CAP") {
		Command::handle_cap(this, users_[fd], cmd);
	} else if (cmd.command == "PASS") {
		if (!Command::handle_pass(this, users_[fd], cmd))
			return false;
	} else if (cmd.command == "NICK") {
		// Test in case of wrong PSWD -> the user has quit
		// but IRSSI tries to register with /nick and /user
		// Also, the client retries several /nick commands
		// even after registration, so :

		// this->usr_it_ = this->users_.find(fd);
		// if (this->usr_it_ != this->users_.end()
		// 	&& !this->usr_it_->second.registered)
		if (!Command::handle_nick(this, users_[fd], cmd))
			return false;
		// else
		//  	break ;
	} else if (cmd.command == "USER") {
		// Test in case of wrong PSWD -> the user has quit
		// but IRSSI tries to register with /nick and /user anyway,
		// so those verifications help 

		// this->usr_it_ = this->users_.find(fd);
		// if (this->usr_it_ == this->users_.end()
		// 	&& !this->usr_it_->second.registered)
		if (!Command::handle_user(this, users_[fd], cmd))
			return false;
		// else
		//  	break;
	} else if (cmd.command == "OPER") {
		return (Command::handle_oper(this, users_[fd], cmd));
	} else if (cmd.command == "JOIN") {
		// /!\ Join should handle several channels with eventual pswds
		// example : JOIN #channel,#channel2 pswd,pswd2(or nothing as pswd)
		// https://modern.ircdocs.horse/#join-message 
		// How to handle it inside IRCMessage?
		return (Command::handle_join(this, users_[fd], cmd));
	} else if (cmd.command == "PART") {
		return (Command::handle_part(this, users_[fd], cmd));
	} else if (cmd.command == "WHO") {
		return (Command::handle_who(this, users_[fd], cmd));
	} else if (cmd.command == "WHOIS") {
		return (Command::handle_whois(this, users_[fd], cmd));
	} else if (cmd.command == "PRIVMSG") {
		return (Command::handle_privmsg(this, users_[fd], cmd));
	} else if (cmd.command == "MODE") {
		// MODE can also be called on users 
		// we should ignore it.
		// ex : "MODE dan +i" = Setting the "invisible" user mode on dan.

		// in handle_mode() params :
		// I am using an instance of User instead of just his fd (fd).
		// Beacause I will need client's fd to send him replies from the server(sendLine),
		// and in each Channel, users are stored by their names : the Channel
		// will need to print their names and send to other users, know who is invited...
		return (Command::handle_mode(this, users_[fd], cmd));
	} else if (cmd.command == "TOPIC") {
		return (Command::handle_topic(this, users_[fd], cmd));
	} else if (cmd.command == "INVITE") {
		return (Command::handle_invite(this, users_[fd], cmd));
	} else if (cmd.command == "KICK") {
		return (Command::handle_kick(this, users_[fd], cmd));
	} else if (cmd.command == "QUIT") {
		Command::handle_quit(this, users_[fd], cmd);
		return false;
	} else if (cmd.command == "KILL") {
		Command::handle_kill(this, users_[fd], cmd);
		return true;
	} else
	ERR_NOCMD(this, users_[fd], cmd.command);
	return true;
}

MiniIRCd::~MiniIRCd() {
	for (size_t i = 0; i < pollfds_.size(); i++) {
		close(pollfds_[i].fd);
	}
	for (std::map<int, User *>::iterator it = users_.begin(); it != users_.end(); it++)
		delete it->second;
	for (std::vector<Channel *>::iterator it = channels_.begin(); it != channels_.end(); it++)
		delete *it;
}

const char	*SocketErrorException::what(void) const throw() { return "Error: socket creation failed"; }
const char	*BindErrorException::what(void) const throw() { return "Error: bind failed"; }
const char	*ListenErrorException::what(void) const throw() { return "Error: listen failed"; }
const char	*AcceptErrorException::what(void) const throw() { return "Error: accept failed"; }
const char	*PollErrorException::what(void) const throw() { return "Error: poll failed"; }
