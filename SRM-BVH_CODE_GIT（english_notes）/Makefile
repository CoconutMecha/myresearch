# Usage: make (build executable), make clean (remove build artifacts).

CXX = g++

CXXFLAGS	:= -std=c++17 -Wall -Wextra -g

LFLAGS =

OUTPUT	:= output

SRC		:= src

INCLUDE	:= include

LIB		:= lib

TINYOBJ_DIR := include/tinyobjloader

ifeq ($(OS),Windows_NT)
MAIN	:= main.exe
# Search both project sources and tinyobjloader on Windows.
SOURCEDIRS	:= $(SRC) $(TINYOBJ_DIR)
INCLUDEDIRS	:= $(INCLUDE)
LIBDIRS		:= $(LIB)
FIXPATH = $(subst /,\,$1)
# Include subdirectories in Windows cleanup (/s).
RM			:= del /q /f /s
MD	:= mkdir
else
MAIN	:= main
# Search both source trees recursively on Unix-like platforms.
SOURCEDIRS	:= $(shell find $(SRC) $(TINYOBJ_DIR) -type d)
INCLUDEDIRS	:= $(shell find $(INCLUDE) -type d)
LIBDIRS		:= $(shell find $(LIB) -type d)
FIXPATH = $1
RM = rm -f
MD	:= mkdir -p
endif

INCLUDES	:= $(patsubst %,-I%, $(INCLUDEDIRS:%/=%))

LIBS		:= $(patsubst %,-L%, $(LIBDIRS:%/=%))

# Discover both .cpp and .cc sources to include tinyobjloader.
SOURCES		:= $(wildcard $(patsubst %,%/*.cpp, $(SOURCEDIRS)) $(wildcard $(patsubst %,%/*.cc, $(SOURCEDIRS))))

OBJECTS		:= $(SOURCES:.cpp=.o)
# Map the remaining .cc source paths to .o targets.
OBJECTS		:= $(OBJECTS:.cc=.o)

DEPS		:= $(OBJECTS:.o=.d)


OUTPUTMAIN	:= $(call FIXPATH,$(OUTPUT)/$(MAIN))

all: $(OUTPUT) $(MAIN)
	@echo Executing 'all' complete!

$(OUTPUT):
	$(MD) $(OUTPUT)

$(MAIN): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $(OUTPUTMAIN) $(OBJECTS) $(LFLAGS) $(LIBS)

-include $(DEPS)

# Compile .cpp sources to object files with -MMD dependency generation.
.cpp.o:
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -MMD $<  -o $@

# Apply the same compilation rule to .cc sources.
.cc.o:
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -MMD $<  -o $@

.PHONY: clean
clean:
	$(RM) $(call FIXPATH,$(OUTPUTMAIN))
	$(RM) $(call FIXPATH,$(OBJECTS))
	$(RM) $(call FIXPATH,$(DEPS))
	@echo Cleanup complete!

run: all
	$(call FIXPATH,$(OUTPUTMAIN))
	@echo Executing 'run: all' complete!