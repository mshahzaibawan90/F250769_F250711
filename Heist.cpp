#define _CRT_SECURE_NO_WARNINGS   // silences other MSVC deprecation warnings
#include "heist.h"
#include <fstream>
#include <cstdlib>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#endif

// trimStr() utilizes a manual scan to remove spaces, tabs and line endings.
// It is utilized for every line read from a text file.
static string trimStr(const string& s) {
	int a = 0, b = (int)s.length() - 1;
	while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
	while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b--;
	return s.substr(a, b - a + 1);
}

// toUpperChar() utilizes ASCII arithmetic to convert one letter to capital.
static char toUpperChar(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }

// toUpperStr() utilizes toUpperChar() on every character of the string.
static string toUpperStr(string s) {
	for (int i = 0; i < (int)s.length(); i++) s[i] = toUpperChar(s[i]);
	return s;
}

// isAlphaChar() utilizes range checks to test for a letter A-Z.
static bool isAlphaChar(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

// parseInt() utilizes manual digit scanning; returns false for non numbers.
static bool parseInt(const string& s, int& out) {
	if (s.empty() || s.length() > 9) return false;
	int i = 0;
	bool neg = false;
	if (s[0] == '-') { neg = true; i = 1; if (s.length() == 1) return false; }
	int v = 0;
	for (; i < (int)s.length(); i++) {
		if (s[i] < '0' || s[i] > '9') return false;
		v = v * 10 + (s[i] - '0');
	}
	out = neg ? -v : v;
	return true;
}

// intToString() utilizes repeated division to turn a number into text.
static string intToString(int v) {
	if (v == 0) return "0";
	bool neg = v < 0;
	if (neg) v = -v;
	string r = "";
	while (v > 0) { r = string(1, (char)('0' + v % 10)) + r; v /= 10; }
	return neg ? "-" + r : r;
}

// twoDigits() utilizes a leading zero so numbers like 5 become 05.
static string twoDigits(int v) { return v < 10 ? "0" + intToString(v) : intToString(v); }

// splitLine() utilizes a separator char to cut a line into parts.
// It returns maxParts + 1 when the line has too many parts (corrupt data).
static int splitLine(const string& line, char sep, string parts[], int maxParts) {
	int n = 0;
	string cur = "";
	for (int i = 0; i <= (int)line.length(); i++) {
		if (i == (int)line.length() || line[i] == sep) {
			if (n >= maxParts) return maxParts + 1;
			parts[n++] = trimStr(cur);
			cur = "";
		}
		else cur += line[i];
	}
	return n;
}

// prettyName() utilizes a loop to show Bedroom_1 as "Bedroom 1" on screen.
static string prettyName(const string& s) {
	string r = s;
	for (int i = 0; i < (int)r.length(); i++) if (r[i] == '_') r[i] = ' ';
	return r;
}

// padRight() utilizes spaces so table columns line up neatly.
static string padRight(const string& s, int w) {
	string r = s;
	while ((int)r.length() < w) r += ' ';
	return r;
}

// todayDate() utilizes <ctime> to produce a dd-mm-yy date for the score board.
static string todayDate() {
	time_t t = time(NULL);
	struct tm tmv;
#ifdef _MSC_VER
	localtime_s(&tmv, &t);      // safe version required by Visual Studio
#else
	localtime_r(&t, &tmv);      // thread-safe version for g++/clang
#endif
	char buf[16];
	strftime(buf, sizeof(buf), "%d-%m-%y", &tmv);
	return string(buf);
}

// readLines() utilizes ifstream to load all non blank lines of a text file.
// A missing or empty file throws FileException (file is "not found / corrupted").
static void readLines(const string& path, DynamicArray<string>& lines) {
	ifstream in(path.c_str());
	if (!in) throw FileException("File '" + path + "' was not found.");
	string line;
	while (getline(in, line)) {
		line = trimStr(line);
		if (!line.empty()) lines.push_back(line);
	}
	if (lines.isEmpty()) throw FileException("File '" + path + "' is empty or corrupted.");
}

// fancy console box helpers 
static const int BOX_W = 56;
static void spaces(int n) { for (int i = 0; i < n; i++) cout << ' '; }
static void boxTop() { cout << "╔"; for (int i = 0; i < BOX_W; i++) cout << "═"; cout << "╗\n"; }
static void boxMid() { cout << "╠"; for (int i = 0; i < BOX_W; i++) cout << "═"; cout << "╣\n"; }
static void boxBottom() { cout << "╚"; for (int i = 0; i < BOX_W; i++) cout << "═"; cout << "╝\n"; }
// boxLine() utilizes padding so the right border stays aligned.
static void boxLine(const string& t) {
	cout << "║ " << t;
	spaces(BOX_W - 1 - (int)t.length());
	cout << "║\n";
}
// boxTitle() utilizes centered text inside the box.
static void boxTitle(const string& t) {
	int total = BOX_W - (int)t.length();
	int left = total / 2;
	cout << "║";
	spaces(left);
	cout << t;
	spaces(total - left);
	cout << "║\n";
}

//  STRUCT OPERATORS (friend functions of Tile, Clue, Location)
// Insertion operator utilizes [L] for a filled tile and [ ] for an empty one.
ostream& operator<<(ostream& os, const Tile& t) {
	os << "[" << (t.filled ? t.tileLetter : ' ') << "]";
	return os;
}
// Extraction operator utilizes one typed letter and marks the tile as filled.
istream& operator >> (istream& is, Tile& t) {
	char c;
	if (is >> c) { t.tileLetter = toUpperChar(c); t.filled = true; }
	return is;
}
// Equality utilizes all three fields so only an identical clue compares equal.
bool operator==(const Clue& a, const Clue& b) {
	return a.clueLetter == b.clueLetter && a.cluePosition == b.cluePosition && a.clueRow == b.clueRow;
}
// Insertion operator for Location utilizes name and searched status.
ostream& operator<<(ostream& os, const Location& l) {
	os << prettyName(l.locName) << " - " << (l.locSearchFlag ? "Searched" : "NOT Searched");
	return os;
}
// Extraction operator for Location utilizes name, letter and position tokens.
istream& operator >> (istream& is, Location& l) {
	is >> l.locName >> l.letterClueLoc >> l.boardPosLoc;
	return is;
}


//  TileRack
// Class Begin: TileRack 

// Constructor utilizes the capacity to build capacity empty slots.
// Earlier raw DMA logic is kept below as a comment (Module 8 requirement).
TileRack::TileRack(int cap) : tiles(cap > 0 ? cap : 1), capacity(cap > 0 ? cap : 1), count(0) {
	tiles.resizeFilled(capacity);
	/* earlier raw DMA logic:
	Tile* slots = new Tile[capacity];
	for (int i = 0; i < capacity; i++) slots[i] = Tile(); */
}
// Copy constructor utilizes the deep copy of DynamicArray.
// Both racks stay independent afterwards.
TileRack::TileRack(const TileRack& other) : tiles(other.tiles), capacity(other.capacity), count(other.count) {}
// Assignment operator utilizes member wise deep copy with a self check.
// The array's own operator= does the heap work.
TileRack& TileRack::operator=(const TileRack& other) {
	if (this != &other) { tiles = other.tiles; capacity = other.capacity; count = other.count; }
	return *this;
}
// Destructor: DynamicArray frees its own memory (raw version: delete[] slots;).
TileRack::~TileRack() {}

// addTile() utilizes the clue position as slot index and validates it.
// Throws RackFullException, InvalidPositionException or SlotFilledException.
void TileRack::addTile(const Clue& c) {
	if (count >= capacity) throw RackFullException("The rack is full.");
	if (c.cluePosition < 1 || c.cluePosition > capacity)
		throw InvalidPositionException("Rack position " + intToString(c.cluePosition) + " is invalid.");
	if (tiles[c.cluePosition - 1].filled)
		throw SlotFilledException("Rack slot " + intToString(c.cluePosition) + " already holds a letter.");
	tiles[c.cluePosition - 1] = Tile(c.clueLetter, true);
	count++;
}
// removeLetter() utilizes the position to empty one slot and return its letter.
// Throws RackEmptyException when nothing is stored.
char TileRack::removeLetter(int pos) {
	if (count == 0) throw RackEmptyException("The rack is empty.");
	if (pos < 1 || pos > capacity) throw InvalidPositionException("Rack position is invalid.");
	if (!tiles[pos - 1].filled) throw InvalidPositionException("No letter at that rack position.");
	char ch = tiles[pos - 1].tileLetter;
	tiles[pos - 1] = Tile();
	count--;
	return ch;
}
// display() utilizes letter(position) pairs, or "(empty)" for a blank rack.
void TileRack::display() const {
	if (count == 0) { cout << "(empty)"; return; }
	for (int i = 0; i < capacity; i++)
		if (tiles[i].filled) cout << tiles[i].tileLetter << "(" << (i + 1) << ") ";
}
// toString() utilizes '_' for empty slots so the shape of the word is visible.
string TileRack::toString() const {
	string r = "";
	for (int i = 0; i < capacity; i++) r += tiles[i].filled ? tiles[i].tileLetter : '_';
	return r;
}
// operator+ utilizes both racks and a space between them as one combined clue.
string TileRack::operator+(const TileRack& other) const { return toString() + " " + other.toString(); }


//  Scrabble
// Class Begin: Scrabble 
const int Scrabble::WORD1_LEN;
const int Scrabble::WORD2_LEN;

// Constructor utilizes a jagged layout: 7 slots in row 1 and 8 slots in row 2.
// Earlier raw DMA logic is kept as a comment.
Scrabble::Scrabble() : row1(WORD1_LEN), row2(WORD2_LEN), target1(""), target2("") {
	row1.resizeFilled(WORD1_LEN);
	row2.resizeFilled(WORD2_LEN);
	/* earlier raw DMA logic (jagged array):
	Tile** grid = new Tile*[2];
	grid[0] = new Tile[7];
	grid[1] = new Tile[8]; */
}
// Copy constructor utilizes deep copies of both rows and both target words.
Scrabble::Scrabble(const Scrabble& o) : row1(o.row1), row2(o.row2), target1(o.target1), target2(o.target2) {}
// Assignment operator utilizes deep copies with a self-assignment guard.
Scrabble& Scrabble::operator=(const Scrabble& o) {
	if (this != &o) { row1 = o.row1; row2 = o.row2; target1 = o.target1; target2 = o.target2; }
	return *this;
}
// Destructor: nothing to free manually (raw version: delete[] grid[0]; delete[] grid[1]; delete[] grid;).
Scrabble::~Scrabble() {}

// getRow() utilizes the WordRow enum to select the correct row.
DynamicArray<Tile>& Scrabble::getRow(WordRow r) { return r == Word1 ? row1 : row2; }
const DynamicArray<Tile>& Scrabble::getRow(WordRow r) const { return r == Word1 ? row1 : row2; }
// rowLength() utilizes the static const lengths 7 and 8.
int Scrabble::rowLength(WordRow r) const { return r == Word1 ? WORD1_LEN : WORD2_LEN; }

// loadTargets() utilizes clue.txt words as the secret answer and clears the grid.
// Throws InvalidWordException when a length is wrong.
void Scrabble::loadTargets(const string& w1, const string& w2) {
	if ((int)w1.length() != WORD1_LEN || (int)w2.length() != WORD2_LEN)
		throw InvalidWordException("Word lengths must be 7 and 8.");
	target1 = toUpperStr(w1);
	target2 = toUpperStr(w2);
	row1.clear(); row2.clear();
	row1.resizeFilled(WORD1_LEN);
	row2.resizeFilled(WORD2_LEN);
}
// placeLetter() utilizes three checks: word completion, position and filled slot.
// It also utilizes operator== to confirm that the letter is the right one.
void Scrabble::placeLetter(const Clue& c) {
	int len = rowLength(c.clueRow);
	if (isRowComplete(c.clueRow)) throw WordCompleteException("This word row is already complete.");
	if (c.cluePosition < 1 || c.cluePosition > len)
		throw InvalidPositionException("Board position " + intToString(c.cluePosition) + " does not exist.");
	DynamicArray<Tile>& row = getRow(c.clueRow);
	if (row[c.cluePosition - 1].filled)
		throw SlotFilledException("Board slot " + intToString(c.cluePosition) + " is already filled.");
	const string& target = (c.clueRow == Word1) ? target1 : target2;
	Clue expected(target[c.cluePosition - 1], c.cluePosition, c.clueRow);
	if (!(c == expected)) throw InvalidLetterException("Wrong letter for that board position.");
	row[c.cluePosition - 1] = Tile(c.clueLetter, true);
}
// isRowComplete() utilizes a scan: true only when every slot is filled.
bool Scrabble::isRowComplete(WordRow r) const {
	const DynamicArray<Tile>& row = getRow(r);
	for (int i = 0; i < row.size(); i++) if (!row[i].filled) return false;
	return true;
}
// getRowWord() utilizes '_' for empty slots and letters for filled ones.
string Scrabble::getRowWord(WordRow r) const {
	const DynamicArray<Tile>& row = getRow(r);
	string s = "";
	for (int i = 0; i < row.size(); i++) s += row[i].filled ? row[i].tileLetter : '_';
	return s;
}
// checkWord() utilizes a case-insensitive compare; the row must be complete.
bool Scrabble::checkWord(WordRow r, const string& guess) const {
	return isRowComplete(r) && toUpperStr(guess) == getRowWord(r);
}
// display() utilizes the insertion operator to print both rows.
void Scrabble::display() const { cout << *this; }

// Insertion operator utilizes one tile at a time and a COMPLETE marker.
ostream& operator<<(ostream& os, const Scrabble& s) {
	os << " Word 1: ";
	for (int i = 0; i < s.row1.size(); i++) os << s.row1[i] << " ";
	if (s.isRowComplete(Word1)) os << " => COMPLETE";
	os << "\n Word 2: ";
	for (int i = 0; i < s.row2.size(); i++) os << s.row2[i] << " ";
	if (s.isRowComplete(Word2)) os << " => COMPLETE";
	os << "\n";
	return os;
}
// Extraction operator utilizes two typed words as the new target words.
istream& operator >> (istream& is, Scrabble& s) {
	string a, b;
	if (is >> a >> b) s.loadTargets(a, b);
	return is;
}


//  Cottage
// Class Begin: Cottage 

const int Cottage::LOCATION_COUNT;

// Constructor utilizes an empty DynamicArray<Location> named LocCache.
// Earlier raw DMA logic is kept as a comment.
Cottage::Cottage() : LocCache(LOCATION_COUNT) {
	/* earlier raw DMA logic:
	Location* LocCache = new Location[7];  int locCount = 0; */
}
// Copy constructor utilizes a deep copy of the Location array.
Cottage::Cottage(const Cottage& o) : LocCache(o.LocCache) {}
// Assignment operator utilizes a deep copy with a self check.
Cottage& Cottage::operator=(const Cottage& o) {
	if (this != &o) LocCache = o.LocCache;
	return *this;
}
// Destructor utilizes DynamicArray's destructor (raw version: delete[] LocCache;).
Cottage::~Cottage() {}

// addLocation() utilizes a limit of seven locations.
void Cottage::addLocation(const Location& loc) {
	if (LocCache.size() >= LOCATION_COUNT) throw InvalidPositionException("The cottage has only 7 locations.");
	LocCache.push_back(loc);
}
// isSearched() utilizes the locSearchFlag of the chosen location.
bool Cottage::isSearched(int idx) const { return LocCache[idx].locSearchFlag; }
// peekLocation() utilizes a Clue carrier to hand the letter to Scrabble.
Clue Cottage::peekLocation(int idx) const {
	const Location& l = LocCache[idx];
	return Clue(l.letterClueLoc, l.boardPosLoc, l.locRow);
}
// markSearched() utilizes the flag so repeated visits can be detected.
void Cottage::markSearched(int idx) { LocCache[idx].locSearchFlag = true; }
// getLocationName() utilizes a bounds-checked access to the array.
string Cottage::getLocationName(int idx) const { return prettyName(LocCache[idx].locName); }
// displayLocations() utilizes a fancy box with the searched status of each room.
void Cottage::displayLocations() const {
	cout << "\n";
	boxTop();
	boxTitle("LOCATION MENU");
	boxMid();
	for (int i = 0; i < LocCache.size(); i++) {
		string line = "[" + intToString(i + 1) + "] " + padRight(prettyName(LocCache[i].locName), 14) + " - " +
			(LocCache[i].locSearchFlag ? "Searched" : "NOT Searched");
		boxLine(line);
	}
	boxLine("[0] Back");
	boxBottom();
}


//  Character hierarchy
// Class Begin: Character 
// Constructor utilizes the three common attributes; flags start as false.
Character::Character(const string& name, const string& role, const string& nat)
	: characterName(name), characterRole(role), nationality(nat), isCulprit(false), interviewed(false) {}
// Virtual destructor utilizes dynamic binding so deleting via Character* is safe.
Character::~Character() {}
// Insertion operator utilizes name, role and nationality.
ostream& operator<<(ostream& os, const Character& c) {
	os << c.characterName << " (" << c.characterRole << ", " << c.nationality << ")";
	return os;
}
// Extraction operator utilizes a typed name and nationality.
istream& operator >> (istream& is, Character& c) {
	is >> c.characterName >> c.nationality;
	return is;
}

// Class Begin: Victim 
// Constructor utilizes the file data for the Word 2 letter of the Business Owner.
Victim::Victim(const string& name, const string& role, const string& nat, char letter, int pos)
	: Character(name, role, nat), clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
Victim::~Victim() {}
// display() utilizes a short description of the victim (polymorphic override).
void Victim::display() const {
	cout << "  " << characterName << " - Business Owner (Victim), " << nationality << "\n";
}

// Class Begin: Detective 
// Constructor utilizes the player name and starting credibility.
Detective::Detective(const string& name, const string& nat, int startCredibility)
	: Character(name, "Detective", nat), credibility(startCredibility), turns(0),
	rack1(NULL), rack2(NULL), word1Solved(false), word2Solved(false) {}
// Destructor does not free racks because GameEngine owns them (association).
Detective::~Detective() {}
// display() utilizes the detective's live statistics.
void Detective::display() const {
	cout << "  Detective " << characterName << " (" << nationality << ") | Credibility: "
		<< credibility << " | Turns: " << turns << "\n";
}
// attachRacks() utilizes pointers to racks that are owned by GameEngine.
void Detective::attachRacks(TileRack* r1, TileRack* r2) { rack1 = r1; rack2 = r2; }
// getRack() utilizes the WordRow enum to return the matching rack.
TileRack* Detective::getRack(WordRow r) { return r == Word1 ? rack1 : rack2; }
// loseCredibility() utilizes a floor at zero so the value never goes negative.
void Detective::loseCredibility(int amount) {
	credibility -= amount;
	if (credibility < 0) credibility = 0;
}

// ===== Class Begin: Suspect =====
Suspect::Suspect(const string& name, const string& role, const string& nat) : Character(name, role, nat) {}
Suspect::~Suspect() {}

// ===== Class Begin: BusinessRelations / CloseRelations / HouseHelp =====
BusinessRelations::BusinessRelations(const string& n, const string& r, const string& nat) : Suspect(n, r, nat) {}
BusinessRelations::~BusinessRelations() {}
CloseRelations::CloseRelations(const string& n, const string& r, const string& nat) : Suspect(n, r, nat) {}
CloseRelations::~CloseRelations() {}
HouseHelp::HouseHelp(const string& n, const string& r, const string& nat) : Suspect(n, r, nat) {}
HouseHelp::~HouseHelp() {}

// ===== Class Begin: Partner =====
// Virtual base Suspect must be initialized by the most derived class.
Partner::Partner(const string& name, const string& role, const string& nat, char letter, int pos)
	: Suspect(name, role, nat), BusinessRelations(name, role, nat),
	clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
Partner::~Partner() {}
// display() utilizes the business partner description.
void Partner::display() const {
	cout << "  " << characterName << " - Business Partner (" << characterRole << "), " << nationality << "\n";
}

// ===== Class Begin: PA =====
// PA utilizes virtual inheritance: only one Suspect/Character sub-object exists.
PA::PA(const string& name, const string& role, const string& nat, char letter, int pos)
	: Suspect(name, role, nat), BusinessRelations(name, role, nat), CloseRelations(name, role, nat),
	clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
PA::~PA() {}
// display() utilizes the PA description (the Owner's right hand).
void PA::display() const {
	cout << "  " << characterName << " - Personal Assistant, right hand of the Owner, " << nationality << "\n";
}

// ===== Class Begin: Cook =====
Cook::Cook(const string& name, const string& role, const string& nat, char letter, int pos)
	: HouseHelp(name, role, nat),
	clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
Cook::~Cook() {}
// display() utilizes the cook description.
void Cook::display() const { cout << "  " << characterName << " - House Cook, " << nationality << "\n"; }

// ===== Class Begin: Guard =====
Guard::Guard(const string& name, const string& role, const string& nat, char letter, int pos)
	: HouseHelp(name, role, nat),
	clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
Guard::~Guard() {}
// display() utilizes the guard description.
void Guard::display() const { cout << "  " << characterName << " - Security Guard, " << nationality << "\n"; }

// ===== Class Begin: Servant =====
Servant::Servant(const string& name, const string& role, const string& nat, char letter, int pos)
	: HouseHelp(name, role, nat),
	clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
Servant::~Servant() {}
// display() utilizes the servant description.
void Servant::display() const { cout << "  " << characterName << " - Servant, " << nationality << "\n"; }

// ===== Class Begin: OwnersChild =====
OwnersChild::OwnersChild(const string& name, const string& role, const string& nat, char letter, int pos)
	: Suspect(name, role, nat), CloseRelations(name, role, nat),
	clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {}
OwnersChild::~OwnersChild() {}
// display() utilizes the child description (teenager, panicked).
void OwnersChild::display() const {
	cout << "  " << characterName << " - Owner's Child (15-19, panicked), " << nationality << "\n";
}

// ============================================================================
//  LeaderScoreBoard
// ============================================================================
// ===== Class Begin: LeaderScoreBoard =====
// Constructor utilizes the file path and prepares the folder and file.
LeaderScoreBoard::LeaderScoreBoard(const string& path) : filePath(path) {
	ensureFolder();
	ensureFile();
}
// ensureFolder() utilizes the OS shell to create the 'leader' folder if missing.
void LeaderScoreBoard::ensureFolder() const {
#ifdef _WIN32
	system("mkdir leader >nul 2>&1");
#else
	system("mkdir -p leader");
#endif
}
// ensureFile() utilizes a header line when the score file does not exist yet.
void LeaderScoreBoard::ensureFile() const {
	ifstream test(filePath.c_str());
	if (test) return;
	ofstream out(filePath.c_str());
	if (out) out << "Detective|Result|Credibility|Turns_Left|Culprit|Date\n";
}
// addScore() utilizes append mode to write one result line.
// Throws FileException if the file cannot be opened.
void LeaderScoreBoard::addScore(const string& detective, const string& result, int credibility,
	int turnsLeft, const string& culprit) {
	ensureFile();
	ofstream out(filePath.c_str(), ios::app);
	if (!out) throw FileException("Cannot write to '" + filePath + "'.");
	out << detective << "|" << result << "|" << credibility << "|" << twoDigits(turnsLeft) << "|"
		<< culprit << "|" << todayDate() << "\n";
}
// display() utilizes the stored lines as a neat table and validates every line.
// A wrong number of columns throws FileException (corrupted file).
void LeaderScoreBoard::display() const {
	DynamicArray<string> lines;
	readLines(filePath, lines);
	string parts[7];
	if (splitLine(lines[0], '|', parts, 6) != 6 || parts[0] != "Detective")
		throw FileException("Score board header is corrupted.");
	cout << "\n";
	boxTop();
	boxTitle("LEADER / SCORE BOARD");
	boxMid();
	boxLine(padRight("Detective", 15) + padRight("Result", 7) + padRight("Cred", 6) +
		padRight("Left", 6) + padRight("Culprit", 11) + "Date");
	boxMid();
	if (lines.size() == 1) boxLine("No games have been played yet.");
	for (int i = 1; i < lines.size(); i++) {
		if (splitLine(lines[i], '|', parts, 6) != 6)
			throw FileException("Score board line " + intToString(i + 1) + " is corrupted.");
		boxLine(padRight(parts[0], 15) + padRight(parts[1], 7) + padRight(parts[2], 6) +
			padRight(parts[3], 6) + padRight(parts[4], 11) + parts[5]);
	}
	boxBottom();
}


//  GameEngine (Singleton)
// ===== Class Begin: GameEngine =====
GameEngine* GameEngine::instance = NULL;

// Constructor (private) utilizes default rules and seeds the random generator.
GameEngine::GameEngine()
	: state(Menu), initialized(false), titleShown(false), quitFlag(false), endReason(""),
	detective(NULL), cottage(NULL), scrabble(NULL), rack1(NULL), rack2(NULL), cast(8),
	scoreBoard(NULL), maxTurns(25), startCredibility(100), wrongTurnPenalty(5), wrongWordPenalty(10),
	culpritIndex(0) {
	srand((unsigned)time(NULL));
#ifdef _WIN32
	SetConsoleOutputCP(65001);   // show box characters correctly
#endif
}
// Destructor utilizes cleanupGame() so every heap object is released.
GameEngine::~GameEngine() { cleanupGame(); }

// getInstance() utilizes lazy creation: only one GameEngine ever exists.
GameEngine& GameEngine::getInstance() {
	if (instance == NULL) instance = new GameEngine();
	return *instance;
}
// destroyInstance() utilizes delete and resets the pointer (no dangling pointer).
void GameEngine::destroyInstance() {
	delete instance;
	instance = NULL;
}

// cleanupGame() utilizes delete on every owned object and sets pointers to NULL.
// Characters are deleted through the virtual destructor.
void GameEngine::cleanupGame() {
	delete detective; detective = NULL;
	delete cottage;   cottage = NULL;
	delete scrabble;  scrabble = NULL;
	delete rack1;     rack1 = NULL;
	delete rack2;     rack2 = NULL;
	for (int i = 0; i < cast.size(); i++) delete cast[i];
	cast.clear();
}


//  FILE HANDLING

// loadRules() utilizes key=value parsing of rules.txt.
// A missing or corrupt file falls back to the default rules (no crash).
void GameEngine::loadRules() {
	maxTurns = 25; startCredibility = 100; wrongTurnPenalty = 5; wrongWordPenalty = 10;
	ifstream in("rules.txt");
	if (!in) { cout << "  [rules.txt missing - default rules are used]\n"; return; }
	int mt = 0, sc = 0, wt = 0, ww = 0;
	bool gMt = false, gSc = false, gWt = false, gWw = false, corrupt = false;
	string line;
	while (getline(in, line)) {
		line = trimStr(line);
		if (line.empty()) continue;
		size_t eq = line.find('=');
		if (eq == string::npos) { corrupt = true; break; }
		string key = trimStr(line.substr(0, eq)), val = trimStr(line.substr(eq + 1));
		if (key == "Max_Turns") gMt = parseInt(val, mt);
		else if (key == "Starting_Credibility") gSc = parseInt(val, sc);
		else if (key == "Every_Wrong_Turn") gWt = parseInt(val, wt);
		else if (key == "Every_Wrong_Word") gWw = parseInt(val, ww);
	}
	if (corrupt || !gMt || !gSc || !gWt || !gWw || mt <= 0 || sc <= 0) {
		cout << "  [rules.txt corrupt - default rules are used]\n";
		return;
	}
	maxTurns = mt; startCredibility = sc;
	wrongTurnPenalty = wt < 0 ? -wt : wt;
	wrongWordPenalty = ww < 0 ? -ww : ww;
}

// loadClues() utilizes clue.txt (7 profiles), picks a random culprit profile
// and stores Word 1 and Word 2 of that profile.
void GameEngine::loadClues() {
	DynamicArray<string> lines;
	readLines("clue.txt", lines);
	string p[4];
	if (lines.size() != 8 || splitLine(lines[0], '|', p, 3) != 3 || p[0] != "Culprit_Role")
		throw FileException("clue.txt is corrupted (expected header + 7 profiles).");
	for (int i = 0; i < 7; i++) {
		if (splitLine(lines[i + 1], '|', p, 3) != 3 || p[0].empty() ||
			(int)p[1].length() != Scrabble::WORD1_LEN || (int)p[2].length() != Scrabble::WORD2_LEN)
			throw FileException("clue.txt line " + intToString(i + 2) + " is corrupted.");
		clueRoles[i] = p[0]; clueWord1[i] = toUpperStr(p[1]); clueWord2[i] = toUpperStr(p[2]);
	}
	culpritIndex = rand() % 7;               // the secret culprit profile
	culpritRole = clueRoles[culpritIndex];
	word1 = clueWord1[culpritIndex];
	word2 = clueWord2[culpritIndex];
}

// loadLocations() utilizes locations.txt; column (2 + culpritIndex) holds the
// letter that belongs to the chosen culprit profile.
void GameEngine::loadLocations() {
	DynamicArray<string> lines;
	readLines("locations.txt", lines);
	string p[10];
	if (lines.size() != 8 || splitLine(lines[0], '|', p, 9) != 9 || p[0] != "Place")
		throw FileException("locations.txt is corrupted (expected header + 7 locations).");
	for (int i = 1; i <= 7; i++) {
		int pos = 0;
		if (splitLine(lines[i], '|', p, 9) != 9 || !parseInt(p[1], pos) || pos < 1 || pos > 7 ||
			p[2 + culpritIndex].length() != 1 || !isAlphaChar(p[2 + culpritIndex][0]))
			throw FileException("locations.txt line " + intToString(i + 1) + " is corrupted.");
		cottage->addLocation(Location(p[0], toUpperChar(p[2 + culpritIndex][0]), pos));
	}
}

// createCharacter() utilizes the role text to build the right derived class.
// The returned base pointer is used polymorphically by the engine.
Character* GameEngine::createCharacter(const string& name, const string& role, const string& nat,
	char letter, int pos) {
	if (role == "Victim")    return new Victim(name, role, nat, letter, pos);
	if (role == "Cook")      return new Cook(name, role, nat, letter, pos);
	if (role == "Guard")     return new Guard(name, role, nat, letter, pos);
	if (role == "Servant")   return new Servant(name, role, nat, letter, pos);
	if (role == "Child")     return new OwnersChild(name, role, nat, letter, pos);
	if (role == "Partner_1" || role == "Partner_2") return new Partner(name, role, nat, letter, pos);
	if (role == "PA")        return new PA(name, role, nat, letter, pos);
	throw FileException("characters.txt contains unknown role '" + role + "'.");
}

// loadCharacters() utilizes characters.txt (8 rows). The isCulprit column in the
// file is 0; it is set to true at runtime for the chosen culprit role.
void GameEngine::loadCharacters() {
	DynamicArray<string> lines;
	readLines("characters.txt", lines);
	string p[13];
	if (lines.size() != 9 || splitLine(lines[0], '|', p, 12) != 12 || p[0] != "Name")
		throw FileException("characters.txt is corrupted (expected header + 8 people).");
	bool culpritFound = false;
	for (int i = 1; i <= 8; i++) {
		int pos = 0;
		if (splitLine(lines[i], '|', p, 12) != 12 || !parseInt(p[3], pos) || pos < 1 || pos > 8 ||
			p[4 + culpritIndex].length() != 1 || !isAlphaChar(p[4 + culpritIndex][0]))
			throw FileException("characters.txt line " + intToString(i + 1) + " is corrupted.");
		Character* c = createCharacter(p[0], p[1], p[2], toUpperChar(p[4 + culpritIndex][0]), pos);
		cast.push_back(c);
		if (p[1] == culpritRole) {
			c->isCulprit = true;       // friend class access
			culpritName = p[0];
			culpritNationality = p[2];
			culpritFound = true;
		}
	}
	if (!culpritFound) throw FileException("The culprit role '" + culpritRole + "' is missing in characters.txt.");
}

// verifyData() utilizes the loaded letters to rebuild both words and compares them
// with clue.txt; any mismatch means the data files do not agree (corrupted).
void GameEngine::verifyData() {
	string built1(7, '?'), built2(8, '?');
	for (int i = 0; i < cottage->getLocationCount(); i++) {
		Clue c = cottage->peekLocation(i);
		built1[c.cluePosition - 1] = c.clueLetter;
	}
	for (int i = 0; i < cast.size(); i++) {
		Clue c = cast[i]->getClue();
		built2[c.cluePosition - 1] = c.clueLetter;
	}
	if (built1 != word1 || built2 != word2)
		throw FileException("Letters in locations.txt / characters.txt do not spell the words of clue.txt.");
}


//  UI HELPERS
// readLine() utilizes getline; at end of input it moves the game to Exit
// and throws, so the program can never loop forever.
string GameEngine::readLine(const string& prompt) {
	cout << prompt;
	string s;
	if (!getline(cin, s)) {
		state = Exit;
		throw InvalidInputException("Input stream closed.");
	}
	return s;
}
// readInt() utilizes parseInt and a range; wrong input throws InvalidInputException.
int GameEngine::readInt(const string& prompt, int lo, int hi) {
	string s = trimStr(readLine(prompt));
	int v = 0;
	if (!parseInt(s, v) || v < lo || v > hi)
		throw InvalidInputException("Please enter a number between " + intToString(lo) + " and " + intToString(hi) + ".");
	return v;
}
// readYesNo() utilizes Y/N answers; anything else throws InvalidInputException.
bool GameEngine::readYesNo(const string& prompt) {
	string s = toUpperStr(trimStr(readLine(prompt)));
	if (s == "Y" || s == "YES") return true;
	if (s == "N" || s == "NO") return false;
	throw InvalidInputException("Please answer Y or N.");
}
// askDetectiveName() utilizes a non-empty name rule and lets the player pick
// underscore or dot to replace spaces.
string GameEngine::askDetectiveName() {
	while (true) {
		string name = trimStr(readLine(" Enter detective name (no spaces): "));
		if (name.empty()) { cout << " Name cannot be empty.\n"; continue; }
		if (name.find('|') != string::npos) { cout << " The '|' symbol is not allowed.\n"; continue; }
		if (name.find(' ') != string::npos) {
			while (true) {
				string c = trimStr(readLine(" Spaces are not allowed. Replace them with '_' or '.' ? "));
				if (c == "_" || c == ".") {
					for (int i = 0; i < (int)name.length(); i++) if (name[i] == ' ') name[i] = c[0];
					break;
				}
				cout << " Please type _ or .\n";
			}
		}
		return name;
	}
}
// clearScreen() utilizes the OS command to wipe the console.
void GameEngine::clearScreen() const {
#ifdef _WIN32
	system("cls");
#else
	system("clear");
#endif
}
// pause() utilizes Enter key to let the player read the screen.
void GameEngine::pause() { readLine("\n Press Enter to continue..."); }

// showTitle() utilizes a boxed banner with a short scenario.
void GameEngine::showTitle() {
	boxTop();
	boxTitle("T H E   L O C K E R   H E I S T");
	boxTitle("A Detective Game backed by Principles of OOP");
	boxMid();
	boxLine("A locker behind a bookshelf in the Study Room was");
	boxLine("robbed during a party. Eight people were present and");
	boxLine("one of them is the culprit. Find the letters, place");
	boxLine("them on the board, read the words, catch the thief!");
	boxBottom();
	titleShown = true;
}
// showMainMenu() utilizes the MenuChoice numbering 1..5.
void GameEngine::showMainMenu() const {
	cout << "\n";
	boxTop();
	boxTitle("THE LOCKER HEIST - MAIN MENU");
	boxMid();
	boxLine("[1] New Game");
	boxLine("[2] View Leader/Score Board");
	boxLine("[3] About");
	boxLine("[4] Rules");
	boxLine("[5] Exit");
	boxBottom();
}
// showAbout() utilizes about.txt and prints it line by line.
void GameEngine::showAbout() {
	DynamicArray<string> lines;
	ifstream in("about.txt");
	if (!in) throw FileException("File 'about.txt' was not found.");
	string line;
	cout << "\n";
	while (getline(in, line)) cout << line << "\n";
}
// showRules() utilizes the loaded rule values (defaults when file is bad).
void GameEngine::showRules() const {
	cout << "\n";
	boxTop();
	boxTitle("RULES");
	boxMid();
	boxLine("Max turns          : " + intToString(maxTurns));
	boxLine("Starting credibility: " + intToString(startCredibility));
	boxLine("Every wrong turn   : -" + intToString(wrongTurnPenalty) + " credibility");
	boxLine("Every wrong word   : -" + intToString(wrongWordPenalty) + " credibility");
	boxLine("Win  : Accuse the correct culprit");
	boxLine("Lose : Credibility reaches zero or turns run out");
	boxLine("Viewing the board is free (no turn).");
	boxLine("Interview limits: Victim>=80, Child>=75, Partners>=50,");
	boxLine("PA>=35, House Help any time.");
	boxBottom();
}
// showStatus() utilizes credibility, turns, racks and the Scrabble board.
void GameEngine::showStatus() const {
	cout << "\n Credibility: " << detective->getCredibility() << " | Turns used: " << detective->getTurns()
		<< " / " << maxTurns << "\n Rack 1: ";
	rack1->display();
	cout << "\n Rack 2: ";
	rack2->display();
	cout << "\n Scrabble:\n" << *scrabble;
}
// showGameMenu() utilizes a boxed menu shown on every turn.
void GameEngine::showGameMenu() const {
	cout << "\n";
	boxTop();
	boxTitle("GAME MENU");
	boxMid();
	boxLine("[1] Visit a Location");
	boxLine("[2] Interview a Person");
	boxLine("[3] View Scrabble Board (free - no turn)");
	boxLine("[4] Form a Word");
	boxLine("[5] Accuse a Suspect");
	boxLine("[6] Quit");
	boxBottom();
}


//  GAME FLOW
// run() utilizes a state machine. If an exception leaves run(), main() prints
// it and calls run() again; the stored state lets the game continue safely.
void GameEngine::run() {
	if (!titleShown) showTitle();
	while (state != Exit) {
		if (state == Menu) mainMenuStep();
		else if (state == Playing) gameTurn();
		else finishGame();   // Won or Lost
	}
}

// mainMenuStep() utilizes MenuChoice to dispatch the five main menu options.
void GameEngine::mainMenuStep() {
	showMainMenu();
	int c = readInt(" Choice: ", 1, 5);
	if (c == NewGame) startNewGame();
	else if (c == ScoreBoardView) {
		if (scoreBoard == NULL) throw FileException("No score board is attached.");
		scoreBoard->display();
		pause();
	}
	else if (c == About) { showAbout(); pause(); }
	else if (c == Rules) { loadRules(); showRules(); pause(); }
	else state = Exit;
}

// startNewGame() utilizes rules, clue, location and character files to build a
// fresh Detective, Cottage, Scrabble and racks, with a randomly chosen culprit.
void GameEngine::startNewGame() {
	clearScreen();
	boxTop(); boxTitle("THE LOCKER HEIST - NEW GAME"); boxBottom();
	cleanupGame();
	loadRules();
	loadClues();                      // random culprit selected here
	string name = askDetectiveName();
	detective = new Detective(name, "Malay", startCredibility);
	cottage = new Cottage();
	scrabble = new Scrabble();
	rack1 = new TileRack(Scrabble::WORD1_LEN);
	rack2 = new TileRack(Scrabble::WORD2_LEN);
	detective->attachRacks(rack1, rack2);
	loadLocations();
	loadCharacters();
	verifyData();
	scrabble->loadTargets(word1, word2);
	quitFlag = false;
	endReason = "";
	showRules();
	cout << "\n A culprit has been secretly chosen. The game begins!\n";
	state = Playing;
}

// applyWrongTurn() utilizes the rule file penalty and counts the turn.
void GameEngine::applyWrongTurn() {
	detective->loseCredibility(wrongTurnPenalty);
	detective->useTurn();
}

// checkEndConditions() utilizes credibility and turn limits to end the game.
void GameEngine::checkEndConditions() {
	if (state != Playing) return;
	if (detective->getCredibility() <= 0) { state = Lost; endReason = "Your credibility ran out."; }
	else if (detective->getTurns() >= maxTurns) { state = Lost; endReason = "You ran out of turns."; }
}

// gameTurn() utilizes the Game Menu; viewing the board is the only free action.
void GameEngine::gameTurn() {
	checkEndConditions();
	if (state != Playing) return;
	showStatus();
	showGameMenu();
	int c = readInt(" Choice: ", 1, 6);
	if (c != 3 && c != 6)
		cout << "\n--- TURN " << (detective->getTurns() + 1) << " ---\n";
	if (c == 1) visitLocation();
	else if (c == 2) interviewPerson();
	else if (c == 3) viewBoard();
	else if (c == 4) formWord();
	else if (c == 5) accuseSuspect();
	else quitGame();
	checkEndConditions();
}

// visitLocation() utilizes the cottage menu. First visit collects a letter,
// repeat visits ask for confirmation and just show the letter again.
void GameEngine::visitLocation() {
	while (true) {
		cottage->displayLocations();
		int pick = readInt(" Pick (0 = back): ", 0, cottage->getLocationCount());
		if (pick == 0) return;
		int idx = pick - 1;
		string nm = cottage->getLocationName(idx);
		bool again = cottage->isSearched(idx);
		if (again) {
			cout << "\n You have already searched the " << nm << ".\n";
			if (!readYesNo(" Search again? (Y/N): ")) continue;
		}
		else {
			cout << "\n You have NOT searched the " << nm << " yet.\n";
			if (!readYesNo(" Search? (Y/N): ")) continue;
		}
		Clue c = cottage->peekLocation(idx);
		if (!again) {
			scrabble->placeLetter(c);                 // may throw
			detective->getRack(c.clueRow)->addTile(c); // may throw
			cottage->markSearched(idx);
		}
		cout << " Letter " << c.clueLetter << " collected at position " << c.cluePosition << " of Word 1.\n";
		cout << (again ? " (Letter was already placed.)\n" : " Letter has been placed.\n");
		detective->useTurn();
		return;
	}
}

// interviewPerson() utilizes polymorphism: every Character answers
// requiredCredibility() and getClue() with its own behaviour.
void GameEngine::interviewPerson() {
	while (true) {
		cout << "\n";
		boxTop();
		boxTitle("CHARACTER MENU");
		boxMid();
		for (int i = 0; i < cast.size(); i++) {
			Character* p = cast[i];
			string name = p->getName();
			string role = prettyName(p->getRole());
			boxLine("[" + intToString(i + 1) + "] " + padRight(name + " (" + role + ")", 30) +
				(p->interviewed ? "Interviewed" : "NOT Interviewed"));
		}
		boxLine("[0] Back");
		boxBottom();
		int pick = readInt(" Pick (0 = back): ", 0, cast.size());
		if (pick == 0) return;
		Character* p = cast[pick - 1];
		if (!p->canBeInterviewed(detective->getCredibility())) {
			applyWrongTurn();
			throw LockedInterviewException(p->getName() + " refuses to talk. Needs credibility >= " +
				intToString(p->requiredCredibility()) + " (penalty applied).");
		}
		bool again = p->interviewed;
		if (again) {
			cout << "\n You have already interviewed " << p->getName() << ".\n";
			if (!readYesNo(" Interview again? (Y/N): ")) continue;
		}
		else {
			cout << "\n You have NOT interviewed " << p->getName() << " yet.\n";
			if (!readYesNo(" Interview? (Y/N): ")) continue;
		}
		cout << "\n";
		p->display();                       // polymorphic call
		Clue c = p->getClue();
		if (!again) {
			scrabble->placeLetter(c);
			detective->getRack(c.clueRow)->addTile(c);
			p->interviewed = true;
		}
		cout << " Letter " << c.clueLetter << " collected at position " << c.cluePosition << " of Word 2.\n";
		cout << (again ? " (Letter was already placed.)\n" : " Placed.\n");
		detective->useTurn();
		return;
	}
}

// viewBoard() utilizes a free action: it shows racks and board, no turn is used.
void GameEngine::viewBoard() {
	cout << "\n Rack clue: " << ((*rack1) + (*rack2)) << "\n";
	cout << " Scrabble:\n" << *scrabble;
	pause();
}

// formWord() utilizes a complete row; a wrong word costs credibility and a turn.
// Exceptions: incomplete row, solved row, wrong word.
void GameEngine::formWord() {
	bool c1 = scrabble->isRowComplete(Word1), c2 = scrabble->isRowComplete(Word2);
	if (!c1 && !c2) throw InvalidWordException("No row is complete yet. Collect all letters of a row first.");
	cout << " Word 1: " << (c1 ? "complete" : "incomplete") << (detective->isSolved(Word1) ? " (solved)" : "") << "\n";
	cout << " Word 2: " << (c2 ? "complete" : "incomplete") << (detective->isSolved(Word2) ? " (solved)" : "") << "\n";
	int r = readInt(" Which row do you want to form (1 or 2)? ", 1, 2);
	WordRow row = (r == 1) ? Word1 : Word2;
	if (!scrabble->isRowComplete(row)) throw InvalidWordException("Word " + intToString(r) + " is not complete yet.");
	if (detective->isSolved(row)) throw InvalidWordException("Word " + intToString(r) + " is already solved.");
	string guess = toUpperStr(trimStr(readLine(" Type the word: ")));
	detective->useTurn();
	if (scrabble->checkWord(row, guess)) {
		detective->setSolved(row);
		cout << " Correct! Word " << r << " = " << guess << "\n";
		if (detective->isSolved(Word1) && detective->isSolved(Word2)) revealCulprit();
	}
	else {
		detective->loseCredibility(wrongWordPenalty);
		throw InvalidWordException("Wrong word! -" + intToString(wrongWordPenalty) +
			" credibility. Try Form a Word again.");
	}
}

// revealCulprit() utilizes both solved words and clue.txt data to name the role.
void GameEngine::revealCulprit() const {
	cout << "\n Both words solved:\n  " << word1 << " + " << word2 << " = " << culpritNationality
		<< " -> " << prettyName(culpritRole) << " is the culprit!\n";
}

// accuseSuspect() utilizes the seven suspects (victim excluded).
// A wrong accusation costs a wrong-turn penalty and throws.
void GameEngine::accuseSuspect() {
	cout << "\n";
	boxTop();
	boxTitle("ACCUSE A SUSPECT");
	boxMid();
	int idxMap[8];
	int n = 0;
	for (int i = 0; i < cast.size(); i++) {
		if (cast[i]->getRole() == "Victim") continue;
		idxMap[n++] = i;
		boxLine("[" + intToString(n) + "] " + cast[i]->getName() + " (" + prettyName(cast[i]->getRole()) + ")");
	}
	boxLine("[0] Back");
	boxBottom();
	int pick = readInt(" Accuse (0 = back): ", 0, n);
	if (pick == 0) return;
	Character* p = cast[idxMap[pick - 1]];
	cout << " Accuse: " << p->getName() << " (" << prettyName(p->getRole()) << ")\n";
	detective->useTurn();
	if (p->isCulprit) {
		cout << " " << p->getName() << " is the culprit!\n";
		state = Won;
	}
	else {
		detective->loseCredibility(wrongTurnPenalty);
		throw WrongAccusationException(p->getName() + " is innocent! -" + intToString(wrongTurnPenalty) + " credibility.");
	}
}

// quitGame() utilizes a confirmation; quitting counts as a LOSE.
void GameEngine::quitGame() {
	if (readYesNo(" Abandon this case? (Y/N): ")) {
		quitFlag = true;
		endReason = "You abandoned the case.";
		state = Lost;
	}
}

// finishGame() utilizes the final state: shows WIN/LOSE, saves the score,
// clears the screen and returns to the Main Menu.
void GameEngine::finishGame() {
	bool win = (state == Won);
	string name = detective->getName();
	int cred = detective->getCredibility();
	int used = detective->getTurns();
	int left = maxTurns - used;
	if (left < 0) left = 0;
	string role = culpritRole, who = culpritName;
	cout << "\n";
	boxTop();
	boxTitle(name + (win ? " WIN!" : " LOSE!"));
	boxMid();
	if (!win) boxLine(endReason);
	boxLine("Final credibility: " + intToString(cred) + " | Turns used: " + intToString(used));
	boxLine("Culprit: " + prettyName(role) + " " + who);
	boxBottom();
	state = Menu;                  // set first so an exception cannot loop forever
	cleanupGame();
	if (scoreBoard != NULL) scoreBoard->addScore(name, win ? "WIN" : "LOSE", cred, left, role);
	pause();
	clearScreen();
	cout << " Screen Cleared!\n";
}