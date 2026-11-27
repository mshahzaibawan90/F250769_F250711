// ============================================================================
//  THE LOCKER HEIST - File : main.cpp  (driver: runs the GameEngine)
//  All GameException objects thrown anywhere in the game are caught here.
//  After an exception the game state is kept, so run() simply continues.
// ============================================================================
#include "heist.h"

int main() {
	LeaderScoreBoard board;                       // association target of GameEngine
	GameEngine& engine = GameEngine::getInstance(); // Singleton access
	engine.attachScoreBoard(&board);

	bool finished = false;
	while (!finished) {
		try {
			engine.run();
			finished = true;                      // run() returns only when state == Exit
		}
		catch (GameException& e) {
			cout << "\n  " << e.getMessage() << "\n";
		}
		catch (...) {
			cout << "\n  HEIST ERROR: Unexpected failure. The game will close.\n";
			finished = true;
		}
	}

	GameEngine::destroyInstance();
	cout << "\n  Thanks for playing THE LOCKER HEIST. Goodbye, Detective!\n";

	system("pause");
	return 0;
}