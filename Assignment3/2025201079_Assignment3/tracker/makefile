COMPILER = g++
FLAGS = -Wall -std=c++20
LINK_FLAGS = -lpthread

SOURCE_CODES = tracker.cpp tracker_sync.cpp tracker_menu.cpp tracker_utility.cpp user_management.cpp group_management.cpp file_management.cpp tracker_file_management.cpp
OBJECTS = $(SOURCE_CODES:.cpp=.o)
OUTPUT = p2p_tracker

all: $(OUTPUT)

$(OUTPUT): $(OBJECTS)
	$(COMPILER) $(FLAGS) -o $@ $^ $(LINK_FLAGS)

%.o: %.cpp
	$(COMPILER) $(FLAGS) -c $<

clean:
	rm -f $(OBJECTS) $(OUTPUT)

