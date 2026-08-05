NAME = ircserv

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98
CPPFLAGS = -Iinclude

SRC = \
	src/main.cpp \
	src/Server.cpp \
	src/Parser.cpp \
	src/Client.cpp \
	src/Channel.cpp \
	src/ServerState.cpp \
	src/ReplyBuilder.cpp \
	src/CommandRouter.cpp \
	src/commands/Registration.cpp \
	src/commands/JoinCommand.cpp \
	src/commands/PartCommand.cpp \
	src/commands/PrivmsgCommand.cpp \
	src/commands/NoticeCommand.cpp \
	src/commands/QuitCommand.cpp \
	src/commands/TopicCommand.cpp \
	src/commands/InviteCommand.cpp \
	src/commands/KickCommand.cpp \
	src/commands/ModeCommand.cpp

OBJ = $(SRC:.cpp=.o)
RM = rm -f

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJ)

fclean: clean
	$(RM) $(NAME)

re: fclean all

.PHONY: all clean fclean re
