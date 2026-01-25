/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Utils.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/15 14:00:06 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/24 16:04:16 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Utils.hpp"
#include <cctype>
#include <sstream>

std::vector<std::string>	split(std::string str, char delim) {
	std::vector<std::string>	vec;
	std::stringstream			ss(str);
	std::string					line;

	while (std::getline(ss, line, delim)) {
		if (!line.empty() && line[line.size() - 1] == '\r') // To erase '\r' if it is present
			line.erase(line.size() - 1);
		vec.push_back(line);
	}
	return (vec);
}

std::string	toString(int n) {
	std::stringstream	os;
	os << n;
	return os.str();
}

bool	isValidChannelName(const std::string &name) {
	if (name.empty() || name.size() > 50)
		return false;
	if (name[0] != '#' && name[0] != '&')
		return false;
	for (size_t i = 1; i < name.size(); i++) {
		char	c = name[i];
		if (c == ' ' || c == 7 || c == ',')
			return false;
		if (std::iscntrl(c))
			return false;
	}
	return true;
}
