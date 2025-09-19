COMPILER = g++
FLAGS = -Wall -std=c++20
LINK_FLAGS = -lpthread

SOURCE_CODES = client.cpp client_utility.cpp file_management.cpp
OBJECTS = $(SOURCE_CODES:.cpp=.o)
OUTPUT = p2p_client

all: $(OUTPUT)

$(OUTPUT): $(OBJECTS)
	$(COMPILER) $(FLAGS) -o $@ $^ $(LINK_FLAGS)

%.o: %.cpp
	$(COMPILER) $(COMP_FLAGS) -c $<

clean:
	rm -f $(OBJECTS) $(OUTPUT)
