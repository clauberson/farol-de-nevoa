CXX ?= c++
PKG_CONFIG ?= pkg-config
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags glfw3 gl alsa)
CXXFLAGS ?= -O2
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic
LDLIBS += $(shell $(PKG_CONFIG) --libs glfw3 gl alsa)

.PHONY: all clean
all: farol

farol: src/main.cpp src/game.cpp src/render.cpp src/game.hpp src/render.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -o $@ src/main.cpp src/game.cpp src/render.cpp $(LDLIBS)

clean:
	rm -f farol
