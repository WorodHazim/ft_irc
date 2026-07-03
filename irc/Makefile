# For now this builds the parser test binary. When the socket/poll layer lands,
# rename NAME to `ircserv`, swap main_test.cpp for your real main.cpp, and add
# the rest of your sources to SRCS.

NAME     = parser_test

CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

SRCS     = Parser.cpp main_test.cpp
OBJS     = $(SRCS:.cpp=.o)
DEPS     = Message.hpp Parser.hpp

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJS)

%.o: %.cpp $(DEPS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
