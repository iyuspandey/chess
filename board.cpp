// board.cpp
#include <SFML/Graphics.hpp>
#include <array>
#include <map>
#include <string>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include "pieces.hpp"
#include <future>
#include "thread_pool.hpp"
#include <mutex>

using namespace std;

const int SIZE = 100;
const int BOARD_SIZE = 8;
Move lastAIMove; // store the last AI move
static ThreadPool pool(std::thread::hardware_concurrency());


// board will store the piece namefor display
vector<vector<string>> board = {
    {"rook-b", "knight-b", "bishop-b", "queen-b", "king-b", "bishop-b", "knight-b", "rook-b"},
    {"pawn-b", "pawn-b", "pawn-b", "pawn-b", "pawn-b", "pawn-b", "pawn-b", "pawn-b"},
    {"", "", "", "", "", "", "", ""},
    {"", "", "", "", "", "", "", ""},
    {"", "", "", "", "", "", "", ""},
    {"", "", "", "", "", "", "", ""},
    {"pawn-w", "pawn-w", "pawn-w", "pawn-w", "pawn-w", "pawn-w", "pawn-w", "pawn-w"},
    {"rook-w", "knight-w", "bishop-w", "queen-w", "king-w", "bishop-w", "knight-w", "rook-w"}};
map<string, int> pieceValue = {
    {"pawn", 100}, {"knight", 320}, {"bishop", 330}, {"rook", 500}, {"queen", 900}, {"king", 20000}};

// Helper functions
bool isWhite(const string &p) { return p.find("-w") != string::npos; }
bool isBlack(const string &p) { return p.find("-b") != string::npos; }


// forward declarations (isKingInCheck/isMoveSafe are assumed defined elsewhere in your file)
// But we include them below in this file for completeness:
bool isKingInCheck(bool whiteTurn, const vector<vector<string>> &board);
vector<Move> getAllValidMoves(bool isWhiteTurn, const vector<vector<string>> &board);
bool isMoveSafe(const Move &mv, const string &pieceName, const vector<vector<string>> &board, bool whiteTurn);

// Factory to create Piece objects dynamically
unique_ptr<Piece> createPiece(const string &name)
{
    if (name == "pawn-w")
        return make_unique<Pawn>(true);
    if (name == "pawn-b")
        return make_unique<Pawn>(false);
    if (name == "rook-w")
        return make_unique<Rook>(true);
    if (name == "rook-b")
        return make_unique<Rook>(false);
    if (name == "knight-w")
        return make_unique<Knight>(true);
    if (name == "knight-b")
        return make_unique<Knight>(false);
    if (name == "bishop-w")
        return make_unique<Bishop>(true);
    if (name == "bishop-b")
        return make_unique<Bishop>(false);
    if (name == "queen-w")
        return make_unique<Queen>(true);
    if (name == "queen-b")
        return make_unique<Queen>(false);
    if (name == "king-w")
        return make_unique<King>(true);
    if (name == "king-b")
        return make_unique<King>(false);
    return nullptr;
}
int evaluateBoard(bool whiteTurn,const vector<vector<string>> &board)
{
    int score = 0;

    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            string p = board[i][j];
            if (p == "") continue;

            string name = p.substr(0, p.find('-')); // "pawn", "rook", etc.
            int val = pieceValue[name];

            if (isWhite(p))
                score += val;
            else
                score -= val;
        }
    }
    

    // Add small bonus if the opponent king is in check
    if (isKingInCheck(true, board))   score -= 50;  // white king in check, bad for white
    if (isKingInCheck(false, board))  score += 50;  // black king in check, good for white
    // Mobility bonus
    auto moves = getAllValidMoves(whiteTurn, board);
    if (whiteTurn)
        score += moves.size() * 10;
    else
        score -= moves.size() * 10;


    return score;
}



vector<Move> getAllValidMoves(bool isWhiteTurn, const vector<vector<string>> &board)
{
    vector<Move> validMoves;

    for (int y = 0; y < 8; ++y)
    {
        for (int x = 0; x < 8; ++x)
        {
            string piece = board[y][x];
            if (piece == "")
                continue;
            if (isWhiteTurn && !isWhite(piece))
                continue;
            if (!isWhiteTurn && !isBlack(piece))
                continue;

            auto p = createPiece(piece);
            if (!p)
                continue; // safeguard

            for (int ty = 0; ty < 8; ++ty)
            {
                for (int tx = 0; tx < 8; ++tx)
                {
                    if (x == tx && y == ty)
                        continue;

                    Move mv = {x, y, tx, ty};

                    // Check valid move pattern
                    if (!p->isValidMove(mv, board))
                        continue;

                    // Skip capturing same color
                    string target = board[ty][tx];
                    if (target != "" &&
                        ((isWhite(piece) && isWhite(target)) ||
                         (isBlack(piece) && isBlack(target))))
                        continue;

                    // Simulate move to check if king is safe
                    auto temp = board;
                    temp[ty][tx] = piece;
                    temp[y][x] = "";

                    if (!isKingInCheck(isWhiteTurn, temp))
                    {
                        validMoves.push_back(mv);
                    }
                }
            }
        }
    }

    return validMoves;
}
// Efficient move simulation (no full board copy)
inline void makeMove(vector<vector<string>> &board, const Move &m, string &captured) {
    captured = board[m.y2][m.x2];
    board[m.y2][m.x2] = board[m.y1][m.x1];
    board[m.y1][m.x1] = "";
}

inline void undoMove(vector<vector<string>> &board, const Move &m, const string &captured) {
    board[m.y1][m.x1] = board[m.y2][m.x2];
    board[m.y2][m.x2] = captured;
}

// thread-safe transposition table + mutex
static std::unordered_map<size_t, int> transposition;
static std::mutex transposition_mutex;
// Hash function for transposition table
inline size_t hashBoard(const vector<vector<string>> &board, bool whiteTurn)
{
    static std::hash<string> h;
    size_t res = 1469598103934665603ULL; // FNV-like seed
    for (int i = 0; i < BOARD_SIZE; ++i)
    {
        for (int j = 0; j < BOARD_SIZE; ++j)
        {
            const string &s = board[i][j];
            if (!s.empty())
            {
                // mix position and piece string
                size_t v = h(s);
                res ^= (v + 0x9e3779b97f4a7c15ULL + (res << 6) + (res >> 2) + (i << 8) + j);
            }
        }
    }
    // mix in side-to-move
    res ^= (whiteTurn ? 0xF00DF00DF00DF00FULL : 0x0ULL);
    return res;
}


int minimax(vector<vector<string>> &board, int depth, bool maximizingPlayer, int alpha, int beta)
{
    bool whiteTurn = maximizingPlayer;
    if (depth == 0)
    {
        return evaluateBoard(whiteTurn, board);
    }

    // Compute hash including side-to-move
    size_t h = hashBoard(board, whiteTurn);

    // Fast thread-safe lookup (lock only briefly)
    {
        std::lock_guard<std::mutex> lg(transposition_mutex);
        auto it = transposition.find(h);
        if (it != transposition.end())
            return it->second;
    }

    auto moves = getAllValidMoves(whiteTurn, board);

    if (moves.empty())
    {
        int res;
        if (isKingInCheck(whiteTurn, board))
            res = maximizingPlayer ? -100000 : 100000;
        else
            res = 0;
        std::lock_guard<std::mutex> lg(transposition_mutex);
        transposition[h] = res;
        return res;
    }

    int bestEval = maximizingPlayer ? -1000000000 : 1000000000;

    for (auto &m : moves)
    {
        // make move in-place (avoid copying whole board)
        string captured = board[m.y2][m.x2];
        board[m.y2][m.x2] = board[m.y1][m.x1];
        board[m.y1][m.x1] = "";

        int eval = minimax(board, depth - 1, !maximizingPlayer, alpha, beta);

        // undo move
        board[m.y1][m.x1] = board[m.y2][m.x2];
        board[m.y2][m.x2] = captured;

        if (maximizingPlayer)
        {
            bestEval = max(bestEval, eval);
            alpha = max(alpha, eval);
        }
        else
        {
            bestEval = min(bestEval, eval);
            beta = min(beta, eval);
        }
        if (beta <= alpha)
            break; // alpha-beta cutoff
    }

    // store result (lock briefly)
    {
        std::lock_guard<std::mutex> lg(transposition_mutex);
        transposition[h] = bestEval;
    }

    return bestEval;
}



// makeAIMove: returns true if AI made a move
bool makeAIMove(bool whiteTurn, vector<vector<string>> &board)
{
    auto moves = getAllValidMoves(whiteTurn, board);
    if (moves.empty()) return false;
    {
        std::lock_guard<std::mutex> lg(transposition_mutex);
        transposition.clear();
    }

    int bestEval = whiteTurn ? -1e9 : 1e9;
    Move bestMove = moves[0];
    vector<std::future<int>> futures;

    for (auto &m : moves)
    {
        futures.push_back(pool.enqueue([board, m, whiteTurn]() {
            auto newBoard = board;
            string piece = newBoard[m.y1][m.x1];
            newBoard[m.y2][m.x2] = piece;
            newBoard[m.y1][m.x1] = "";
            return minimax(newBoard, 3, !whiteTurn, -1e9, 1e9);
        }));
    }

    for (int i = 0; i < moves.size(); i++)
    {
        int eval = futures[i].get();
        if ((whiteTurn && eval > bestEval) || (!whiteTurn && eval < bestEval))
        {
            bestEval = eval;
            bestMove = moves[i];
        }
    }

    // Commit the best move
    string pieceName = board[bestMove.y1][bestMove.x1];
    board[bestMove.y2][bestMove.x2] = pieceName;
    board[bestMove.y1][bestMove.x1] = "";

    cout << "AI (" << (whiteTurn ? "White" : "Black") << ") moved "
         << pieceName << " from (" << bestMove.x1 << "," << bestMove.y1
         << ") to (" << bestMove.x2 << "," << bestMove.y2
         << ") eval=" << bestEval << "\n";

    lastAIMove = bestMove;
    return true;
}


bool isKingInCheck(bool whiteTurn, const vector<vector<string>> &board)
{
    string kingName = whiteTurn ? "king-w" : "king-b";
    string enemyColor = whiteTurn ? "-b" : "-w";

    // Find king position
    int kingX = -1, kingY = -1;
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            if (board[i][j] == kingName)
            {
                kingX = j;
                kingY = i;
                break;
            }
        }
    }

    if (kingX == -1)
        return false; // should never happen in normal play

    // Check all opponent moves to see if king is under attack
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            if (board[i][j] != "" && board[i][j].find(enemyColor) != string::npos)
            {
                auto piece = createPiece(board[i][j]);
                Move m = {j, i, kingX, kingY};
                if (piece && piece->isValidMove(m, board))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool isMoveSafe(const Move &mv, const string &pieceName, const vector<vector<string>> &board, bool whiteTurn)
{
    auto tempBoard = board; // copy board

    // simulate move
    tempBoard[mv.y2][mv.x2] = pieceName;
    tempBoard[mv.y1][mv.x1] = "";

    // check if current player's king is in check after move
    if (isKingInCheck(whiteTurn, tempBoard))
    {
        return false;
    }
    return true;
}
#ifndef UCI_BUILD
int main()
{
    // seed RNG once
    srand((unsigned)time(nullptr));

    sf::RenderWindow window(sf::VideoMode(SIZE * BOARD_SIZE, SIZE * BOARD_SIZE), "Chess");

    // Load textures
    map<string, sf::Texture> textures;
    string pieceNames[] = {
        "pawn-w", "rook-w", "knight-w", "bishop-w", "queen-w", "king-w",
        "pawn-b", "rook-b", "knight-b", "bishop-b", "queen-b", "king-b"};
    for (auto &name : pieceNames)
    {
        sf::Texture tex;
        if (!tex.loadFromFile("assets/" + name + ".png"))
        {
            cerr << "Failed to load " << name << ".png\n";
            return 1;
        }
        tex.setSmooth(true);
        textures[name] = tex;
    }

    sf::Vector2i selected(-1, -1); // selected piece
    bool whiteTurn = true;         // White starts first
    bool aiPlaysBlack = true;      // set to true if AI plays black (i.e. moves when whiteTurn == false)

    while (window.isOpen())
    {
        // If it's AI's turn and you are not processing an input, let AI play.
        // (We do this outside the input handler to avoid invoking AI inside mouse handling.)
        if (!whiteTurn && aiPlaysBlack)
        {
            bool moved = makeAIMove(false, board); // AI plays black
            if (moved)
            {
                // After AI move, check check status for the other side
                if (isKingInCheck(true, board))
                {
                    cout << "White is in CHECK!\n";
                }
                whiteTurn = true; // pass control back to human (white)
                selected = {-1, -1};
            }
            else
            {
                cout << "Game over. AI cannot move.\n";
                // Optionally, you can close the window or reset the game here.
                // window.close();
            }
        }

        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
            {
                // compute board coordinates safely and clamp
                int mx = event.mouseButton.x;
                int my = event.mouseButton.y;
                if (mx < 0 || my < 0)
                    continue;
                int x = mx / SIZE;
                int y = my / SIZE;
                if (x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE)
                    continue;

                // If it's not human's turn (whiteTurn==false and AI plays black), ignore input
                if (!whiteTurn && aiPlaysBlack)
                {
                    cout << "Wait for AI move.\n";
                    continue;
                }

                if (selected.x == -1 && board[y][x] != "")
                {
                    // Select piece only if it’s that player’s turn
                    bool pieceIsWhite = isWhite(board[y][x]);
                    if ((whiteTurn && pieceIsWhite) || (!whiteTurn && !pieceIsWhite))
                    {
                        selected = {x, y};
                        cout << (whiteTurn ? "White" : "Black") << " selected " << board[y][x]
                             << " at (" << x << "," << y << ")\n";
                    }
                    else
                    {
                        cout << "It's " << (whiteTurn ? "White" : "Black") << "'s turn!\n";
                    }
                }
                else if (selected.x != -1)
                {
                    // Try to move selected piece (human move)
                    string pieceName = board[selected.y][selected.x];
                    if (pieceName == "")
                    {
                        selected = {-1, -1};
                        continue;
                    }

                    Move mv = {selected.x, selected.y, x, y};
                    auto piece = createPiece(pieceName);

                    if (piece && piece->isValidMove(mv, board))
                    {
                        // cannot capture own piece
                        if (board[y][x] != "" &&
                            ((isWhite(pieceName) && isWhite(board[y][x])) ||
                             (isBlack(pieceName) && isBlack(board[y][x]))))
                        {
                            cout << "Invalid: cannot capture own piece\n";
                        }
                        else if (!isMoveSafe(mv, pieceName, board, whiteTurn))
                        {
                            cout << "Invalid move: exposes your own king to check!\n";
                        }
                        else
                        {
                            // commit move
                            cout << "Move valid -> " << pieceName << " moved to (" << x << "," << y << ")\n";
                            board[y][x] = pieceName;
                            board[selected.y][selected.x] = "";

                            // After human move, check whether opponent is in check
                            // --- Handle Castling (human player) ---
                            if (pieceName.find("king") != string::npos && abs(x - selected.x) == 2)
                            {
                                int row = piece->isWhite ? 7 : 0;
                                if (x == 6)
                                { // Kingside castle
                                    board[row][5] = board[row][7];
                                    board[row][7] = "";
                                    cout << "Kingside castling!\n";
                                }
                                else if (x == 2)
                                { // Queenside castle
                                    board[row][3] = board[row][0];
                                    board[row][0] = "";
                                    cout << "Queenside castling!\n";
                                }
                            }

                            if (isKingInCheck(!whiteTurn, board))
                            {
                                cout << (!whiteTurn ? "White" : "Black") << " is in CHECK!\n";
                            }

                            // switch turn to AI (if AI plays black)
                            whiteTurn = !whiteTurn;
                        }
                    }
                    else
                    {
                        cout << "Invalid move for " << pieceName << "\n";
                    }

                    selected = {-1, -1};
                }
            }
        }

        // Draw board
        window.clear();
        for (int i = 0; i < BOARD_SIZE; i++)
        {
            for (int j = 0; j < BOARD_SIZE; j++)
            {
                sf::RectangleShape square(sf::Vector2f(SIZE, SIZE));
                square.setPosition(j * SIZE, i * SIZE);
                square.setFillColor((i + j) % 2 == 0 ? sf::Color(240, 217, 181) : sf::Color(181, 136, 99));
                window.draw(square);
            }
        }

        // Highlight selected
        if (selected.x != -1)
        {
            sf::RectangleShape highlight(sf::Vector2f(SIZE, SIZE));
            highlight.setPosition(selected.x * SIZE, selected.y * SIZE);
            highlight.setFillColor(sf::Color(0, 255, 0, 100));
            window.draw(highlight);
        }

        // Draw pieces
        for (int i = 0; i < BOARD_SIZE; i++)
        {
            for (int j = 0; j < BOARD_SIZE; j++)
            {
                if (board[i][j] != "")
                {
                    sf::Sprite sprite(textures[board[i][j]]);
                    sprite.setScale(SIZE / 120.0f, SIZE / 120.0f);
                    sprite.setPosition(j * SIZE, i * SIZE);
                    window.draw(sprite);
                }
            }
        }

        window.display();
    }


    return 0;
}
#endif
