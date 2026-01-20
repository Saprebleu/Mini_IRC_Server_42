/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   todo.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/25 14:16:15 by dgerhard          #+#    #+#             */
/*   Updated: 2026/01/20 11:35:28 by jayzatov         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

//TODO LIST

/*

2026 goals :

-> Add functionnalities

IRC commands:

=> Raphaël:

TODO: • PASS: forbid "" as valid password in main, it also accepts all
		words as passwords when IRSSI connects to the server.
TODO: • PING: set a timer that pings each user every ...seconds.
		If no PONG recieved, make the client QUIT by adding the reason
		as "Ping timeout: 120 seconds" (example) -> the reason is put in
		msg.trailing .
TODO: • WHOIS: is the actual version valid? Could you implement a better
		handle_whois() function?

=> Jeanne:

TODO: • USER: try to send a <realname with spaces> (ex "John Doe") -> should be valid.
TODO: • OPER: on success, the new operator should also recieve the 221 reply.
		On server name mismatch -> 464 error.
TODO: • JOIN: parsing for several channels with keys.
		 • channel name syntax : CHANNELLEN, (CHANTYPES?), RFC 2812 -> "channel names"
		 • key: syntax (no spaces, length ...), if the syntax is wrong 696 error is sent.
		 • limit: send 471 error when a channel is full.
		   (optionnal: CHANLIMIT variable defines the limit of users for a channel).
		 • send information about channel modes and creation time on new connection:
		   324, then 329.
TODO: • PART: parsing for several channels (as for JOIN).
TODO: • KICK: add a default message as reason for KICK.
		Is it possible to limit the number of users that are kicked at once
		-> TARGMAX?
TODO: • MODE:
		 • user mode: add 401, 501 error messages. And 221 on success.
		 • channel mode: add 472 error on unknown flag.
		   When MODE is asked without <modestring> : send
		   324 (actuel channel modes), then,
		   329 (<client> <channel> <creatiiontime>)
TODO: • PRIVMSG: add 404 and 412 errors.


Concerning the Server:

TODO: • in MiniIRCd.cpp, in run() and handle_use(): we can
		add each user's real IP address (instead of writing "localhost" automatically)
		=> Raphaël

NOTE: • find out, why IRSSI suddenly disconnects clients, then
		reconnects them, and sometimes renames them by adding "_",
		and often after that, their previous nickname is already taken by
		a "ghost" user
		=> Jeanne (DONE)


-> Code Architecture, better practice

NOTE: • use if/else to detect errors in main.cpp (instead of try/catch) 
		=> Raphaël (DONE)
NOTE: • in MiniIRCd.cpp , MiniIRCd::run() : put try/catch in the server loop
		to detect sudden changes (ex: a client is disconnecting)
		=> Raphaël (DONE)
NOTE: • in main.cpp, parseArgs() function : ports must be >= 1024 : [1-1023] are reserved
		=> Raphaël (DONE)
NOTE: • in MiniIRCd.cpp : all fcntl() function calls must follow the subject requirements
		=> Raphaël (DONE)
NOTE: • in MiniIRCd.cpp, for all sendLine() calls : use std::ostringstream instead of const strings
		=> Raphaël (DONE)
NOTE: • in MiniIRCd.cpp, in handle_ ...join(), ...mode(), ...quit(), ...kick() etc.
		we use a loop to send a msg to all group members when one of them
		made a change : we should make a common function for it -> more readable
		=> Raphaël (DONE)
TODO: • for homogeneity in MiniIRCd.* : in member functions, should we use "const int& fd"
		or "int fd"? -> in handle_quit(), using a reference caused a valgrind problem
		=> Jeanne
TODO: • should we verify all the lib C/C++ functions' returned values ?
		=> Jeanne   
NOTE: /?\ should we use a certain norm in all of our code, for homogeneity ?


-> Bonus Part  => Raphaël (and may be Jeanne)

    • Implement an IRC bot (what does it need to do? ...)
    • How to share files with IRC? (test on DALnet/liberachat first)

-> Tests in Python  => Jeanne



2025 :

Tasks from Subject File:
DONE - Executable requires port and password
DONE - Choose reference client (IRSSI)
DONE - Reference client connects without error
DONE - Communication is done with TCP/IP
DONE - Regular users
DONE - Can handle partial data input
DONE - Send/recv private messages
DONE - Message from client to channel appear in every client
DONE - Set nick
DONE - Can handle multiple clients without hanging
DONE - Set user
DONE - Join channel (ROOM)

DONE - Operators

DONE - Kick
DONE - Invite
DONE - Topic
DONE - Mode - i t k o l-

File transfer
A bot





1. Connect to a real IRC server (RFC 1459 or other) and test commands
with IRSSI on it /both ?

3.a. Create Basic_user + Operator classes with functions that
correspond to all the useful commands:
    - KICK
    - MODE
    - INVITE
    - TOPIC
    - JOIN
    ...     /Jeanne
3.b. Create a Channel class that has a container of users, and some booleans like :
    - is channel in +t mode?
    - is channel in +i mode? ...
    As well as :
    - users'list length
    - an std::string containing channel's topic
    ...
    /Jeanne

4.a. Inside the Server class, create a dynamic list of all users and channels /Dean?
4.b. the server must send parsing errors / unknown cmd errors to users
     or forward errors detected by channels to users /Dean? :))




//BONUS

//File transfer
1. How is it implemented? /Dean /


//Bot
1. What does the bot need to do? /Together




















*/
