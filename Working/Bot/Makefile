# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: rbaticle <rbaticle@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/02/09 12:35:48 by rbaticle          #+#    #+#              #
#    Updated: 2026/02/12 21:39:58 by rbaticle         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = bot
RM = rm -rf
CC = c++
CFLAGS = -g -std=c++98 -Wall -Wextra -Werror 
# --analyze -Xanalyzer -analyzer-output=text
SRC = IRCGPT.cpp
OBJS_DIR = .objs/
OBJ = $(SRC:.cpp=.o)
OBJS = $(addprefix $(OBJS_DIR), $(OBJ))

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(OBJS_DIR)%.o: %.cpp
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

.PHONY: clean fclean re all
