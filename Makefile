CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

# 源码按角色菜单和业务分组。
SOURCE_DIRS := console accounts students grades admin common
INCLUDES := $(addprefix -I,$(SOURCE_DIRS))
SOURCES := main.cpp $(foreach dir,$(SOURCE_DIRS),$(wildcard $(dir)/*.cpp))
HEADERS := $(foreach dir,$(SOURCE_DIRS),$(wildcard $(dir)/*.h))
TARGET := build/grade_manager

ifeq ($(shell uname -s),Linux)
LDLIBS += -lcrypto
endif

.PHONY: all
all: $(TARGET) build/score_distribution.html

$(TARGET): $(SOURCES) $(HEADERS) Makefile
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -std=c++17 $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

build/score_distribution.html: score_distribution.html
	mkdir -p build
	cp $< $@
