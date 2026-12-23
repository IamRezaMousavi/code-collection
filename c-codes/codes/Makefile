CC := gcc
CXX := g++
CFLAGS   := -O2 -Wall -Wall -Wextra -pedantic
CXXFLAGS := $(CFLAGS) -std=c++20

all: server weather db

db: db.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(shell pkg-config libmariadb --cflags --libs)

server: server.c
ifeq ($(OS), Windows_NT)
	$(CXX) $(CXXFLAGS) $< -o $@ -lws2_32
else
	$(CXX) $(CXXFLAGS) $< -o $@
endif

weather: weather.c
	$(CC) $(CFLAGS) $< -o $@ $(shell pkg-config --cflags --libs libcurl libcjson)

clean:
	rm -rf server weather db
