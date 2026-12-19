CXX      = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -pthread
LDFLAGS  = -pthread

TARGET   = rasterizer
OBJS     = rasterizer.o pipeline_functions.o scene_io_2.o Vec3f.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

rasterizer.o: rasterizer.cpp rasterizer.hpp scene_io_2.h
	$(CXX) $(CXXFLAGS) -c rasterizer.cpp -o rasterizer.o

pipeline_functions.o: pipeline_functions.cpp rasterizer.hpp scene_io_2.h
	$(CXX) $(CXXFLAGS) -c pipeline_functions.cpp -o pipeline_functions.o

scene_io_2.o: scene_io_2.cpp scene_io_2.h json.hpp
	$(CXX) $(CXXFLAGS) -c scene_io_2.cpp -o scene_io_2.o

Vec3f.o: Vec3f.cpp rasterizer.hpp scene_io_2.h
		$(CXX) $(CXXFLAGS) -c Vec3f.cpp -o Vec3f.o

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean