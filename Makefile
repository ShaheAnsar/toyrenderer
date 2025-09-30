TARGET=ogl.out


SRC=$(shell fd "\.(cpp)$$" src)
CSRC=$(shell fd "\.c$$" src)
OBJ=$(foreach i,$(SRC),$(i:src/%.cpp=obj/%.o)) $(CSRC:src/%.c=obj/%.o)

VSHADERS=$(shell fd "\.vert$$" ./shaders/)
FSHADERS=$(shell fd "\.frag$$" ./shaders/)
CSHADERS=$(shell fd "\.comp$$" ./shaders/)
SPIRV=$(foreach i,$(VSHADERS),$(i:%.vert=%_v.spv)) $(foreach i,$(FSHADERS),$(i:%.frag=%_f.spv)) $(foreach i,$(CSHADERS),$(i:%.comp=%_c.spv))

CXX?=g++
CC?=gcc
CFLAGS=-Wall -Wextra -O2 -pipe  -pedantic -ggdb -std=c18
CXXFLAGS=-std=c++2a -Wall -Wextra -O2 -pipe  -pedantic -ggdb -Wno-reorder
LDFLAGS=`pkg-config --libs glfw3`  -pthread -ldl -lyaml-cpp
INCLUDE=-I./include


.PHONY: all clean test shaders

all: $(OBJ) $(SPIRV)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(TARGET) $(LDFLAGS)

shaders: $(SPIRV)

obj/%.o: src/%.cpp
	-mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDE) -c -o $@ $<

obj/%.o: src/%.c
	-mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDE) -c -o $@ $<

shaders/%_v.spv: shaders/%.vert
	glslangValidator -G $< -o $@

shaders/%_f.spv: shaders/%.frag
	glslangValidator -G $< -o $@

shaders/%_c.spv: shaders/%.comp
	glslangValidator -G $< -o $@

clean:
	-rm $(TARGET)
	-rm $(OBJ)
	-rm $(SPIRV)

test:
	echo $(SRC) $(OBJ)
