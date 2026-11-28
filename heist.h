#ifndef HEIST_H
#define HEIST_H

#include <iostream>
#include <string>
using namespace std;

// ---------- console colours (ANSI) ----------
// empty strings when colours are switched off (see initConsole)
namespace Col {
    extern string RESET;
    extern string RED;
    extern string GREEN;
    extern string YELLOW;
    extern string BLUE;
    extern string MAGENTA;
    extern string CYAN;
    extern string BOLD;
}

enum GameState { Menu, Playing, Won, Lost, Exit };
enum MenuChoice { NEW_GAME = 1, LEADER_BOARD, ABOUT, RULES, EXIT_GAME };

// ---------- helpers ----------
void initConsole();
void clearScreen();
void printBanner(const string& title);
string trim(const string& s);
string toUpper(const string& s);

#endif
