#pragma once
#include "Board.h"
#include "Move.h"

class AI {
public:
    static Move bestMove(Board board, int depth);

private:
    static int evaluate(const Board& board, Color aiColor);
    static int minimax(Board& board, int depth, int alpha, int beta, Color aiColor);
    static int pieceValue(PieceType t);
    static int pstBonus(PieceType t, Color c, Square sq);
    static int moveScore(const Board& board, const Move& m);
};
