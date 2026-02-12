/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   IRCGPT.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/02 12:38:53 by rbaticle          #+#    #+#             */
/*   Updated: 2026/02/12 21:46:25 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <exception>
#include <string>
#include <vector>

class Bot {
public:
	Bot(void);

	void		add_rule(const std::string &pattern, const std::vector<std::string> &responses);
	std::string	get_response(const std::string &input) const;

	~Bot(void);
private:
	std::string	to_lower(const std::string &s) const;
	bool		match_pattern(const std::string &input, const std::string &pattern, std::string &extracted) const;


	struct	Rule {
		std::string					pattern;
		std::vector<std::string>	responses;
	};

	std::vector<Rule>			rules_;
	std::vector<std::string>	default_answers_;
};

class IRCGPT {
public:
	static volatile bool	shutdown_;

	IRCGPT(const std::string &ip, int port, const std::string &password);

	void	run(void);

	~IRCGPT(void);
private:
	int			sock_;
	std::string	server_ip_;
	int			port_;
	std::string	nickname_;
	std::string	password_;
	Bot			chat_bot_;

	void		init_socket(void);
	void		connect_to_server(void);
	void		send_raw(const std::string &msg);
	void		authenticate(void);
	std::string	ask_ai(const std::string &question);
	void		process_line(const std::string &line);
};

class SocketErrorException : public std::exception {
public:
	virtual const char *what() const throw();
};

class ConnectionErrorException : public std::exception {
public:
	virtual const char *what() const throw();
};
