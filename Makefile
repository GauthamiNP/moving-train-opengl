CXX      ?= c++
CXXFLAGS ?= -O2 -Wall -Wextra
CXXFLAGS += -std=c++14

ifeq ($(OS),Windows_NT)
  LDLIBS = -lfreeglut -lglu32 -lopengl32
else ifeq ($(shell uname -s),Darwin)
  LDLIBS = -framework OpenGL -framework GLUT
else
  LDLIBS = -lglut -lGLU -lGL
endif

OBJS = $(patsubst src/%.cpp,build/%.o,$(wildcard src/*.cpp))

moving-train: $(OBJS)
	$(CXX) $^ -o $@ $(LDLIBS)

build/%.o: src/%.cpp $(wildcard src/*.h)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: moving-train
	./moving-train

clean:
	rm -rf build moving-train moving-train.exe

.PHONY: run clean
