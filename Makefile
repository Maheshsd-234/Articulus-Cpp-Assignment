# Optional Linux/macOS build (the primary target is Visual Studio on Windows).
# Requires a GLUT implementation, e.g. Debian/Ubuntu: sudo apt install freeglut3-dev
CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -pedantic -O2 -ICommon
LIBS     := -lglut -lGLU -lGL
COMMON   := Common/Canvas.cpp Common/GridModel.cpp Common/GridLayout.cpp
ALGO     := Common/CircleRasterizer.cpp Common/CircleFitter.cpp Common/EllipseFitter.cpp

all: problem1 problem2 tests

problem1: Problem1_CircleRasterization/main.cpp Problem1_CircleRasterization/MyCanvas.cpp $(COMMON) Common/CircleRasterizer.cpp
	$(CXX) $(CXXFLAGS) -IProblem1_CircleRasterization -o $@ $^ $(LIBS)

problem2: Problem2_BestFitCircle/main.cpp Problem2_BestFitCircle/MyCanvas.cpp $(COMMON) Common/CircleFitter.cpp Common/EllipseFitter.cpp
	$(CXX) $(CXXFLAGS) -IProblem2_BestFitCircle -o $@ $^ $(LIBS)

tests: Tests/TestMain.cpp Common/GridModel.cpp Common/GridLayout.cpp $(ALGO)
	$(CXX) $(CXXFLAGS) -o $@ $^

check: tests
	./tests

clean:
	rm -f problem1 problem2 tests
.PHONY: all clean check
