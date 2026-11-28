#include "heist.h"
// colour codes, filled in by initConsole() if the console supports them
namespace Col {
    string RESET = "";
    string RED = "";
    string GREEN = "";
    string YELLOW = "";
    string BLUE = "";
    string MAGENTA = "";
    string CYAN = "";
    string BOLD = "";
}

static bool colorsOn = false;

// ================= helpers =================

void initConsole() {
    // show a test word and let the player say if colours work on their console
    cout << "Colour test: \033[32mGREEN\033[0m \033[31mRED\033[0m\n";
    cout << "Do you see coloured words above (no strange symbols)? (Y/N): ";
    string s;
    if (!getline(cin, s))
        return;
    s = toUpper(trim(s));
    if (s == "Y" || s == "YES") {
        colorsOn = true;
        Col::RESET = "\033[0m";
        Col::RED = "\033[31m";
        Col::GREEN = "\033[32m";
        Col::YELLOW = "\033[33m";
        Col::BLUE = "\033[34m";
        Col::MAGENTA = "\033[35m";
        Col::CYAN = "\033[36m";
        Col::BOLD = "\033[1m";
    }
}

void clearScreen() {
    if (colorsOn)
        cout << "\033[2J\033[H";
    else
        cout << string(30, '\n');   // plain consoles: just push the old text up
}

void printBanner(const string& title) {
    string text = "THE LOCKER HEIST - " + title;
    int width = 50;
    int left = (width - (int)text.size()) / 2;
    int right = width - (int)text.size() - left;
    cout << Col::CYAN << "+" << string(width, '=') << "+\n";
    cout << "|" << string(left, ' ') << Col::BOLD << text << Col::RESET << Col::CYAN << string(right, ' ') << "|\n";
    cout << "+" << string(width, '=') << "+" << Col::RESET << "\n";
}

