//  THE LOCKER HEIST - A Detective Game backed by Principles of OOP
#ifndef HEIST_H
#define HEIST_H

#include <iostream>
#include <string>
using namespace std;

class GameEngine;   // forward declaration, needed for the friend class below

//  MODULE 1 : ENUMERATIONS			
enum GameState { Menu, Playing, Won, Lost, Exit };

// Enum MenuChoice utilizes names for every option of the Main Menu.
enum MenuChoice { NewGame = 1, ScoreBoardView, About, Rules, ExitGame };

// Enum WordRow utilizes two values to say which Scrabble row a letter belongs to.
enum WordRow { Word1, Word2 };


//  MODULE 1 : STRUCTURES
// Struct Tile utilizes a letter and a flag to represent one Scrabble slot.
struct Tile {
	char tileLetter;
	bool filled;
	Tile() : tileLetter(' '), filled(false) {}
	Tile(char l, bool f) : tileLetter(l), filled(f) {}
	friend ostream& operator<<(ostream& os, const Tile& t);
	friend istream& operator >> (istream& is, Tile& t);
};

// Struct Clue is the carrier that moves a letter + position from a Location or
// Character to the Scrabble board and to the TileRack.
struct Clue {
	char clueLetter;
	int cluePosition;
	WordRow clueRow;
	Clue() : clueLetter(' '), cluePosition(0), clueRow(Word1) {}
	Clue(char l, int p, WordRow r) : clueLetter(l), cluePosition(p), clueRow(r) {}
};

// Operator == utilizes letter, position and row to compare two clues.
bool operator==(const Clue& a, const Clue& b);

// Struct Location utilizes the data of one room of the cottage (Word 1 letter).
struct Location {
	string locName;
	char letterClueLoc;
	int boardPosLoc;
	WordRow locRow;
	bool locSearchFlag;
	Location() : locName(""), letterClueLoc(' '), boardPosLoc(0), locRow(Word1), locSearchFlag(false) {}
	Location(const string& n, char l, int p)
		: locName(n), letterClueLoc(l), boardPosLoc(p), locRow(Word1), locSearchFlag(false) {}
	friend ostream& operator<<(ostream& os, const Location& l);
	friend istream& operator >> (istream& is, Location& l);
};


//  MODULE 7 : EXCEPTION HANDLING
// ===== Class Begin: GameException =====
class GameException {
protected:
	string message;
public:
	GameException(const string& msg) : message("HEIST ERROR: " + msg) {}
	virtual ~GameException() {}
	virtual string getMessage() const { return message; }
	virtual string getType() const { return "GameException"; }
};

class InvalidInputException : public GameException {
public:
	InvalidInputException(const string& m) : GameException(m) {}
	string getType() const { return "InvalidInputException"; }
};
class InvalidWordException : public GameException {
public:
	InvalidWordException(const string& m) : GameException(m) {}
	string getType() const { return "InvalidWordException"; }
};
class WordCompleteException : public InvalidWordException {
public:
	WordCompleteException(const string& m) : InvalidWordException(m) {}
	string getType() const { return "WordCompleteException"; }
};
class InvalidPositionException : public GameException {
public:
	InvalidPositionException(const string& m) : GameException(m) {}
	string getType() const { return "InvalidPositionException"; }
};
class InvalidLetterException : public GameException {
public:
	InvalidLetterException(const string& m) : GameException(m) {}
	string getType() const { return "InvalidLetterException"; }
};
class SlotFilledException : public GameException {
public:
	SlotFilledException(const string& m) : GameException(m) {}
	string getType() const { return "SlotFilledException"; }
};
class RackFullException : public GameException {
public:
	RackFullException(const string& m) : GameException(m) {}
	string getType() const { return "RackFullException"; }
};
class RackEmptyException : public GameException {
public:
	RackEmptyException(const string& m) : GameException(m) {}
	string getType() const { return "RackEmptyException"; }
};
class FileException : public GameException {
public:
	FileException(const string& m) : GameException(m) {}
	string getType() const { return "FileException"; }
};
class LockedInterviewException : public GameException {
public:
	LockedInterviewException(const string& m) : GameException(m) {}
	string getType() const { return "LockedInterviewException"; }
};
class WrongAccusationException : public GameException {
public:
	WrongAccusationException(const string& m) : GameException(m) {}
	string getType() const { return "WrongAccusationException"; }
};

//  MODULE 8 : TEMPLATE  - generic dynamic array utilized by Cottage, Scrabble
// ===== Class Begin: DynamicArray<T> =====
template <typename T>
class DynamicArray {
private:
	T* data;
	int count;
	int capacity;

	// grow() utilizes a bigger heap block and copies old items into it.
	// The old block is released so no memory leak is left behind.
	void grow() {
		int newCap = capacity * 2;
		T* nd = new T[newCap];
		for (int i = 0; i < count; i++) nd[i] = data[i];
		delete[] data;
		data = nd;
		capacity = newCap;
	}

public:
	// Constructor utilizes the given capacity to allocate the first block.
	// A capacity below one is corrected to one.
	DynamicArray(int cap = 4) : data(NULL), count(0), capacity(cap > 0 ? cap : 1) {
		data = new T[capacity];
	}
	// Copy constructor utilizes a deep copy so two arrays never share memory.
	// Every element is copied into a fresh block.
	DynamicArray(const DynamicArray& other) : data(NULL), count(other.count), capacity(other.capacity) {
		data = new T[capacity];
		for (int i = 0; i < count; i++) data[i] = other.data[i];
	}
	// Assignment operator utilizes a deep copy and guards against self-assignment.
	// The new block is built first, then the old block is freed.
	DynamicArray& operator=(const DynamicArray& other) {
		if (this != &other) {
			T* nd = new T[other.capacity];
			for (int i = 0; i < other.count; i++) nd[i] = other.data[i];
			delete[] data;
			data = nd;
			count = other.count;
			capacity = other.capacity;
		}
		return *this;
	}
	// Destructor utilizes delete[] to free the heap block.
	~DynamicArray() { delete[] data; }

	// push_back() utilizes grow() when full and appends one item at the end.
	void push_back(const T& v) {
		if (count == capacity) grow();
		data[count++] = v;
	}
	// resizeFilled() utilizes default objects T() to make exactly n usable slots.
	void resizeFilled(int n) {
		while (capacity < n) grow();
		for (int i = count; i < n; i++) data[i] = T();
		count = n;
	}
	// clear() utilizes a simple counter reset; the block is kept for reuse.
	void clear() { count = 0; }
	int size() const { return count; }
	bool isEmpty() const { return count == 0; }

	// operator[] utilizes bounds checking and throws InvalidPositionException.
	// This stops silent memory corruption from a wrong index.
	T& operator[](int i) {
		if (i < 0 || i >= count) throw InvalidPositionException("Array index out of range.");
		return data[i];
	}
	const T& operator[](int i) const {
		if (i < 0 || i >= count) throw InvalidPositionException("Array index out of range.");
		return data[i];
	}
};


//  MODULE 5 : CLUE SYSTEM - TileRack
// ===== Class Begin: TileRack =====
// TileRack owns a dynamic Tile array. The index of a tile is (position - 1).

class TileRack {
private:
	DynamicArray<Tile> tiles;   // Module 8 template (raw DMA logic is commented in heist.cpp)
	int capacity;
	int count;
public:
	TileRack(int cap = 8);
	TileRack(const TileRack& other);
	TileRack& operator=(const TileRack& other);
	~TileRack();

	void addTile(const Clue& c);       // store a collected letter
	char removeLetter(int pos);        // remove a letter from the rack
	int getCount() const { return count; }
	int getCapacity() const { return capacity; }
	bool isFull() const { return count == capacity; }
	bool isEmpty() const { return count == 0; }
	void display() const;              // prints letter(position) pairs
	string toString() const;           // letters in position order, '_' = empty
	string operator+(const TileRack& other) const;   // Module 11: merge two racks with a space
};

//  MODULE 4 : GAME BOARDS - Scrabble
// ===== Class Begin: Scrabble =====
// Scrabble holds a jagged grid: row 1 = 7 slots (Word 1), row 2 = 8 slots (Word 2).
class Scrabble {
private:
	DynamicArray<Tile> row1;
	DynamicArray<Tile> row2;
	string target1;
	string target2;
	DynamicArray<Tile>& getRow(WordRow r);
	const DynamicArray<Tile>& getRow(WordRow r) const;
public:
	static const int WORD1_LEN = 7;
	static const int WORD2_LEN = 8;

	Scrabble();
	Scrabble(const Scrabble& other);
	Scrabble& operator=(const Scrabble& other);
	~Scrabble();

	void loadTargets(const string& w1, const string& w2);
	void placeLetter(const Clue& c);                   // place + reveal a letter
	bool isRowComplete(WordRow r) const;
	string getRowWord(WordRow r) const;
	bool checkWord(WordRow r, const string& guess) const;
	int rowLength(WordRow r) const;
	void display() const;

	friend ostream& operator<<(ostream& os, const Scrabble& s);
	friend istream& operator >> (istream& is, Scrabble& s);
};

// ===== Class Begin: Cottage =====
// Cottage owns the seven Location structs (aggregation with the Location array).
class Cottage {
private:
	DynamicArray<Location> LocCache;   // the array of Location
public:
	static const int LOCATION_COUNT = 7;

	Cottage();
	Cottage(const Cottage& other);
	Cottage& operator=(const Cottage& other);
	~Cottage();

	void addLocation(const Location& loc);
	int getLocationCount() const { return LocCache.size(); }
	bool isSearched(int idx) const;
	Clue peekLocation(int idx) const;   // read the clue without marking
	void markSearched(int idx);
	string getLocationName(int idx) const;
	void displayLocations() const;
};

//  MODULE 3 : CHARACTER HIERARCHY
// ===== Class Begin: Character =====
// Abstract base class: display() is pure virtual and overridden by all leaves.
class Character {
protected:
	string characterName;
	string characterRole;
	string nationality;
	bool isCulprit;
	bool interviewed;
	friend class GameEngine;    // Module 11: GameEngine is friend class of Character
	friend ostream& operator<<(ostream& os, const Character& c);
	friend istream& operator >> (istream& is, Character& c);
public:
	Character(const string& name, const string& role, const string& nat);
	virtual ~Character();

	virtual void display() const = 0;                       // pure virtual
	virtual Clue getClue() const { return Clue(); }          // letter this person gives
	virtual int requiredCredibility() const { return 0; }    // interview threshold
	bool canBeInterviewed(int credibility) const { return credibility >= requiredCredibility(); }

	string getName() const { return characterName; }
	string getRole() const { return characterRole; }
	string getNationality() const { return nationality; }
	bool getIsCulprit() const { return isCulprit; }
	void setIsCulprit(bool v) { isCulprit = v; }
	bool hasBeenInterviewed() const { return interviewed; }
};

// ===== Class Begin: Victim =====
// Victim is the French Business Owner: interrogated but not a suspect.
class Victim : public Character {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	Victim(const string& name, const string& role, const string& nat, char letter, int pos);
	~Victim();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
	int requiredCredibility() const { return 80; }
};

// ===== Class Begin: Detective =====
// Detective is the player. The GameEngine increments turns; Detective stores them.
class Detective : public Character {
private:
	int credibility;
	int turns;
	TileRack* rack1;        // association: racks are owned by GameEngine
	TileRack* rack2;
	bool word1Solved;
	bool word2Solved;
public:
	Detective(const string& name, const string& nat, int startCredibility);
	~Detective();
	void display() const;
	void attachRacks(TileRack* r1, TileRack* r2);
	TileRack* getRack(WordRow r);
	void loseCredibility(int amount);
	void useTurn() { turns++; }
	int getCredibility() const { return credibility; }
	int getTurns() const { return turns; }
	bool isSolved(WordRow r) const { return r == Word1 ? word1Solved : word2Solved; }
	void setSolved(WordRow r) { if (r == Word1) word1Solved = true; else word2Solved = true; }
};

// ===== Class Begin: Suspect =====
// Suspect is the abstract parent of the three suspect groups.
class Suspect : public Character {
public:
	Suspect(const string& name, const string& role, const string& nat);
	virtual ~Suspect();
};

// ===== Class Begin: BusinessRelations =====
// Virtual inheritance from Suspect solves the diamond problem for PA.
class BusinessRelations : public virtual Suspect {
public:
	BusinessRelations(const string& name, const string& role, const string& nat);
	virtual ~BusinessRelations();
	int requiredCredibility() const { return 50; }
};

// ===== Class Begin: CloseRelations =====
class CloseRelations : public virtual Suspect {
public:
	CloseRelations(const string& name, const string& role, const string& nat);
	virtual ~CloseRelations();
	int requiredCredibility() const { return 75; }
};

// ===== Class Begin: HouseHelp =====
// House help can be interviewed at any time (threshold 0).
class HouseHelp : public Suspect {
public:
	HouseHelp(const string& name, const string& role, const string& nat);
	virtual ~HouseHelp();
};

// ===== Class Begin: Partner =====
// Partner_1 and Partner_2 are objects of this one class.
class Partner : public BusinessRelations {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	Partner(const string& name, const string& role, const string& nat, char letter, int pos);
	~Partner();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
};

// ===== Class Begin: PA =====
// PA inherits from BusinessRelations AND CloseRelations (diamond, solved virtually).
class PA : public BusinessRelations, public CloseRelations {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	PA(const string& name, const string& role, const string& nat, char letter, int pos);
	~PA();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
	int requiredCredibility() const { return 35; }   // resolves the ambiguity (50 vs 75)
};

// ===== Class Begin: Cook =====
class Cook : public HouseHelp {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	Cook(const string& name, const string& role, const string& nat, char letter, int pos);
	~Cook();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
};

// ===== Class Begin: Guard =====
class Guard : public HouseHelp {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	Guard(const string& name, const string& role, const string& nat, char letter, int pos);
	~Guard();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
};

// ===== Class Begin: Servant =====
class Servant : public HouseHelp {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	Servant(const string& name, const string& role, const string& nat, char letter, int pos);
	~Servant();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
};

// ===== Class Begin: OwnersChild =====
// The teenage child (age 15-19) is panicked and needs credibility >= 75.
class OwnersChild : public CloseRelations {
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;
public:
	OwnersChild(const string& name, const string& role, const string& nat, char letter, int pos);
	~OwnersChild();
	void display() const;
	Clue getClue() const { return Clue(letterClueChar, boardPosChar, clueRowChar); }
};

//  MODULE 6 : LEADER / SCORE BOARD
// ===== Class Begin: LeaderScoreBoard =====
// Appends results to leader/scoreBoard.txt and prints all previous scores.
class LeaderScoreBoard {
private:
	string filePath;
	void ensureFolder() const;
	void ensureFile() const;
public:
	LeaderScoreBoard(const string& path = "leader/scoreBoard.txt");
	void addScore(const string& detective, const string& result, int credibility,
		int turnsLeft, const string& culprit);
	void display() const;
};

//  MODULE 12 : SINGLETON GAME ENGINE
//  Composition : GameEngine owns Detective, Cottage, Scrabble, TileRack(s),
//                and the cast of Characters.
//  Association : GameEngine uses (does not own) the LeaderScoreBoard.
//  Dependency  : GameEngine throws GameException objects.
// ===== Class Begin: GameEngine =====

class GameEngine {
private:
	static GameEngine* instance;

	GameState state;
	bool initialized;
	bool titleShown;
	bool quitFlag;
	string endReason;

	// Composition (owned objects)
	Detective* detective;
	Cottage* cottage;
	Scrabble* scrabble;
	TileRack* rack1;
	TileRack* rack2;
	DynamicArray<Character*> cast;     // victim + seven suspects (owned)

									   // Association (not owned)
	LeaderScoreBoard* scoreBoard;

	// Rules (loaded from rules.txt, defaults otherwise)
	int maxTurns;
	int startCredibility;
	int wrongTurnPenalty;
	int wrongWordPenalty;

	// Clue profiles (clue.txt) and the chosen culprit
	string clueRoles[7];
	string clueWord1[7];
	string clueWord2[7];
	int culpritIndex;
	string culpritRole, culpritName, culpritNationality;
	string word1, word2;

	// Singleton: private constructor, copying disabled
	GameEngine();
	GameEngine(const GameEngine&);
	GameEngine& operator=(const GameEngine&);

	// ---- file handling ----
	void loadRules();
	void loadClues();
	void loadLocations();
	void loadCharacters();
	void verifyData();
	Character* createCharacter(const string& name, const string& role, const string& nat,
		char letter, int pos);
	// ---- UI helpers ----
	string readLine(const string& prompt);
	int readInt(const string& prompt, int lo, int hi);
	bool readYesNo(const string& prompt);
	string askDetectiveName();
	void clearScreen() const;
	void pause();
	void showTitle();
	void showMainMenu() const;
	void showAbout();
	void showRules() const;
	void showStatus() const;
	void showGameMenu() const;
	// ---- game flow ----
	void mainMenuStep();
	void startNewGame();
	void gameTurn();
	void visitLocation();
	void interviewPerson();
	void viewBoard();
	void formWord();
	void accuseSuspect();
	void quitGame();
	void applyWrongTurn();
	void checkEndConditions();
	void revealCulprit() const;
	void finishGame();
	void cleanupGame();
public:
	~GameEngine();
	static GameEngine& getInstance();
	static void destroyInstance();
	void attachScoreBoard(LeaderScoreBoard* board) { scoreBoard = board; }
	void run();
};

#endif