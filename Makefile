CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

# 源码按角色菜单和业务分组。桌面版与控制台一起使用这些业务文件。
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

# macOS 图形界面的单独入口。
DESKTOP_APP := build/CampusGradeManager.app
DESKTOP := $(DESKTOP_APP)/Contents/MacOS/CampusGradeManager
DESKTOP_SOURCES := desktop/ManageMent_gui.mm common/AppData.cpp accounts/AuthService.cpp \
                   accounts/UserRepository.cpp students/StudentRepository.cpp students/ClassInfo.cpp \
                   admin/AdminData.cpp admin/OperationLog.cpp admin/LogService.cpp accounts/PasswordHasher.cpp \
                   common/InputValidation.cpp common/Common.cpp grades/GradeRepository.cpp

.PHONY: desktop
desktop: $(DESKTOP) $(DESKTOP_APP)/Contents/Info.plist $(DESKTOP_APP)/Contents/Resources/bk.jpg

$(DESKTOP): $(DESKTOP_SOURCES) $(HEADERS) Makefile
	mkdir -p "$(@D)"
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -std=c++17 -fobjc-arc $(DESKTOP_SOURCES) \
	    -framework AppKit $(LDFLAGS) -o "$@"

$(DESKTOP_APP)/Contents/Info.plist: desktop/Info.plist
	mkdir -p "$(@D)"
	cp "$<" "$@"

$(DESKTOP_APP)/Contents/Resources/bk.jpg: desktop/images/bk.jpg
	mkdir -p "$(@D)"
	cp "$<" "$@"
