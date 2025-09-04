COMPILER = g++
FLAGS = -Wall -std=c++20
LINK_FLAGS = -lreadline

SOURCE_CODES = main.cpp redirection.cpp file_handling.cpp history.cpp change_dir.cpp nonMyShell.cpp search.cpp signal_handlers.cpp command_completion.cpp list_command.cpp prog_info.cpp cmd.cpp pipeline.cpp tokenize.cpp
OBJECTS = $(SOURCE_CODES:.cpp=.o)
OUTPUT = pskshell

all: $(OUTPUT)

$(OUTPUT): $(OBJECTS)
	$(COMPILER) $(FLAGS) -o $@ $^ $(LINK_FLAGS)

%.o: %.cpp
	$(COMPILER) $(COMP_FLAGS) -c $<

clean:
	rm -f $(OBJECTS) $(OUTPUT)

