#pragma once
#include <vector>
#include <string>
#include <map>

struct Move { int x1,y1,x2,y2; };

extern std::vector<std::vector<std::string>> board;
extern std::map<std::string,int> pieceValue;
extern Move lastAIMove;

bool isWhite(const std::string &p);
bool isBlack(const std::string &p);
int evaluateBoard(const std::vector<std::vector<std::string>> &board, bool whiteTurn);
bool isKingInCheck(bool whiteTurn, const std::vector<std::vector<std::string>> &board);
bool isMoveSafe(const Move &mv, const std::string &pieceName, const std::vector<std::vector<std::string>> &board, bool whiteTurn);
std::vector<Move> getAllValidMoves(bool isWhiteTurn, const std::vector<std::vector<std::string>> &board);
int minimax(std::vector<std::vector<std::string>> board,int depth,bool maximizingPlayer,int alpha,int beta);
bool makeAIMove(bool whiteTurn,std::vector<std::vector<std::string>> &board);
