#ifndef HEIST_H
#define HEIST_H

#include <iostream>
#include <string>
using namespace std;

// Console colours (ANSI)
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

// Module 7: Exception Handling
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

// Module 8: Templates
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

// Helpers
void initConsole();
void clearScreen();
void printBanner(const string& title);
string trim(const string& s);
string toUpper(const string& s);
string toStr(int n);
int toInt(const string& s);

#endif
