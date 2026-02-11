/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:52:54 by dgerhard          #+#    #+#             */
/*   Updated: 2026/02/09 14:57:42 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "MiniIRCd.hpp"
#include <iostream>
#include <cstdlib>

int parseArgs(const std::string port, const std::string password)
{
	if (port.find_first_not_of("0123456789") != std::string::npos)
		return 1;

	int p = std::atoi(port.c_str());
	if (!(p >= 1024 && p <= 65535))
		return 2;

	for (size_t i = 0; i < password.size(); ++i) {
		unsigned char ch = static_cast<unsigned char>(password[i]);
		if (!((ch >= ' ' && ch <= 'Z') || (ch >= 'a' && ch <= '~')))
			return 3;
	}
	if (password.empty() || password.size() > 505)
		return 4;
	return 0;
}

int main(int argc, char** argv)
{
	std::string port = "";
	std::string password = "";

	if (argc != 3) {
		std::cerr << "Excpected input: <port> <password>\n";
		return 1;
	}

	int val = parseArgs(argv[1], argv[2]);
	if (val != 0) {
		// std::cout << "Error " << val << " :\n";
		switch (val) {
			case 1 :
				std::cerr << "Port must only be numbers\n";
				break;
			case 2 :
				std::cerr << "Port must be between 1024 and 65535\n";
				break;
			case 3 :
				std::cerr << "Password not composed of letters/numbers/symbols\n";
				break;
			case 4 :
				std::cerr << "Password too long (505 chars max), or empty\n";
				break;
			default :
				std::cerr << "Unknown error\n";
		}
		return 1;
	}

	port = argv[1];
	password = argv[2];
	try {
		MiniIRCd s(port, password);
		s.run();
	} catch (std::exception &e) {
		std::cout << e.what() << std::endl;
		return 1;
	}
	return 0;
}
