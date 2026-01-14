# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: jayzatov <jayzatov@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/08/04 09:45:40 by dgerhard          #+#    #+#              #
#    Updated: 2026/01/14 14:11:38 by jayzatov         ###   ########.fr        #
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
	  User.cpp

OBJS_DIR = .objs/
OBJ = $(SRC:.cpp=.o)
OBJS = $(addprefix $(OBJS_DIR), $(OBJ))

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)
	@echo "\n\033[96mThe MiniIRC server is available for use :D\n"

$(OBJS_DIR)%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ -c $<

fsan:
	$(CC) $(CFLAGS) -g3 -fsanitize=address $(SRC) -o $(NAME)

debug:
	$(CC) $(CFLAGS) -g3 $(SRC) -o $(NAME)

clean:
	$(RM) $(OBJS_DIR)

fclean: clean
	$(RM) $(NAME)

re: fclean
	@make all --no-print-directory

test: all
	./$(NAME)

.PHONY: clean fclean re test all
