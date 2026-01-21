/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Utils.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/15 14:00:06 by rbaticle          #+#    #+#             */
/*   Updated: 2026/01/15 14:07:43 by rbaticle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Utils.hpp"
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
