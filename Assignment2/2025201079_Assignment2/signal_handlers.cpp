#include "headers.h"

//to handle Ctrl + C
void sigintHandler(int signum){
    cout << "\n";
    rl_on_new_line();// to move GNU readline to new 
    rl_replace_line("", 0);// to clear the input on new line
    rl_redisplay();
}
