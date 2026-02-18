# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/08/04 09:45:40 by dgerhard          #+#    #+#              #
#    Updated: 2026/02/18 13:09:57 by rbaticle         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = ircserv
RM = rm -rf
CC = clang++
CFLAGS = -std=c++98 -Wall -Wextra -Werror 

SRC = main.cpp \
	  MiniIRCd.cpp \
	  IRCParser.cpp \
	  Channel.cpp \
	  Command.cpp \
	  User.cpp \
	  Utils.cpp

HEADERS = MiniIRCd.hpp \
		  IRCParser.hpp \
		  Channel.hpp \
		  Command.hpp \
		  User.hpp \
		  Utils.hpp

BONUS_DIR = Bot/
BONUS_NAME = $(addprefix $(BONUS_DIR), bot)

OBJS_DIR = .objs/
OBJ = $(SRC:.cpp=.o)
OBJS = $(addprefix $(OBJS_DIR), $(OBJ))

BONUS_SRC = IRCGPT.cpp
BONUS_SRCS = $(addprefix $(BONUS_DIR), $(BONUS_SRC))
BONUS_HEADER = IRCGPT.hpp
BONUS_HEADERS = $(addprefix $(BONUS_DIR), $(BONUS_HEADER))

BONUS_OBJ = $(BONUS_SRCS:.cpp=.o)
BONUS_OBJS =  $(addprefix $(OBJS_DIR), $(BONUS_OBJ))

all: $(NAME)

$(NAME): $(OBJS) $(BONUS_OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)
	@echo "\n\033[96mThe MiniIRC server is available for use :D\n\033[0m"
	$(CC) $(CFLAGS) $(BONUS_OBJS) -o $(BONUS_NAME)
	@echo "\n\033[96mThe IRC bot is available for use :D\n"

$(OBJS_DIR)%.o: %.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ -c $<

fsan:
	$(CC) $(CFLAGS) -g3 -fsanitize=address $(SRC) -o $(NAME)
	$(CC) $(CFLAGS) -g3 -fsanitize=address $(BONUS_SRCS) -o $(BONUS_NAME)

debug:
	$(CC) $(CFLAGS) -g3 $(SRC) -o $(NAME)
	$(CC) $(CFLAGS) -g3 $(BONUS_SRCS) -o $(BONUS_NAME)

xanalyzer:
	$(CC) $(CFLAGS) -g3 --analyze -Xanalyzer -analyzer-output=text $(SRC) -o $(NAME)
	$(CC) $(CFLAGS) -g3 --analyze -Xanalyzer -analyzer-output=text $(BONUS_SRCS) -o $(BONUS_NAME)

clean:
	$(RM) $(OBJS_DIR)

fclean: clean
	$(RM) $(NAME)
	$(RM) $(BONUS_NAME)

re: fclean
	@make all --no-print-directory

.PHONY: clean fclean re all
