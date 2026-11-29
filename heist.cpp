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

string readLine() {
    string s;
    if (!getline(cin, s))
        throw InputClosedException();
    return trim(s);
}

int readInt(const string& prompt, int lo, int hi) {
    cout << prompt;
    string s = readLine();
    if (s.empty() || s.size() > 3)
        throw InvalidInputException("Please enter a number between " + toStr(lo) + " and " + toStr(hi) + ".");
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] < '0' || s[i] > '9')
            throw InvalidInputException("Please enter a number, not '" + s + "'.");
    int v = toInt(s);
    if (v < lo || v > hi)
        throw InvalidInputException("Choice must be between " + toStr(lo) + " and " + toStr(hi) + ".");
    return v;
}

bool askYesNo() {
    string s = toUpper(readLine());
    if (s == "Y" || s == "YES")
        return true;
    if (s == "N" || s == "NO")
        return false;
    throw InvalidInputException("Please answer Y or N.");
}

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    readLine();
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

// reads the table lines of a file (skips the header row)
static int readTableLines(const string& fileName, string lines[], int maxLines) {
    ifstream in(findFile(fileName).c_str());
    if (!in)
        throw FileException(fileName + " not found.");
    string line;
    int n = 0;
    bool headerSkipped = false;
    while (getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] != '|')
            continue;
        if (!headerSkipped) {
            headerSkipped = true;
            continue;
        }
        if (n >= maxLines)
            throw FileException(fileName + " is corrupted (too many lines).");
        lines[n++] = line;
    }
    return n;
}

static char toLetter(const string& s, const string& fileName) {
    if (s.size() != 1)
        throw FileException(fileName + " is corrupted (bad letter '" + s + "').");
    return toUpper(s)[0];
}

// order of the columns in characters.txt / locations.txt
static const char* SCENARIO[7] = { "Cook", "Guard", "Servant", "Partner_1", "Partner_2", "PA", "Child" };

static int scenarioIndex(const string& role) {
    for (int i = 0; i < 7; i++)
        if (role == SCENARIO[i])
            return i;
    return -1;
}

// ================= structs =================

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

// ================= TileRack =================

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

// ================= Characters =================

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

// ================= Cottage =================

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

// ================= Scrabble =================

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

// ================= GameEngine =================

const int GameEngine::MAX_PEOPLE = 8;
const int GameEngine::MAX_SUSPECTS = 7;
const int GameEngine::DEF_TURNS = 25;
const int GameEngine::DEF_CRED = 100;
const int GameEngine::DEF_WRONG_TURN = 5;
const int GameEngine::DEF_WRONG_WORD = 10;

GameEngine::GameEngine()
    : state(Menu), leaderBoard(0), peopleCount(0), maxTurns(DEF_TURNS), startCred(DEF_CRED),
      wrongTurnPenalty(DEF_WRONG_TURN), wrongWordPenalty(DEF_WRONG_WORD), culpritRole(""), playDate(""), rngState(1), guiMode(false), lastSummary("") {
    for (int i = 0; i < 8; i++)
        people[i] = 0;
    // no clock available, so use the address of a fresh heap block as the first seed
    int* probe = new int(0);
    unsigned long long addr = reinterpret_cast<unsigned long long>(probe);
    delete probe;
    rngState = (unsigned int)(addr ^ (addr >> 16)) + 12345u;
}

// small linear congruential generator
int GameEngine::nextRandom(int n) {
    rngState = rngState * 1103515245u + 12345u;
    return (int)((rngState / 65536u) % (unsigned int)n);
}

GameEngine::~GameEngine() {
    clearPeople();
}

GameEngine& GameEngine::getInstance() {
    static GameEngine instance;
    return instance;
}

void GameEngine::clearPeople() {
    for (int i = 0; i < 8; i++) {
        delete people[i];   // virtual destructor
        people[i] = 0;
    }
    peopleCount = 0;
}

void GameEngine::step() {
    if (state == Menu)
        mainMenu();
    else if (state == Playing)
        playTurn();
}

void GameEngine::punish(int amount) {
    if (state != Playing)
        return;
    if (amount > 0) {
        detective.reduceCredibility(amount);
        if (!guiMode)
            cout << Col::RED << "Credibility -" << amount << " (now " << detective.getCredibility() << ")" << Col::RESET << endl;
    }
    checkEnd();
}

void GameEngine::checkEnd() {
    if (state != Playing)
        return;
    if (detective.getCredibility() <= 0) {
        if (!guiMode)
            cout << Col::RED << "\nYour credibility is gone. Nobody trusts you anymore." << Col::RESET << endl;
        endGame(false);
    } else if (detective.getTurns() >= maxTurns) {
        if (!guiMode)
            cout << Col::RED << "\nYou ran out of turns." << Col::RESET << endl;
        endGame(false);
    }
}

// ---------- menus ----------

void GameEngine::mainMenu() {
    clearScreen();
    printBanner("MAIN MENU");
    cout << "  [1] New Game\n  [2] View Leader/Score Board\n  [3] About\n  [4] Rules\n  [5] Exit\n\n";
    int c = readInt("Choice: ", 1, 5);
    switch (c) {
    case NEW_GAME:
        startNewGame();
        break;
    case LEADER_BOARD:
        if (leaderBoard == 0)
            throw FileException("Score board is not connected.");
        leaderBoard->display();
        pauseScreen();
        break;
    case ABOUT:
        showTextFile("about.txt");
        pauseScreen();
        break;
    case RULES:
        showRules();
        pauseScreen();
        break;
    case EXIT_GAME:
        state = Exit;
        break;
    }
}

void GameEngine::showTextFile(const string& fileName) const {
    ifstream in(findFile(fileName).c_str());
    if (!in)
        throw FileException(fileName + " not found.");
    clearScreen();
    printBanner("ABOUT");
    string line;
    while (getline(in, line))
        cout << " " << line << "\n";
}

void GameEngine::loadRules() {
    maxTurns = DEF_TURNS;
    startCred = DEF_CRED;
    wrongTurnPenalty = DEF_WRONG_TURN;
    wrongWordPenalty = DEF_WRONG_WORD;

    ifstream in(findFile("rules.txt").c_str());
    if (!in) {
        if (!guiMode)
            cout << Col::YELLOW << "rules.txt missing, using default rules." << Col::RESET << endl;
        return;
    }
    string line;
    while (getline(in, line)) {
        int eq = -1;
        for (int i = 0; i < (int)line.size(); i++)
            if (line[i] == '=') {
                eq = i;
                break;
            }
        if (eq < 0)
            continue;
        string key = trim(line.substr(0, eq));
        int val = toInt(trim(line.substr(eq + 1)));
        if (val < 0)
            val = -val;
        if (val == 0)
            continue;   // bad value, keep the default
        if (key == "Max Turns")
            maxTurns = val;
        else if (key == "Starting Credibility")
            startCred = val;
        else if (key == "Every Wrong Turn")
            wrongTurnPenalty = val;
        else if (key == "Every Wrong Word")
            wrongWordPenalty = val;
    }
}

void GameEngine::showRules() {
    loadRules();
    clearScreen();
    printBanner("RULES");
    cout << " Max Turns             : " << maxTurns << "\n";
    cout << " Starting Credibility  : " << startCred << "\n";
    cout << " Every Wrong Turn      : -" << wrongTurnPenalty << " credibility\n";
    cout << " Every Wrong Word      : -" << wrongWordPenalty << " credibility\n";
    cout << " Win Condition         : Accuse the correct culprit\n";
    cout << " Lose Condition        : Credibility reaches zero or turns run out\n\n";
    cout << " Visit 7 locations to get Word 1, interview 8 people to get Word 2.\n";
    cout << " Viewing the board is free. Everything else costs a turn.\n";
    cout << " People only talk if your credibility is high enough:\n";
    cout << "   Victim 80 | Child 75 | Partners 50 | PA 35 | House help: anytime\n";
}

// ---------- starting a game ----------

string GameEngine::askDetectiveName() {
    cout << "Enter detective name: ";
    string n = readLine();
    if (n.empty())
        throw InvalidInputException("Name cannot be empty.");
    if (n.find(' ') != string::npos) {
        int c = readInt("Name has spaces. Use [1] underscore (_) or [2] dot (.) instead? ", 1, 2);
        char r = (c == 1) ? '_' : '.';
        for (int i = 0; i < (int)n.size(); i++)
            if (n[i] == ' ')
                n[i] = r;
    }
    return n;
}

string GameEngine::askDate() {
    cout << "Enter today's date (dd-mm-yy): ";
    string d = readLine();
    bool ok = (d.size() == 8);
    for (int i = 0; ok && i < 8; i++) {
        if (i == 2 || i == 5)
            ok = (d[i] == '-');
        else
            ok = (d[i] >= '0' && d[i] <= '9');
    }
    if (ok) {
        int day = toInt(d.substr(0, 2));
        int month = toInt(d.substr(3, 2));
        ok = (day >= 1 && day <= 31 && month >= 1 && month <= 12);
    }
    if (!ok)
        throw InvalidInputException("Date must look like 25-11-26.");
    return d;
}

static Character* makeCharacter(const string& role, const string& name, const string& nat, char letter, int pos) {
    if (role == "Victim")
        return new Victim(name, nat, letter, pos);
    if (role == "Cook")
        return new Cook(name, nat, letter, pos);
    if (role == "Guard")
        return new Guard(name, nat, letter, pos);
    if (role == "Servant")
        return new Servant(name, nat, letter, pos);
    if (role == "Partner_1" || role == "Partner_2")
        return new Partner(name, role, nat, letter, pos);
    if (role == "PA")
        return new PA(name, nat, letter, pos);
    if (role == "Child")
        return new Child(name, nat, letter, pos);
    throw FileException("characters.txt has an unknown role '" + role + "'.");
}

void GameEngine::loadGameData() {
    string lines[20];
    string f[16];

    // --- characters.txt: victim + 7 suspects ---
    int n = readTableLines("characters.txt", lines, 20);
    if (n != MAX_PEOPLE)
        throw FileException("characters.txt is corrupted (need 8 lines).");

    string names[8], roles[8], nats[8];
    char letters[8][7];
    int pos[8];
    for (int i = 0; i < n; i++) {
        if (splitLine(lines[i], f, 16) != 12)
            throw FileException("characters.txt is corrupted (line " + toStr(i + 1) + ").");
        names[i] = f[0];
        roles[i] = f[1];
        nats[i] = f[2];
        pos[i] = toInt(f[3]);
        if (pos[i] < 1 || pos[i] > Scrabble::WORD2_LEN)
            throw FileException("characters.txt is corrupted (bad position).");
        for (int k = 0; k < 7; k++)
            letters[i][k] = toLetter(f[4 + k], "characters.txt");
    }
    if (roles[0] != "Victim")
        throw FileException("characters.txt must list the Victim first.");

    // pick the culprit from the 7 suspects (lines 1..7)
    int culprit = 1 + nextRandom(MAX_SUSPECTS);
    int col = scenarioIndex(roles[culprit]);
    if (col < 0)
        throw FileException("characters.txt has an unknown role '" + roles[culprit] + "'.");

    // --- locations.txt ---
    n = readTableLines("locations.txt", lines, 20);
    if (n != 7)
        throw FileException("locations.txt is corrupted (need 7 lines).");
    Location locs[7];
    for (int i = 0; i < n; i++) {
        if (splitLine(lines[i], f, 16) != 9)
            throw FileException("locations.txt is corrupted (line " + toStr(i + 1) + ").");
        locs[i].locName = f[0];
        locs[i].boardPosLoc = toInt(f[1]);
        if (locs[i].boardPosLoc < 1 || locs[i].boardPosLoc > Scrabble::WORD1_LEN)
            throw FileException("locations.txt is corrupted (bad position).");
        locs[i].letterClueLoc = toLetter(f[2 + col], "locations.txt");
        locs[i].locRow = WORD1;
        locs[i].locSearchFlag = false;
    }

    // --- clue.txt: the two words for this culprit ---
    n = readTableLines("clue.txt", lines, 20);
    string w1 = "", w2 = "";
    for (int i = 0; i < n; i++) {
        if (splitLine(lines[i], f, 16) != 3)
            throw FileException("clue.txt is corrupted (line " + toStr(i + 1) + ").");
        if (f[0] == roles[culprit]) {
            w1 = toUpper(f[1]);
            w2 = toUpper(f[2]);
        }
    }
    if ((int)w1.size() != Scrabble::WORD1_LEN || (int)w2.size() != Scrabble::WORD2_LEN)
        throw FileException("clue.txt is corrupted (words missing or wrong length).");

    // everything read fine, now build the game objects
    cottage = Cottage();
    for (int i = 0; i < 7; i++)
        cottage.addLocation(locs[i]);
    scrabble = Scrabble();
    scrabble.loadWords(w1, w2);

    clearPeople();
    for (int i = 0; i < MAX_PEOPLE; i++) {
        people[i] = makeCharacter(roles[i], names[i], nats[i], letters[i][col], pos[i]);
        peopleCount = i + 1;
    }
    people[culprit]->isCulprit = true;   // friend access
    culpritRole = roles[culprit];
}

void GameEngine::beginGame(const string& name, const string& date) {
    playDate = date;

    // mix what the player typed into the random seed so every game differs
    string typed = name + playDate;
    for (int i = 0; i < (int)typed.size(); i++)
        rngState = rngState * 31u + (unsigned int)typed[i];

    loadRules();
    loadGameData();
    detective = Detective(name, startCred);
    state = Playing;
}

void GameEngine::startNewGame() {
    clearScreen();
    printBanner("NEW GAME");
    string name = askDetectiveName();
    string date = askDate();
    beginGame(name, date);
    cout << "\nA culprit has been secretly chosen. The game begins!\n";
    cout << "Tip: the victim and the child only talk if your credibility is high.\n";
    pauseScreen();
}

// ---------- playing ----------

void GameEngine::showStatus() const {
    int cred = detective.getCredibility();
    int filled = cred * 20 / startCred;
    if (filled > 20)
        filled = 20;
    string color = cred > 60 ? Col::GREEN : (cred > 30 ? Col::YELLOW : Col::RED);
    cout << "\nCredibility: " << color << "[" << string(filled, '#') << string(20 - filled, '-') << "] "
         << cred << Col::RESET << " | Turns used: " << detective.getTurns() << "/" << maxTurns << "\n";
    cout << "Rack: ";
    detective.showRack();
    cout << "\nScrabble:\n" << scrabble;
}

void GameEngine::playTurn() {
    showStatus();
    cout << "\n" << Col::CYAN << "==== Game Menu ====" << Col::RESET << "\n";
    cout << "[1] Visit a Location\n[2] Interview a Person\n[3] View Scrabble Board (free)\n";
    cout << "[4] Form a Word\n[5] Accuse a Suspect\n[6] Quit\n";
    cout << "--- TURN " << detective.getTurns() + 1 << " ---\n";
    int c = readInt("Choice: ", 1, 6);

    switch (c) {
    case 1:
        visitLocation();
        break;
    case 2:
        interviewPerson();
        break;
    case 3:
        // free action, no turn used
        cout << "\n" << scrabble;
        cout << "Clue so far: " << detective.getCombinedClue() << "\n";
        break;
    case 4:
        formWord();
        break;
    case 5:
        accuse();
        break;
    case 6:
        cout << "You walk away from the case.\n";
        state = Menu;
        pauseScreen();
        break;
    }
    checkEnd();
}

string GameEngine::placeClue(const Clue& c) {
    scrabble.placeLetter(c);
    detective.collect(c);
    string msg = string("Letter ") + c.clueLetter + " collected at position " + toStr(c.cluePosition)
                 + " of Word " + toStr((int)c.clueRow) + ".";
    if (scrabble.isPlaced(c))
        msg += "\nLetter has been placed.";
    return msg;
}

// one visit to a location (uses a turn); the window version calls this too
string GameEngine::doVisit(int index) {
    const Location& loc = cottage.getLocation(index);
    bool again = cottage.isSearched(index);
    detective.addTurn();
    Clue c(loc.letterClueLoc, loc.boardPosLoc, loc.locRow);
    if (!again) {
        string msg = placeClue(c);
        cottage.markSearched(index);
        return msg;
    }
    return string("Letter ") + c.clueLetter + " is at position " + toStr(c.cluePosition)
           + " of Word 1 (already on the board).";
}

string GameEngine::doInterview(int index) {
    Character* who = people[index];
    bool again = who->isInterviewed();
    detective.addTurn();
    if (detective.getCredibility() < who->getMinCredibility())
        throw LockedException(who->getName() + " refuses to talk to you. Needs credibility "
                              + toStr(who->getMinCredibility()) + ".", wrongTurnPenalty);

    Clue c = who->getClue();
    if (!again) {
        string msg = placeClue(c);
        who->markInterviewed();
        return msg;
    }
    return string("Letter ") + c.clueLetter + " is at position " + toStr(c.cluePosition)
           + " of Word 2 (already on the board).";
}

string GameEngine::doFormWord(int r, const string& word) {
    WordRow row = (r == 1) ? WORD1 : WORD2;
    if (scrabble.isSolved(row))
        return "That word is already solved.";
    if (!scrabble.isRowFull(row))
        throw NotReadyException("That row still has empty slots. Collect all its letters first.");

    string w = toUpper(trim(word));
    detective.addTurn();
    if (!scrabble.checkWord(row, w))
        throw InvalidWordException("'" + w + "' is the wrong word!", wrongWordPenalty);

    scrabble.markSolved(row);
    string msg = "Correct! Word " + toStr(r) + " is " + w + ".";
    if (scrabble.bothSolved()) {
        string nat = "";
        for (int i = 0; i < peopleCount; i++)
            if (people[i]->isCulprit)
                nat = people[i]->getNationality();
        msg += "\nBoth words solved: " + scrabble.getTarget(WORD1) + " + " + scrabble.getTarget(WORD2)
               + " -> the " + nat + " " + culpritRole + "!\nNow accuse the right suspect.";
    }
    return msg;
}

// index 1..7 are the suspects (0 is the victim)
string GameEngine::doAccuse(int index) {
    if (!scrabble.bothSolved())
        throw NotReadyException("Solve both words before you accuse someone.");
    detective.addTurn();
    if (!guiMode)
        cout << "You accuse " << *people[index] << "...\n";
    if (!people[index]->isCulprit)
        throw WrongAccusationException(people[index]->getName() + " is innocent!", wrongTurnPenalty);

    string msg = people[index]->getName() + " is the culprit!";
    if (!guiMode)
        cout << Col::GREEN << msg << Col::RESET << "\n";
    endGame(true);
    return msg;
}

void GameEngine::visitLocation() {
    cout << "\n====== Location Menu ======\n";
    cottage.displayLocations();
    int idx = readInt("Pick: ", 1, cottage.getLocationCount()) - 1;
    const Location& loc = cottage.getLocation(idx);
    bool again = cottage.isSearched(idx);

    if (again)
        cout << "You have already searched the " << loc.locName << ". Search again? (Y/N): ";
    else
        cout << "You have NOT searched the " << loc.locName << " yet. Search? (Y/N): ";
    if (!askYesNo())
        return;

    cout << doVisit(idx) << "\n";
}

void GameEngine::interviewPerson() {
    cout << "\n====== Character Menu ======\n";
    int cred = detective.getCredibility();
    for (int i = 0; i < peopleCount; i++) {
        cout << " [" << i + 1 << "] " << *people[i] << " - ";
        if (people[i]->isInterviewed())
            cout << Col::GREEN << "Interviewed" << Col::RESET;
        else if (cred < people[i]->getMinCredibility())
            cout << Col::RED << "NOT Interviewed (needs credibility " << people[i]->getMinCredibility() << ")" << Col::RESET;
        else
            cout << Col::YELLOW << "NOT Interviewed" << Col::RESET;
        cout << "\n";
    }
    int idx = readInt("Pick: ", 1, peopleCount) - 1;
    Character* who = people[idx];
    bool again = who->isInterviewed();

    if (again)
        cout << "You have already interviewed " << who->getName() << ". Interview again? (Y/N): ";
    else
        cout << "You have NOT interviewed " << who->getName() << " yet. Interview? (Y/N): ";
    if (!askYesNo())
        return;

    string msg = doInterview(idx);
    who->display();   // each class prints its own line
    cout << msg << "\n";
}

void GameEngine::formWord() {
    cout << "\nWhich word? [1] Word 1 (7 letters)  [2] Word 2 (8 letters)\n";
    int r = readInt("Pick: ", 1, 2);
    WordRow row = (r == 1) ? WORD1 : WORD2;

    if (scrabble.isSolved(row)) {
        cout << "That word is already solved.\n";
        return;
    }
    if (!scrabble.isRowFull(row))
        throw NotReadyException("That row still has empty slots. Collect all its letters first.");

    cout << "Type the word: ";
    string w = readLine();
    cout << doFormWord(r, w) << "\n";
}

void GameEngine::accuse() {
    if (!scrabble.bothSolved())
        throw NotReadyException("Solve both words before you accuse someone.");

    cout << "\n====== Suspects ======\n";
    for (int i = 1; i < peopleCount; i++)
        cout << " [" << i << "] " << *people[i] << "\n";
    int idx = readInt("Accuse: ", 1, peopleCount - 1);
    doAccuse(idx);
}

void GameEngine::endGame(bool win) {
    state = win ? Won : Lost;
    int turnsLeft = maxTurns - detective.getTurns();
    if (turnsLeft < 0)
        turnsLeft = 0;

    string culpritName = "";
    for (int i = 0; i < peopleCount; i++)
        if (people[i]->isCulprit)
            culpritName = people[i]->getName();
    lastSummary = culpritRole + " " + culpritName;

    if (guiMode) {
        // the window shows its own result screen and calls backToMenu() later
        if (leaderBoard != 0)
            leaderBoard->addScore(detective.getName(), win ? "WIN" : "LOSE", detective.getCredibility(),
                                  turnsLeft, lastSummary, playDate);
        return;
    }

    string color = win ? Col::GREEN : Col::RED;
    cout << "\n" << color << "+==================================================+\n";
    cout << "  " << detective.getName() << (win ? " WIN!" : " LOSE!") << "\n";
    cout << "  Final credibility: " << detective.getCredibility() << " || Turns used: " << detective.getTurns()
         << " || Culprit: " << lastSummary << "\n";
    cout << "+==================================================+" << Col::RESET << "\n";

    state = Menu;
    if (leaderBoard != 0)
        leaderBoard->addScore(detective.getName(), win ? "WIN" : "LOSE", detective.getCredibility(),
                              turnsLeft, lastSummary, playDate);
    pauseScreen();
}
