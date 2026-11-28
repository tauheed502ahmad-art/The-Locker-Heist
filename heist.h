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

// ---------- Module 1: enums and structs ----------
enum WordRow { WORD1 = 1, WORD2 = 2 };
enum GameState { Menu, Playing, Won, Lost, Exit };
enum MenuChoice { NEW_GAME = 1, LEADER_BOARD, ABOUT, RULES, EXIT_GAME };

// one slot on the scrabble board or in a rack
struct Tile {
    char tileLetter;
    bool filled;
    Tile() : tileLetter(' '), filled(false) {}
    friend ostream& operator<<(ostream& os, const Tile& t);
};

// carries a letter + its board position from a Location/Character to the Scrabble board
struct Clue {
    char clueLetter;
    int cluePosition;
    WordRow clueRow;
    Clue() : clueLetter(' '), cluePosition(0), clueRow(WORD1) {}
    Clue(char l, int p, WordRow r) : clueLetter(l), cluePosition(p), clueRow(r) {}
};

struct Location {
    string locName;
    char letterClueLoc;
    int boardPosLoc;
    WordRow locRow;
    bool locSearchFlag;
    Location() : locName(""), letterClueLoc(' '), boardPosLoc(0), locRow(WORD1), locSearchFlag(false) {}
    friend ostream& operator<<(ostream& os, const Location& l);
};

bool operator==(const Clue& a, const Clue& b);

// ---------- Module 7: exceptions ----------
class GameException {
protected:
    string message;
    int penalty;   // credibility lost when this is caught
public:
    GameException(const string& m = "Game error", int p = 0) : message(m), penalty(p) {}
    virtual ~GameException() {}
    virtual string what() const { return message; }
    int getPenalty() const { return penalty; }
};

class InvalidInputException : public GameException {
public:
    InvalidInputException(const string& m) : GameException(m, 0) {}
};
class InvalidPositionException : public GameException {
public:
    InvalidPositionException(const string& m) : GameException(m, 0) {}
};
class SlotFilledException : public GameException {
public:
    SlotFilledException(const string& m) : GameException(m, 0) {}
};
class RackFullException : public GameException {
public:
    RackFullException(const string& m) : GameException(m, 0) {}
};
class RackEmptyException : public GameException {
public:
    RackEmptyException(const string& m) : GameException(m, 0) {}
};
class NotReadyException : public GameException {
public:
    NotReadyException(const string& m) : GameException(m, 0) {}
};
class FileException : public GameException {
public:
    FileException(const string& m) : GameException(m, 0) {}
};
class InvalidWordException : public GameException {
public:
    InvalidWordException(const string& m, int p) : GameException(m, p) {}
};
class WrongAccusationException : public GameException {
public:
    WrongAccusationException(const string& m, int p) : GameException(m, p) {}
};
class LockedException : public GameException {
public:
    LockedException(const string& m, int p) : GameException(m, p) {}
};
class InputClosedException : public GameException {
public:
    InputClosedException() : GameException("Input closed", 0) {}
};

// ---------- Module 8: template ----------
template <typename T>
class DynamicArray {
private:
    int capacity;
    int size;
    T* data;

    void grow() {
        int newCap = capacity * 2;
        T* bigger = new T[newCap];
        for (int i = 0; i < size; i++)
            bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = newCap;
    }

public:
    DynamicArray(int cap = 4) : capacity(cap < 1 ? 1 : cap), size(0), data(new T[cap < 1 ? 1 : cap]) {}

    // deep copy
    DynamicArray(const DynamicArray& other) : capacity(other.capacity), size(other.size), data(new T[other.capacity]) {
        for (int i = 0; i < size; i++)
            data[i] = other.data[i];
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            T* fresh = new T[other.capacity];
            for (int i = 0; i < other.size; i++)
                fresh[i] = other.data[i];
            delete[] data;
            data = fresh;
            size = other.size;
            capacity = other.capacity;
        }
        return *this;
    }

    ~DynamicArray() { delete[] data; }

    void add(const T& item) {
        if (size == capacity)
            grow();
        data[size++] = item;
    }

    T& operator[](int i) {
        if (i < 0 || i >= size)
            throw InvalidPositionException("Index out of range.");
        return data[i];
    }

    const T& operator[](int i) const {
        if (i < 0 || i >= size)
            throw InvalidPositionException("Index out of range.");
        return data[i];
    }

    int getSize() const { return size; }
};

// ---------- Module 5: TileRack ----------
class TileRack {
private:
    DynamicArray<Tile> tiles;   // aggregation: rack holds tiles
    int capacity;
    int count;
public:
    TileRack(int cap = 7);
    TileRack(const TileRack& other);
    TileRack& operator=(const TileRack& other);

    void addTile(char letter, int pos);
    char removeTile(int pos);
    bool isFull() const;
    bool isEmpty() const;
    int getCount() const;
    string asWord() const;     // letters by position, '_' for missing ones
    void display() const;
    string operator+(const TileRack& other) const;   // both racks as one clue
};

// ---------- Module 3: characters ----------
class Character {
private:
    string characterName;
    string characterRole;
    string nationality;
    bool isCulprit;

    friend class GameEngine;
    friend ostream& operator<<(ostream& os, const Character& c);
public:
    Character(const string& n, const string& r, const string& nat);
    virtual ~Character() {}

    virtual void display() const = 0;   // every class prints itself
    virtual int getMinCredibility() const { return 0; }
    virtual Clue getClue() const { return Clue(); }
    virtual bool isInterviewed() const { return false; }
    virtual void markInterviewed() {}

    string getName() const { return characterName; }
    string getRole() const { return characterRole; }
    string getNationality() const { return nationality; }
};

class Victim : public Character {
private:
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;
    bool interviewed;
public:
    Victim(const string& n, const string& nat, char letter, int pos);
    void display() const override;
    int getMinCredibility() const override { return 80; }
    Clue getClue() const override { return Clue(letterClueChar, boardPosChar, clueRowChar); }
    bool isInterviewed() const override { return interviewed; }
    void markInterviewed() override { interviewed = true; }
};

class Suspect : public Character {
private:
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;
    bool interviewed;
public:
    Suspect(const string& n, const string& r, const string& nat, char letter, int pos);
    Clue getClue() const override { return Clue(letterClueChar, boardPosChar, clueRowChar); }
    bool isInterviewed() const override { return interviewed; }
    void markInterviewed() override { interviewed = true; }
};

// virtual inheritance so PA gets only one Suspect (diamond problem)
class BusinessRelations : virtual public Suspect {
public:
    BusinessRelations(const string& n, const string& r, const string& nat, char letter, int pos);
    void display() const override;
    int getMinCredibility() const override { return 50; }
};

class CloseRelations : virtual public Suspect {
public:
    CloseRelations(const string& n, const string& r, const string& nat, char letter, int pos);
    void display() const override;
    int getMinCredibility() const override { return 75; }
};

class HouseHelp : public Suspect {
public:
    HouseHelp(const string& n, const string& r, const string& nat, char letter, int pos);
    void display() const override;
};

class Partner : public BusinessRelations {
public:
    Partner(const string& n, const string& r, const string& nat, char letter, int pos);
};

class PA : public BusinessRelations, public CloseRelations {
public:
    PA(const string& n, const string& nat, char letter, int pos);
    void display() const override;
    int getMinCredibility() const override { return 35; }
};

class Child : public CloseRelations {
public:
    Child(const string& n, const string& nat, char letter, int pos);
    void display() const override;
};

class Cook : public HouseHelp {
public:
    Cook(const string& n, const string& nat, char letter, int pos);
    void display() const override;
};

class Guard : public HouseHelp {
public:
    Guard(const string& n, const string& nat, char letter, int pos);
    void display() const override;
};

class Servant : public HouseHelp {
public:
    Servant(const string& n, const string& nat, char letter, int pos);
    void display() const override;
};

class Detective : public Character {
private:
    int credibility;
    int turns;
    TileRack rack1;   // word 1 letters
    TileRack rack2;   // word 2 letters
public:
    Detective(const string& n = "Detective", int cred = 100);
    void display() const override;

    void collect(const Clue& c);
    void reduceCredibility(int amount);
    void addTurn() { turns++; }
    int getCredibility() const { return credibility; }
    int getTurns() const { return turns; }
    void showRack() const;
    string getCombinedClue() const;
};

// ---------- Module 4: Cottage and Scrabble ----------
class Cottage {
private:
    DynamicArray<Location> locations;   // aggregation
public:
    Cottage();
    Cottage(const Cottage& other);
    Cottage& operator=(const Cottage& other);
    ~Cottage();

    void addLocation(const Location& loc);
    int getLocationCount() const;
    bool isSearched(int index) const;
    void markSearched(int index);
    const Location& getLocation(int index) const;
    void displayLocations() const;
};

class Scrabble {
private:
    DynamicArray<Tile> row1;
    DynamicArray<Tile> row2;
    string target1;
    string target2;
    bool solved1;
    bool solved2;
public:
    static const int WORD1_LEN;
    static const int WORD2_LEN;

    Scrabble();
    Scrabble(const Scrabble& other);
    Scrabble& operator=(const Scrabble& other);

    void loadWords(const string& w1, const string& w2);
    void placeLetter(const Clue& c);
    bool isPlaced(const Clue& c) const;
    bool isRowFull(WordRow row) const;
    bool checkWord(WordRow row, const string& word) const;
    string getTarget(WordRow row) const;
    void markSolved(WordRow row);
    bool isSolved(WordRow row) const;
    bool bothSolved() const;
    Tile getTile(WordRow row, int index) const;   // for drawing the board
    int getLength(WordRow row) const;

    friend ostream& operator<<(ostream& os, const Scrabble& s);
};

// ---------- Module 6: leader board ----------
class LeaderBoard {
private:
    string fileName;
public:
    LeaderBoard(const string& file = "scoreBoard.txt");
    void addScore(const string& detective, const string& result, int cred, int turnsLeft, const string& culprit, const string& date) const;
    void display() const;
    int getRows(string rows[], int maxRows) const;   // raw table lines, for the window version
};

// ---------- helpers ----------
void initConsole();
void clearScreen();
void printBanner(const string& title);
string trim(const string& s);
string toUpper(const string& s);
string toStr(int n);
int toInt(const string& s);
string loadTextFile(const string& name);   // whole file as text (searches nearby folders)

#endif
