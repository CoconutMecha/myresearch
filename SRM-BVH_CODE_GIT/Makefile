# #
# # 'make'        build executable file 'main'
# # 'make clean'  removes all .o and executable files
# #

# # define the Cpp compiler to use
# CXX = g++

# # define any compile-time flags
# CXXFLAGS	:= -std=c++17 -Wall -Wextra -g

# # define library paths in addition to /usr/lib
# #   if I wanted to include libraries not in /usr/lib I'd specify
# #   their path using -Lpath, something like:
# LFLAGS =

# # define output directory
# OUTPUT	:= output

# # define source directory
# SRC		:= src

# # define include directory
# INCLUDE	:= include

# # define lib directory
# LIB		:= lib

# ifeq ($(OS),Windows_NT)
# MAIN	:= main.exe
# SOURCEDIRS	:= $(SRC)
# INCLUDEDIRS	:= $(INCLUDE)
# LIBDIRS		:= $(LIB)
# FIXPATH = $(subst /,\,$1)
# RM			:= del /q /f
# MD	:= mkdir
# else
# MAIN	:= main
# SOURCEDIRS	:= $(shell find $(SRC) -type d)
# INCLUDEDIRS	:= $(shell find $(INCLUDE) -type d)
# LIBDIRS		:= $(shell find $(LIB) -type d)
# FIXPATH = $1
# RM = rm -f
# MD	:= mkdir -p
# endif

# # define any directories containing header files other than /usr/include
# INCLUDES	:= $(patsubst %,-I%, $(INCLUDEDIRS:%/=%))

# # define the C libs
# LIBS		:= $(patsubst %,-L%, $(LIBDIRS:%/=%))

# # define the C source files
# SOURCES		:= $(wildcard $(patsubst %,%/*.cpp, $(SOURCEDIRS)))

# # define the C object files
# OBJECTS		:= $(SOURCES:.cpp=.o)

# # define the dependency output files
# DEPS		:= $(OBJECTS:.o=.d)

# #
# # The following part of the makefile is generic; it can be used to
# # build any executable just by changing the definitions above and by
# # deleting dependencies appended to the file from 'make depend'
# #

# OUTPUTMAIN	:= $(call FIXPATH,$(OUTPUT)/$(MAIN))

# all: $(OUTPUT) $(MAIN)
# 	@echo Executing 'all' complete!

# $(OUTPUT):
# 	$(MD) $(OUTPUT)

# $(MAIN): $(OBJECTS)
# 	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $(OUTPUTMAIN) $(OBJECTS) $(LFLAGS) $(LIBS)

# # include all .d files
# -include $(DEPS)

# # this is a suffix replacement rule for building .o's and .d's from .c's
# # it uses automatic variables $<: the name of the prerequisite of
# # the rule(a .c file) and $@: the name of the target of the rule (a .o file)
# # -MMD generates dependency output files same name as the .o file
# # (see the gnu make manual section about automatic variables)
# .cpp.o:
# 	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -MMD $<  -o $@

# .PHONY: clean
# clean:
# 	$(RM) $(OUTPUTMAIN)
# 	$(RM) $(call FIXPATH,$(OBJECTS))
# 	$(RM) $(call FIXPATH,$(DEPS))
# 	@echo Cleanup complete!

# run: all
# 	./$(OUTPUTMAIN)
# 	@echo Executing 'run: all' complete!

#
# 'make'        build executable file 'main'
# 'make clean'  removes all .o and executable files
#

# define the Cpp compiler to use
CXX = g++

# define any compile-time flags
CXXFLAGS	:= -std=c++17 -Wall -Wextra -g

# define library paths in addition to /usr/lib
LFLAGS =

# define output directory
OUTPUT	:= output

# define source directory
SRC		:= src

# define include directory
INCLUDE	:= include

# define lib directory
LIB		:= lib

# 【新增】tinyobjloader的源文件/头文件目录（必须和你的实际路径一致）
TINYOBJ_DIR := include/tinyobjloader

ifeq ($(OS),Windows_NT)
MAIN	:= main.exe
# 【修改】加入tinyobj的源文件目录，让Makefile扫描该目录的源文件
SOURCEDIRS	:= $(SRC) $(TINYOBJ_DIR)
INCLUDEDIRS	:= $(INCLUDE)
LIBDIRS		:= $(LIB)
FIXPATH = $(subst /,\,$1)
# 【修改】Windows下del命令加/s，适配子目录的.o/.d文件删除
RM			:= del /q /f /s
MD	:= mkdir
else
MAIN	:= main
# 【修改】Linux/Mac下也加入tinyobj目录，保持跨平台
SOURCEDIRS	:= $(shell find $(SRC) $(TINYOBJ_DIR) -type d)
INCLUDEDIRS	:= $(shell find $(INCLUDE) -type d)
LIBDIRS		:= $(shell find $(LIB) -type d)
FIXPATH = $1
RM = rm -f
MD	:= mkdir -p
endif

# define any directories containing header files other than /usr/include
INCLUDES	:= $(patsubst %,-I%, $(INCLUDEDIRS:%/=%))

# define the C libs
LIBS		:= $(patsubst %,-L%, $(LIBDIRS:%/=%))

# 【修改】扫描.cpp AND .cc两种后缀的源文件，兼容tinyobj的.cc
SOURCES		:= $(wildcard $(patsubst %,%/*.cpp, $(SOURCEDIRS)) $(wildcard $(patsubst %,%/*.cc, $(SOURCEDIRS))))

# define the C object files
OBJECTS		:= $(SOURCES:.cpp=.o)
# 【新增】把.cc后缀的源文件映射为.o目标文件
OBJECTS		:= $(OBJECTS:.cc=.o)

# define the dependency output files
DEPS		:= $(OBJECTS:.o=.d)

#
# The following part of the makefile is generic; it can be used to
# build any executable just by changing the definitions above and by
# deleting dependencies appended to the file from 'make depend'
#

OUTPUTMAIN	:= $(call FIXPATH,$(OUTPUT)/$(MAIN))

all: $(OUTPUT) $(MAIN)
	@echo Executing 'all' complete!

$(OUTPUT):
	$(MD) $(OUTPUT)

$(MAIN): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $(OUTPUTMAIN) $(OBJECTS) $(LFLAGS) $(LIBS)

# include all .d files
-include $(DEPS)

# 原有规则：编译.cpp为.o
.cpp.o:
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -MMD $<  -o $@

# 【新增】规则：编译.cc为.o（和.cpp规则完全一致，适配tinyobj的.cc文件）
.cc.o:
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -MMD $<  -o $@

.PHONY: clean
clean:
	$(RM) $(call FIXPATH,$(OUTPUTMAIN))
	$(RM) $(call FIXPATH,$(OBJECTS))
	$(RM) $(call FIXPATH,$(DEPS))
	@echo Cleanup complete!

run: all
# 【修改】Windows下用反斜杠执行可执行文件，适配系统
	$(call FIXPATH,$(OUTPUTMAIN))
	@echo Executing 'run: all' complete!