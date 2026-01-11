#pragma once
#include <bits/stdc++.h>
using namespace std;

// --- Move struct ---
struct Move {
    int x1, y1, x2, y2;
};

// --- Base class ---
class Piece {
public:
    bool isWhite;
    string name;

    Piece(bool white, string n) : isWhite(white), name(n) {}
    virtual ~Piece() {}

    virtual bool isValidMove(const Move& m, const vector<vector<string>>& board) = 0;
};

// --- Pawn ---
class Pawn : public Piece {
public:
    Pawn(bool white) : Piece(white, white ? "pawn-w" : "pawn-b") {}

    bool isValidMove(const Move& m, const vector<vector<string>>& board) override {
        int dir = isWhite ? -1 : 1;
        int startRow = isWhite ? 6 : 1;
        // Normal move
        if (m.x1 == m.x2 && board[m.y2][m.x2] == "") {
            if (m.y2 - m.y1 == dir) return true;
            if (m.y1 == startRow && m.y2 - m.y1 == 2 * dir && board[m.y1 + dir][m.x1] == "")
                return true;
        }
        // Capture
        if (abs(m.x2 - m.x1) == 1 && m.y2 - m.y1 == dir && board[m.y2][m.x2] != "")
            return true;
        return false;
    }
};

// --- Rook ---
class Rook : public Piece {
public:
    Rook(bool white) : Piece(white, white ? "rook-w" : "rook-b") {}

    bool isValidMove(const Move& m, const vector<vector<string>>& board) override {
        if (m.x1 != m.x2 && m.y1 != m.y2) return false;
        int dx = (m.x2 > m.x1) ? 1 : (m.x2 < m.x1 ? -1 : 0);
        int dy = (m.y2 > m.y1) ? 1 : (m.y2 < m.y1 ? -1 : 0);
        int x = m.x1 + dx, y = m.y1 + dy;
        while (x != m.x2 || y != m.y2) {
            if (board[y][x] != "") return false;
            x += dx; y += dy;
        }
        return true;
    }
};

// --- Knight ---
class Knight : public Piece {
public:
    Knight(bool white) : Piece(white, white ? "knight-w" : "knight-b") {}

    bool isValidMove(const Move& m, const vector<vector<string>>& board) override {
        int dx = abs(m.x2 - m.x1);
        int dy = abs(m.y2 - m.y1);
        return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);
    }
};

// --- Bishop ---
class Bishop : public Piece {
public:
    Bishop(bool white) : Piece(white, white ? "bishop-w" : "bishop-b") {}

    bool isValidMove(const Move& m, const vector<vector<string>>& board) override {
        if (abs(m.x2 - m.x1) != abs(m.y2 - m.y1)) return false;
        int dx = (m.x2 > m.x1) ? 1 : -1;
        int dy = (m.y2 > m.y1) ? 1 : -1;
        int x = m.x1 + dx, y = m.y1 + dy;
        while (x != m.x2 && y != m.y2) {
            if (board[y][x] != "") return false;
            x += dx; y += dy;
        }
        return true;
    }
};

// --- Queen ---
class Queen : public Piece {
public:
    Queen(bool white) : Piece(white, white ? "queen-w" : "queen-b") {}

    bool isValidMove(const Move& m, const vector<vector<string>>& board) override {
        if (m.x1 == m.x2 || m.y1 == m.y2) {
            int dx = (m.x2 > m.x1) ? 1 : (m.x2 < m.x1 ? -1 : 0);
            int dy = (m.y2 > m.y1) ? 1 : (m.y2 < m.y1 ? -1 : 0);
            int x = m.x1 + dx, y = m.y1 + dy;
            while (x != m.x2 || y != m.y2) {
                if (board[y][x] != "") return false;
                x += dx; y += dy;
            }
            return true;
        }
        if (abs(m.x2 - m.x1) == abs(m.y2 - m.y1)) {
            int dx = (m.x2 > m.x1) ? 1 : -1;
            int dy = (m.y2 > m.y1) ? 1 : -1;
            int x = m.x1 + dx, y = m.y1 + dy;
            while (x != m.x2 && y != m.y2) {
                if (board[y][x] != "") return false;
                x += dx; y += dy;
            }
            return true;
        }
        return false;
    }
};

// --- King ---
class King : public Piece {
    public:
        bool hasMoved;
    
        King(bool white) : Piece(white, white ? "king-w" : "king-b"), hasMoved(false) {}
    
        bool isValidMove(const Move& m, const vector<vector<string>>& board) override {
            int dx = abs(m.x2 - m.x1);
            int dy = abs(m.y2 - m.y1);
    
            // Normal King move
            if (dx <= 1 && dy <= 1) return true;
    
            // --- Castling ---
            if (!hasMoved && dy == 0 && dx == 2) {
                int row = isWhite ? 7 : 0; // bottom for white, top for black
    
                // Kingside castle (to the right)
                if (m.x2 > m.x1) {
                    if (board[row][5] == "" && board[row][6] == "" && board[row][7].find("rook") != string::npos) {
                        return true;
                    }
                }
                // Queenside castle (to the left)
                else {
                    if (board[row][1] == "" && board[row][2] == "" && board[row][3] == "" && board[row][0].find("rook") != string::npos) {
                        return true;
                    }
                }
            }
    
            return false;
        }
    };
    
