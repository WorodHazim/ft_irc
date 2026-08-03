
NAME =  IRC

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98
INCLUDES = -Iinclude


SRCS     := src/CommandRouter.cpp \
       src/commands/Registration.cpp \
       src/commands/JoinCommand.cpp \
       src/commands/PrivmsgCommand.cpp \
       src/commands/TopicCommand.cpp \
       src/commands/InviteCommand.cpp \
       src/commands/KickCommand.cpp \
       src/commands/ModeCommand.cpp \
       src/commands/PartCommand.cpp \
       src/commands/QuitCommand.cpp \
       src/Channel.cpp \
       src/Client.cpp \
       src/ServerState.cpp \
       src/ReplyBuilder.cpp \
       src/Parser.cpp \
       tests/main.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re