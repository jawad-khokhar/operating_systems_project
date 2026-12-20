CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -O2 -pthread -Iinclude
TARGET := http_server
SRCS := src/main.cpp src/thread_pool.cpp src/http_parser.cpp src/server.cpp src/http_handler.cpp
OBJS := $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
