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

// Helpers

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

string trim(const string& s) {
    int a = 0;
    int b = (int)s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n'))
        a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
        b--;
    return s.substr(a, b - a);
}

string toUpper(const string& s) {
    string r = s;
    for (int i = 0; i < (int)r.size(); i++)
        if (r[i] >= 'a' && r[i] <= 'z')
            r[i] = (char)(r[i] - 32);
    return r;
}

string toStr(int n) {
    if (n == 0)
        return "0";
    bool neg = n < 0;
    if (neg)
        n = -n;
    string s = "";
    while (n > 0) {
        s = (char)('0' + n % 10) + s;
        n /= 10;
    }
    return neg ? "-" + s : s;
}

// simple string to int, gives 0 if there are no digits
int toInt(const string& s) {
    int i = 0;
    int n = (int)s.size();
    bool neg = false;
    while (i < n && s[i] == ' ')
        i++;
    if (i < n && (s[i] == '-' || s[i] == '+')) {
        neg = (s[i] == '-');
        i++;
    }
    int v = 0;
    while (i < n && s[i] >= '0' && s[i] <= '9') {
        v = v * 10 + (s[i] - '0');
        i++;
    }
    return neg ? -v : v;
}

