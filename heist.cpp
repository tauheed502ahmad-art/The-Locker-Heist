#include "heist.h"
#include <fstream>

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

// looks for a data file here and then in the folders above (handy when the exe sits in Debug/x64)
static string findFile(const string& name) {
    const string prefixes[4] = { "", "../", "../../", "../../../" };
    for (int i = 0; i < 4; i++) {
        ifstream test((prefixes[i] + name).c_str());
        if (test)
            return prefixes[i] + name;
    }
    return name;
}

string loadTextFile(const string& name) {
    ifstream in(findFile(name).c_str());
    if (!in)
        throw FileException(name + " not found.");
    string all = "";
    string line;
    while (getline(in, line))
        all += line + "\n";
    return all;
}

// splits "| a | b | c |" into a, b, c (trimmed). returns number of fields found
static int splitLine(const string& line, string out[], int maxFields) {
    int n = 0;
    bool started = false;
    string cur = "";
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == '|') {
            if (started) {
                if (n < maxFields)
                    out[n] = trim(cur);
                n++;
            }
            started = true;
            cur = "";
        } else {
            cur += line[i];
        }
    }
    return n;
}

// Structs

bool operator==(const Clue& a, const Clue& b) {
    return a.clueLetter == b.clueLetter && a.cluePosition == b.cluePosition && a.clueRow == b.clueRow;
}

ostream& operator<<(ostream& os, const Tile& t) {
    os << "[" << (t.filled ? t.tileLetter : ' ') << "]";
    return os;
}

ostream& operator<<(ostream& os, const Location& l) {
    os << l.locName << " - ";
    if (l.locSearchFlag)
        os << Col::GREEN << "Searched" << Col::RESET;
    else
        os << Col::YELLOW << "NOT Searched" << Col::RESET;
    return os;
}

// TileRack

TileRack::TileRack(int cap) : tiles(cap), capacity(cap), count(0) {
    for (int i = 0; i < cap; i++)
        tiles.add(Tile());
}

TileRack::TileRack(const TileRack& other) : tiles(other.tiles), capacity(other.capacity), count(other.count) {}

TileRack& TileRack::operator=(const TileRack& other) {
    if (this != &other) {
        tiles = other.tiles;
        capacity = other.capacity;
        count = other.count;
    }
    return *this;
}

void TileRack::addTile(char letter, int pos) {
    if (count >= capacity)
        throw RackFullException("The rack is full.");
    if (pos < 1 || pos > capacity)
        throw InvalidPositionException("Position " + toStr(pos) + " does not exist in this rack.");
    if (tiles[pos - 1].filled)
        throw SlotFilledException("Position " + toStr(pos) + " is already taken in the rack.");
    tiles[pos - 1].tileLetter = letter;
    tiles[pos - 1].filled = true;
    count++;
}

char TileRack::removeTile(int pos) {
    if (count == 0)
        throw RackEmptyException("The rack is empty.");
    if (pos < 1 || pos > capacity || !tiles[pos - 1].filled)
        throw InvalidPositionException("No tile at position " + toStr(pos) + ".");
    char c = tiles[pos - 1].tileLetter;
    tiles[pos - 1].filled = false;
    tiles[pos - 1].tileLetter = ' ';
    count--;
    return c;
}

bool TileRack::isFull() const { return count == capacity; }
bool TileRack::isEmpty() const { return count == 0; }
int TileRack::getCount() const { return count; }

string TileRack::asWord() const {
    string w = "";
    for (int i = 0; i < capacity; i++)
        w += tiles[i].filled ? tiles[i].tileLetter : '_';
    return w;
}

void TileRack::display() const {
    if (isEmpty()) {
        cout << "(empty)";
        return;
    }
    for (int i = 0; i < capacity; i++)
        if (tiles[i].filled)
            cout << tiles[i].tileLetter << "(" << i + 1 << ") ";
}

// merges the two racks with a space in between
string TileRack::operator+(const TileRack& other) const {
    return asWord() + " " + other.asWord();
}

// Characters

Character::Character(const string& n, const string& r, const string& nat)
    : characterName(n), characterRole(r), nationality(nat), isCulprit(false) {}

ostream& operator<<(ostream& os, const Character& c) {
    os << c.characterName << " (" << c.characterRole << ")";
    return os;
}

Victim::Victim(const string& n, const string& nat, char letter, int pos)
    : Character(n, "Victim", nat), clueRowChar(WORD2), letterClueChar(letter), boardPosChar(pos), interviewed(false) {}

void Victim::display() const {
    cout << Col::MAGENTA << getName() << Col::RESET << " is the business owner (" << getNationality()
         << "). The locker was emptied at his own party." << endl;
}

Suspect::Suspect(const string& n, const string& r, const string& nat, char letter, int pos)
    : Character(n, r, nat), clueRowChar(WORD2), letterClueChar(letter), boardPosChar(pos), interviewed(false) {}

BusinessRelations::BusinessRelations(const string& n, const string& r, const string& nat, char letter, int pos)
    : Suspect(n, r, nat, letter, pos) {}

void BusinessRelations::display() const {
    cout << getName() << " (" << getNationality() << ") works with the owner. Calm, calculating, watches the clock." << endl;
}

CloseRelations::CloseRelations(const string& n, const string& r, const string& nat, char letter, int pos)
    : Suspect(n, r, nat, letter, pos) {}

void CloseRelations::display() const {
    cout << getName() << " (" << getNationality() << ") is close to the owner. Very nervous." << endl;
}

HouseHelp::HouseHelp(const string& n, const string& r, const string& nat, char letter, int pos)
    : Suspect(n, r, nat, letter, pos) {}

void HouseHelp::display() const {
    cout << getName() << " (" << getNationality() << ") works in the cottage." << endl;
}

// Partner and the others only call up the chain; Suspect is a virtual base so they must init it too
Partner::Partner(const string& n, const string& r, const string& nat, char letter, int pos)
    : Suspect(n, r, nat, letter, pos), BusinessRelations(n, r, nat, letter, pos) {}

PA::PA(const string& n, const string& nat, char letter, int pos)
    : Suspect(n, "PA", nat, letter, pos),
      BusinessRelations(n, "PA", nat, letter, pos),
      CloseRelations(n, "PA", nat, letter, pos) {}

void PA::display() const {
    cout << getName() << " (" << getNationality() << ") is the owner's right hand and knows his secrets." << endl;
}

Child::Child(const string& n, const string& nat, char letter, int pos)
    : Suspect(n, "Child", nat, letter, pos), CloseRelations(n, "Child", nat, letter, pos) {}

void Child::display() const {
    cout << getName() << " (" << getNationality() << ") is the owner's teenage child. Panicked and fidgety." << endl;
}

Cook::Cook(const string& n, const string& nat, char letter, int pos)
    : HouseHelp(n, "Cook", nat, letter, pos) {}

void Cook::display() const {
    cout << getName() << " (" << getNationality() << ") says: \"I was busy in the kitchen all night.\"" << endl;
}

Guard::Guard(const string& n, const string& nat, char letter, int pos)
    : HouseHelp(n, "Guard", nat, letter, pos) {}

void Guard::display() const {
    cout << getName() << " (" << getNationality() << ") says: \"Nobody passed the gate without me seeing.\"" << endl;
}

Servant::Servant(const string& n, const string& nat, char letter, int pos)
    : HouseHelp(n, "Servant", nat, letter, pos) {}

void Servant::display() const {
    cout << getName() << " (" << getNationality() << ") says: \"I only served drinks, sir.\"" << endl;
}

Detective::Detective(const string& n, int cred)
    : Character(n, "Detective", "Malay"), credibility(cred), turns(0), rack1(7), rack2(8) {}

void Detective::display() const {
    cout << "Detective " << getName() << " | Credibility " << credibility << " | Turns " << turns << endl;
}

void Detective::collect(const Clue& c) {
    if (c.clueRow == WORD1)
        rack1.addTile(c.clueLetter, c.cluePosition);
    else
        rack2.addTile(c.clueLetter, c.cluePosition);
}

void Detective::reduceCredibility(int amount) {
    credibility -= amount;
    if (credibility < 0)
        credibility = 0;
}

void Detective::showRack() const {
    cout << "W1: ";
    rack1.display();
    cout << " | W2: ";
    rack2.display();
}

string Detective::getCombinedClue() const {
    return rack1 + rack2;
}

// Cottage

Cottage::Cottage() : locations(7) {}

Cottage::Cottage(const Cottage& other) : locations(other.locations) {}

Cottage& Cottage::operator=(const Cottage& other) {
    if (this != &other)
        locations = other.locations;
    return *this;
}

// old raw version was: delete[] locArr;
Cottage::~Cottage() {}

void Cottage::addLocation(const Location& loc) { locations.add(loc); }
int Cottage::getLocationCount() const { return locations.getSize(); }
bool Cottage::isSearched(int index) const { return locations[index].locSearchFlag; }
void Cottage::markSearched(int index) { locations[index].locSearchFlag = true; }
const Location& Cottage::getLocation(int index) const { return locations[index]; }

void Cottage::displayLocations() const {
    for (int i = 0; i < locations.getSize(); i++)
        cout << " [" << i + 1 << "] " << locations[i] << "\n";
}

// Scrabble

const int Scrabble::WORD1_LEN = 7;
const int Scrabble::WORD2_LEN = 8;

Scrabble::Scrabble() : row1(7), row2(8), target1(""), target2(""), solved1(false), solved2(false) {
    for (int i = 0; i < WORD1_LEN; i++)
        row1.add(Tile());
    for (int i = 0; i < WORD2_LEN; i++)
        row2.add(Tile());
}

Scrabble::Scrabble(const Scrabble& other)
    : row1(other.row1), row2(other.row2), target1(other.target1), target2(other.target2),
      solved1(other.solved1), solved2(other.solved2) {}

Scrabble& Scrabble::operator=(const Scrabble& other) {
    if (this != &other) {
        row1 = other.row1;
        row2 = other.row2;
        target1 = other.target1;
        target2 = other.target2;
        solved1 = other.solved1;
        solved2 = other.solved2;
    }
    return *this;
}

void Scrabble::loadWords(const string& w1, const string& w2) {
    target1 = w1;
    target2 = w2;
}

void Scrabble::placeLetter(const Clue& c) {
    int len = (c.clueRow == WORD1) ? WORD1_LEN : WORD2_LEN;
    if (c.cluePosition < 1 || c.cluePosition > len)
        throw InvalidPositionException("Position " + toStr(c.cluePosition) + " is not on the board.");
    DynamicArray<Tile>& row = (c.clueRow == WORD1) ? row1 : row2;
    if (row[c.cluePosition - 1].filled)
        throw SlotFilledException("That slot on the board is already filled.");
    row[c.cluePosition - 1].tileLetter = c.clueLetter;
    row[c.cluePosition - 1].filled = true;
}

bool Scrabble::isPlaced(const Clue& c) const {
    const DynamicArray<Tile>& row = (c.clueRow == WORD1) ? row1 : row2;
    const Tile& t = row[c.cluePosition - 1];
    return t.filled && Clue(t.tileLetter, c.cluePosition, c.clueRow) == c;
}

bool Scrabble::isRowFull(WordRow row) const {
    const DynamicArray<Tile>& r = (row == WORD1) ? row1 : row2;
    for (int i = 0; i < r.getSize(); i++)
        if (!r[i].filled)
            return false;
    return true;
}

bool Scrabble::checkWord(WordRow row, const string& word) const {
    return word == getTarget(row);
}

string Scrabble::getTarget(WordRow row) const {
    return (row == WORD1) ? target1 : target2;
}

void Scrabble::markSolved(WordRow row) {
    if (row == WORD1)
        solved1 = true;
    else
        solved2 = true;
}

bool Scrabble::isSolved(WordRow row) const { return row == WORD1 ? solved1 : solved2; }
bool Scrabble::bothSolved() const { return solved1 && solved2; }

Tile Scrabble::getTile(WordRow row, int index) const {
    return (row == WORD1) ? row1[index] : row2[index];
}

int Scrabble::getLength(WordRow row) const {
    return (row == WORD1) ? WORD1_LEN : WORD2_LEN;
}

ostream& operator<<(ostream& os, const Scrabble& s) {
    for (int w = 1; w <= 2; w++) {
        WordRow row = (w == 1) ? WORD1 : WORD2;
        const DynamicArray<Tile>& r = (w == 1) ? s.row1 : s.row2;
        os << "  Word " << w << ": ";
        for (int i = 0; i < r.getSize(); i++)
            os << Col::GREEN << Col::BOLD << r[i] << Col::RESET << " ";
        if (s.isSolved(row))
            os << Col::GREEN << " SOLVED" << Col::RESET;
        else if (s.isRowFull(row))
            os << Col::YELLOW << " COMPLETE" << Col::RESET;
        os << "\n";
    }
    return os;
}

// LeaderBoard

LeaderBoard::LeaderBoard(const string& file) : fileName(findFile(file)) {
    ifstream check(fileName.c_str());
    if (!check) {
        // first run, make the file with its header row
        ofstream out(fileName.c_str());
        if (out)
            out << "| Detective | Result | Credibility | Turns_Left | Culprit | Date |\n";
    }
}

void LeaderBoard::addScore(const string& detective, const string& result, int cred, int turnsLeft, const string& culprit, const string& date) const {
    ofstream out(fileName.c_str(), ios::app);
    if (!out)
        throw FileException("Could not write to " + fileName + ".");
    out << "| " << detective << " | " << result << " | " << cred << " | " << turnsLeft
        << " | " << culprit << " | " << date << " |\n";
}

void LeaderBoard::display() const {
    ifstream in(fileName.c_str());
    if (!in)
        throw FileException(fileName + " not found.");
    clearScreen();
    printBanner("LEADER BOARD");
    string line;
    string f[8];
    while (getline(in, line)) {
        line = trim(line);
        if (line.empty())
            continue;
        if (splitLine(line, f, 8) != 6)
            throw FileException(fileName + " is corrupted.");
        cout << " " << line << "\n";
    }
}

int LeaderBoard::getRows(string rows[], int maxRows) const {
    ifstream in(fileName.c_str());
    if (!in)
        throw FileException(fileName + " not found.");
    string line;
    int n = 0;
    while (getline(in, line) && n < maxRows) {
        line = trim(line);
        if (!line.empty())
            rows[n++] = line;
    }
    return n;
}

// ================= LeaderBoard =================

LeaderBoard::LeaderBoard(const string& file) : fileName(findFile(file)) {
    ifstream check(fileName.c_str());
    if (!check) {
        // first run, make the file with its header row
        ofstream out(fileName.c_str());
        if (out)
            out << "| Detective | Result | Credibility | Turns_Left | Culprit | Date |\n";
    }
}

void LeaderBoard::addScore(const string& detective, const string& result, int cred, int turnsLeft, const string& culprit, const string& date) const {
    ofstream out(fileName.c_str(), ios::app);
    if (!out)
        throw FileException("Could not write to " + fileName + ".");
    out << "| " << detective << " | " << result << " | " << cred << " | " << turnsLeft
        << " | " << culprit << " | " << date << " |\n";
}

void LeaderBoard::display() const {
    ifstream in(fileName.c_str());
    if (!in)
        throw FileException(fileName + " not found.");
    clearScreen();
    printBanner("LEADER BOARD");
    string line;
    string f[8];
    while (getline(in, line)) {
        line = trim(line);
        if (line.empty())
            continue;
        if (splitLine(line, f, 8) != 6)
            throw FileException(fileName + " is corrupted.");
        cout << " " << line << "\n";
    }
}

int LeaderBoard::getRows(string rows[], int maxRows) const {
    ifstream in(fileName.c_str());
    if (!in)
        throw FileException(fileName + " not found.");
    string line;
    int n = 0;
    while (getline(in, line) && n < maxRows) {
        line = trim(line);
        if (!line.empty())
            rows[n++] = line;
    }
    return n;
}
