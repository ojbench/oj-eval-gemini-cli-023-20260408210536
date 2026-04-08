CXX = g++
CXXFLAGS = -O3 -std=c++17

code: code.cpp
	$(CXX) $(CXXFLAGS) code.cpp -o code

clean:
	rm -f code
