CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
TARGET := build/grade_manager
SOURCES := main.cpp AppData.cpp AccountAdmin.cpp AuthService.cpp UserRepository.cpp \
           StudentRepository.cpp ClassInfo.cpp GradeRepository.cpp GradeImporter.cpp \
           GradeMenus.cpp Ranking.cpp Distribution.cpp ClassStats.cpp PersonalGradeExport.cpp \
           ReportExporter.cpp OperationLog.cpp AdminTools.cpp AdminData.cpp BackupService.cpp \
           LogService.cpp PasswordHasher.cpp InputValidation.cpp Common.cpp
HEADERS := $(wildcard *.h)
ifeq ($(shell uname -s),Linux)
LDLIBS += -lcrypto
endif

.PHONY: all
all: $(TARGET) build/score_distribution.html

$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

build/score_distribution.html: score_distribution.html
	mkdir -p build
	cp $< $@

# 独立的 macOS 窗口程序，图形部分用系统自带的 AppKit。
DESKTOP_APP := build/CampusGradeManager.app
DESKTOP := $(DESKTOP_APP)/Contents/MacOS/CampusGradeManager
DESKTOP_SOURCES := desktop/ManageMent_gui.mm AppData.cpp AuthService.cpp UserRepository.cpp \
                   StudentRepository.cpp ClassInfo.cpp AdminData.cpp OperationLog.cpp \
                   LogService.cpp PasswordHasher.cpp InputValidation.cpp Common.cpp GradeRepository.cpp

.PHONY: desktop
desktop: $(DESKTOP) $(DESKTOP_APP)/Contents/Info.plist $(DESKTOP_APP)/Contents/Resources/bk.jpg

$(DESKTOP): $(DESKTOP_SOURCES) $(HEADERS)
	mkdir -p "$(@D)"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -fobjc-arc -I. $(DESKTOP_SOURCES) \
	    -framework AppKit $(LDFLAGS) -o "$@"

$(DESKTOP_APP)/Contents/Info.plist: desktop/Info.plist
	mkdir -p "$(@D)"
	cp "$<" "$@"

$(DESKTOP_APP)/Contents/Resources/bk.jpg: desktop/images/bk.jpg
	mkdir -p "$(@D)"
	cp "$<" "$@"
