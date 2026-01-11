#include <iostream>
#include "board.hpp"
 // include your full AI logic and board setup

using namespace std;

// Helper functions

int main() {
    vector<vector<string>> uciBoard = board; // start with default board
    bool whiteTurn = true;

    string line;
    while (getline(cin, line)) {
        if (line == "uci") {
            cout << "id name MyChessAI\n";
            cout << "id author Ayush\n";
            cout << "uciok\n";
        } else if (line == "isready") {
            cout << "readyok\n";
        } else if (line.substr(0, 8) == "position") {
            // For now, support only "position startpos"
            if (line.find("startpos") != string::npos) {
                uciBoard = board; // reset board
                whiteTurn = true;
            }
            // Optional: parse moves from UCI here if you want
        } else if (line.substr(0, 2) == "go") {
            makeAIMove(whiteTurn, uciBoard);
            whiteTurn = !whiteTurn;

            // output last AI move in UCI format
            Move m = lastAIMove;
            cout << "bestmove "
                 << char('a' + m.x1) << (8 - m.y1)
                 << char('a' + m.x2) << (8 - m.y2)
                 << "\n";
        } else if (line == "quit") {
            break;
        }
    }
    return 0;
}
