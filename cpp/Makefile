CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Werror
TARGET   := npuzzle

SRCS := \
	main.cpp \
	astar.cpp \
	generate_snail_goal.cpp \
	linear_conflict.cpp \
	manhattan_distance.cpp \
	open_set.cpp \
	basic_heuristic.cpp \
	input_parser.cpp \
	misplaced_tiles.cpp \
	registry.cpp

OBJS := $(SRCS:.cpp=.o)

.PHONY: all run clean fclean re

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(ARGS)

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(TARGET)

re: fclean all