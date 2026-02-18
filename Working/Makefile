# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/08/04 09:45:40 by dgerhard          #+#    #+#              #
#    Updated: 2026/02/12 20:57:25 by jayzatov         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = ircserv
RM = rm -rf
CC = clang++
CFLAGS = -g -std=c++98 -Wall -Wextra -Werror 
# --analyze -Xanalyzer -analyzer-output=text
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

OBJS_DIR = .objs/
OBJ = $(SRC:.cpp=.o)
OBJS = $(addprefix $(OBJS_DIR), $(OBJ))

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)
	@echo "\n\033[96mThe MiniIRC server is available for use :D\n"

$(OBJS_DIR)%.o: %.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ -c $<

fsan:dress $(SRC) -o $(NAME)

debug:
	$(CC) $(CFLAGS) -g3 $(SRC) -o $(NAME)

	$(CC) $(CFLAGS) -g3 -fsanitize=ad
clean:
	$(RM) $(OBJS_DIR)

fclean: clean
	$(RM) $(NAME)

re: fclean
	@make all --no-print-directory

test: all
	./$(NAME)

.PHONY: clean fclean re test all
