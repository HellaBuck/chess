#pragma once
#include "Piece.h"
#include <string>

struct Square {
    int row = -1;
    int col = -1;
    bool valid() const { return row >= 0 && row < 8 && col >= 0 && col < 8; }
    bool operator==(const Square& o) const { return row == o.row && col == o.col; }
    bool operator!=(const Square& o) const { return !(*this == o); }
};

struct Move {
    Square from;
    Square to;

    bool isCastleKingside  = false;
    bool isCastleQueenside = false;
    bool isEnPassant       = false;
    bool isPromotion       = false;

    PieceType promoteTo = PieceType::Queen;

    // Fields populated by Board::makeMove for undo
    Piece capturedPiece;
    Square enPassantBefore;
    bool castleWK = false, castleWQ = false, castleBK = false, castleBQ = false;
    int halfMoveClock = 0;
};
