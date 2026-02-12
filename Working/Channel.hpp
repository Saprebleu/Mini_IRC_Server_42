/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 15:30:19 by rbaticle          #+#    #+#             */
/*   Updated: 2026/02/12 21:13:20 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "User.hpp"
#include <list>
#include <string>
#include <vector>

class Channel {
public:
	Channel(void);
	Channel(unsigned int id, std::string name);

	bool				isInviteMode(void) const;
	bool				isTopicMode(void) const;
	unsigned int		getId(void) const;
	int					getUserLimit(void) const;
	std::vector<User *>	getOperators(void) const;
	std::list<User *>	getMembers(void) const;
	std::string			getTopic(void) const;
	std::string			getTopicTime(void) const;
	std::string			getTopicCreator(void) const;
	std::string			getName(void) const;
	std::string			getPassword(void) const;
	std::string			getCreationTime(void) const;
	std::string			getNames(void);

	void				setInviteMode(bool invite_mode);
	void				setTopicMode(bool t_mode);
	void				setId(int id);
	void				setName(std::string name);
	void				setPassword(std::string password);
	void				addOperator(User *op);
	void				removeOperator(User *op);
	bool				addMember(User *user);
	void				removeMember(User *user);
	void				addInvited(User *user);
	void				removeInvited(User *user);
	void				setUserLimit(int limit);
	void				setTopic(std::string topic, const std::string& creator);

	bool				isMember(User *user);
	bool				isOperator(User *user);
	bool				isInvited(User *user);
	bool				broadcast(MiniIRCd *server, User *sender, std::string message);
	bool				disconnectUser(MiniIRCd *server, User *user, std::string reason);
	User				*findMember(std::string user_nickname);

	~Channel(void);

private:
	bool				invite_mode_; // i mode
	bool				t_mode_; // Topic modification restricted
	unsigned int		user_limit_; // l mode
	int					id_;
	std::string			topic_;
	std::string			topic_time_;
	std::string			topic_creator_;
	std::string			name_;
	std::string			password_;
	std::string			creation_time_;
	std::list<User *>	members_;
	std::vector<User *>	operators_;
	std::vector<User *>	invited_;

};

