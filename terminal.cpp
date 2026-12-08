#include <iostream>

void push() {
    std::cout << "\0337\033[H\033[1L\0338";
}

void altScreenOn() {
    std::cout << "\x1b[?1049h";
}

void altScreenOff() {
    std::cout << "\x1b[?1049l";
}
