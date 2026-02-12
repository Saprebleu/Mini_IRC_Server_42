/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   IRCParser.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 15:55:03 by dgerhard          #+#    #+#             */
/*   Updated: 2026/02/12 13:25:33 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <string>
#include <vector>

#define EOT 4  // -> ctrl+D

struct IRCMessage
{
	std::string prefix;
	std::string command;
	std::vector<std::string> params;
	std::string trailing;
};

/* Parse a single IRC protocol line (without CRLF).
   Returns an IRCMessage with parsed fields. */
IRCMessage	parseLine(const std::string& line);
void		command_without_ctrl_Ds(std::string& command_line);