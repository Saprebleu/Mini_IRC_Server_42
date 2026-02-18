/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   IRCGPT.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/02 12:45:05 by rbaticle          #+#    #+#             */
/*   Updated: 2026/02/18 13:21:39 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "IRCGPT.hpp"
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <string>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
#include <fcntl.h>
#include <stdio.h>
#include <csignal>

Bot::Bot(void) {
	add_rule("bonjour *", std::vector<std::string>(1, "Salut ! Comment ça va ?"));
	add_rule("bonjour", std::vector<std::string>(1, "Bonjour !"));

	add_rule("je suis *", std::vector<std::string>(1, "Pourquoi es-tu * ?"));

	add_rule("j'aime *", std::vector<std::string>(1, "C'est bien d'aimer *."));
	add_rule("je deteste *", std::vector<std::string>(1, "Pourquoi as-tu si mauvaise opinion de * ?"));

	add_rule("tu es *", std::vector<std::string>(1, "Pourquoi penses-tu que je suis * ?"));

	add_rule("merci", std::vector<std::string>(1, "De rien !"));

	add_rule("aide", std::vector<std::string>(1, "Je suis un bot IRC là pour t'aider. Dis-moi ce que tu as sur le cœur."));
	add_rule("help", std::vector<std::string>(1, "Je suis un bot IRC là pour t'aider. Dis-moi ce que tu as sur le cœur."));

	add_rule("irc", std::vector<std::string>(1, "IRC, c'est l'ancêtre de Discord, et c'est toujours le meilleur."));

	add_rule("oui", std::vector<std::string>(1, "Tu en es sûr ?"));
	add_rule("non", std::vector<std::string>(1, "Pourquoi pas ?"));

	add_rule("qui es tu", std::vector<std::string>(1, "Je suis IRCGPT, ton assistant IRC."));
	add_rule("qui es tu ?", std::vector<std::string>(1, "Je suis IRCGPT, ton assistant IRC."));
	add_rule("quel est ton nom", std::vector<std::string>(1, "Je m'appelle IRCGPT."));
	add_rule("comment tu t'appelles", std::vector<std::string>(1, "Je m'appelle IRCGPT."));

	default_answers_.push_back("Je ne suis pas sûr de comprendre. Peux-tu répéter ?");
	default_answers_.push_back("Continue, ça m'intéresse.");
	default_answers_.push_back("Dis-m'en plus.");
}

void	Bot::add_rule(const std::string &pattern, const std::vector<std::string> &responses) {
	Rule	r;
	r.pattern = to_lower(pattern);
	r.responses = responses;
	rules_.push_back(r);
}

std::string	Bot::get_response(const std::string &input) const {
	std::string	msg = to_lower(input);
	std::string	extracted = "";

	for (size_t i = 0; i < rules_.size(); ++i) {
		if (match_pattern(msg, rules_[i].pattern, extracted)) {
			std::string	response = rules_[i].responses[rand() % rules_[i].responses.size()];

			size_t	pos = response.find("*");
			if (pos != std::string::npos)
				response.replace(pos, 1, extracted);
			return response;
		}
	}

	return default_answers_[rand() % default_answers_.size()];
}

std::string	Bot::to_lower(const std::string &s) const {
	std::string	res = "";
	for (size_t i = 0; i < s.length(); ++i) {
		if (s[i] >= 'A' && s[i] <= 'Z')
			res += s[i] + 32;
		else
			res += s[i];
	}
	return res;
}

bool	Bot::match_pattern(const std::string &input, const std::string &pattern, std::string &extracted) const {
	size_t	wildcard_pos = pattern.find("*");

	if (wildcard_pos == std::string::npos)
		return (input == pattern);

	std::string	prefix = pattern.substr(0, wildcard_pos);
	std::string	suffix = pattern.substr(wildcard_pos + 1);

	if (input.length() < prefix.length() + suffix.length())
		return false;
	if (input.substr(0, prefix.length()) != prefix)
		return false;
	if (input.substr(input.length() - suffix.length()) != suffix)
		return false;

	extracted = input.substr(prefix.length(), input.length() - prefix.length() - suffix.length());
	return true;
}

Bot::~Bot(void) {}

volatile bool	IRCGPT::shutdown_ = false;

static void	signal_handler(int signum) {
	(void) signum;
	IRCGPT::shutdown_ = true;
}

IRCGPT::IRCGPT(const std::string &ip, int port, const std::string &password) : server_ip_(ip), port_(port), nickname_("IRCGPT"), password_(password) {
	std::signal(SIGINT, signal_handler);
	std::signal(SIGTERM, signal_handler);
	std::signal(SIGPIPE, SIG_IGN);

	chat_bot_ = Bot();
	init_socket();
}

void	IRCGPT::run(void) {
	connect_to_server();
	authenticate();

	char	buf[1024];
	std::string	buffer;

	std::cout << "Bot started. Waiting for private messages...\n";

	while (!shutdown_) {
		std::memset(buf, 0, sizeof(buf));
		int	bytes_read = recv(sock_, buf, sizeof(buf) - 1, 0);

		if (bytes_read < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				continue;

			std::cout << "Disconnected from server.\n";
			break;
		} else if (bytes_read == 0) {
			std::cout << "Disconnected from server.\n";
			break;
		}


		buffer.append(buf, bytes_read);

		size_t	pos = 0;
		std::string	delimiter = "\r\n";
		while ((pos = buffer.find(delimiter)) != std::string::npos) {
			std::string	line = buffer.substr(0, pos);
			buffer.erase(0, pos + delimiter.length());
			process_line(line);
		}
	}
}

void	IRCGPT::init_socket(void) {
	sock_ = socket(AF_INET, SOCK_STREAM, 0);
	if (sock_ < 0)
		throw SocketErrorException();

	struct timeval tv;
	tv.tv_sec = 1;
	tv.tv_usec = 0;
	setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
}

void	IRCGPT::connect_to_server(void) {
	struct sockaddr_in	server_addr;
	struct hostent	*server;

	server = gethostbyname(server_ip_.c_str());
	if (!server)
		throw ConnectionErrorException();

	std::memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(port_);
	std::memcpy(&server_addr.sin_addr.s_addr, server->h_addr, server->h_length);

	if (connect(sock_, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0)
		throw ConnectionErrorException();
}


void	IRCGPT::send_raw(const std::string &msg) {
	std::string	full_msg = msg + "\r\n";

	if (send(sock_, full_msg.c_str(), full_msg.length(), 0) < 0) {
		std::cerr << "Error: Connection lost or write failed.\n";
		shutdown_ = true;
		return;
	}
	std::cout << "[SENT] " << msg << "\n";
}

void	IRCGPT::authenticate(void) {
	send_raw("PASS " + password_);
	send_raw("NICK " + nickname_);
	send_raw("USER " + nickname_ + " 0 * :" + nickname_);
}

std::string	IRCGPT::ask_ai(const std::string &question) {
	return chat_bot_.get_response(question);
}

void	IRCGPT::process_line(const std::string &line) {
	std::cout << "[RCVD] " << line << "\n";

	if (line.find("PING") == 0) {
		std::string	pong_response = "PONG " + line.substr(5);
		send_raw(pong_response);
		return;
	}

	if (line.find("PRIVMSG") != std::string::npos) {
		size_t	nick_end = line.find("!");
		size_t	privmsg_pos = line.find(" PRIVMSG ");

		if (nick_end != std::string::npos && privmsg_pos != std::string::npos) {
			std::string	sender_nick = line.substr(1, nick_end - 1);
			size_t	target_start = privmsg_pos + 9;
			size_t	target_end = line.find(" ", target_start);
			size_t	msg_start = line.find(" :", target_start);

			if (target_end != std::string::npos && msg_start != std::string::npos) {
				std::string	target = line.substr(target_start, target_end - target_start);
				std::string	message = line.substr(msg_start + 2);

				if (target == nickname_) {
					std::cout << "Private message from " << sender_nick << ": " << message << "\n";
					std::string	answer = ask_ai(message);
					send_raw("PRIVMSG " + sender_nick + " :" + answer);
				}
			}
		}
	}
}

IRCGPT::~IRCGPT(void) {}

const char	*SocketErrorException::what() const throw() {
	return "Error: Socket creation failed";
}

const char	*ConnectionErrorException::what() const throw() {
	return "Error: Connection failed";
}

int	main(int argc, char **argv) {
	if (argc != 4) {
		std::cerr  << "Usage: " << argv[0] << " <server_ip> <port> <password>\n";
		return 1;
	}

	std::string	server_ip = argv[1];
	int	port = std::atoi(argv[2]);
	std::string	password = argv[3];

	try {
		IRCGPT	bot(server_ip, port, password);
		bot.run();
	} catch (std::exception &e) {
		std::cerr << e.what() << "\n";
		return 1;
	}
	return 0;
}
