#include "heist.h"

int main() {
    initConsole();

    LeaderBoard leaderBoard;
    GameEngine& game = GameEngine::getInstance();
    game.setLeaderBoard(&leaderBoard);

    while (game.getState() != Exit) {
        try {
            game.step();
        }
        catch (InputClosedException&) {
            game.stop();
        }
        catch (GameException& e) {
            // every game error ends up here
            cout << Col::RED << "\n[!] " << e.what() << Col::RESET << endl;
            bool inMenu = (game.getState() == Menu);
            game.punish(e.getPenalty());

            // in the menus the screen is cleared next, so let the player read the error first
            if (inMenu) {
                cout << "Press Enter to continue...";
                string dummy;
                if (!getline(cin, dummy))
                    game.stop();
            }
        }
    }

    cout << "Goodbye, detective!" << endl;
    return 0;
}
