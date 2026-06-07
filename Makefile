CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall

all: semga67

semga67: main.cpp
	$(CXX) $(CXXFLAGS) -o semga67 main.cpp

run: semga67
	./semga67

plots: run
	python3 plot.py

clean:
	rm -f semga67 *.csv *.png

.PHONY: all run plots clean