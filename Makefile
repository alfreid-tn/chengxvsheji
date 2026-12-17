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
