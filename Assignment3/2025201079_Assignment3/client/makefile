COMPILER = g++
FLAGS = -Wall -std=c++20
LINK_FLAGS = -lpthread -lcrypto

SOURCE_CODES = client.cpp client_utility.cpp client_upload_file.cpp client_server.cpp client_download_file.cpp file_management.cpp
OBJECTS = $(SOURCE_CODES:.cpp=.o)
OUTPUT = p2p_client

all: $(OUTPUT)

$(OUTPUT): $(OBJECTS)
	$(COMPILER) $(FLAGS) -o $@ $^ $(LINK_FLAGS)

%.o: %.cpp
	$(COMPILER) $(FLAGS) -c $<

clean:
	rm -f $(OBJECTS) $(OUTPUT)
