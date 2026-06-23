#pragma once
#include "Piece.h"
#include "Move.h"
#include <array>
#include <string>
#include <vector>

class Board {
public:
    std::array<std::array<Piece, 8>, 8> cells{};

    Color sideToMove = Color::White;

    bool castleWK = true, castleWQ = true;
    bool castleBK = true, castleBQ = true;

    Square enPassantTarget; // invalid if none

    int halfMoveClock = 0;
    int fullMoveNumber = 1;

    Board();
    void loadFen(const std::string& fen);
    std::string toFen() const;

    Piece& at(int row, int col) { return cells[row][col]; }
    const Piece& at(int row, int col) const { return cells[row][col]; }
    Piece& at(Square s) { return cells[s.row][s.col]; }
    const Piece& at(Square s) const { return cells[s.row][s.col]; }

    void makeMove(Move& move);
    void undoMove(const Move& move);

    Square kingSquare(Color c) const;

    static const std::string startFen;
};
