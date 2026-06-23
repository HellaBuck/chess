#pragma once
#include "Board.h"
#include <vector>

class MoveGenerator {
public:
    static std::vector<Move> legalMoves(Board& board, Color color);
    static std::vector<Move> legalMovesFrom(Board& board, Square from);
    static bool isInCheck(Board& board, Color color);
    static bool isCheckmate(Board& board, Color color);
    static bool isStalemate(Board& board, Color color);
    static bool hasInsufficientMaterial(const Board& board);

private:
    static std::vector<Move> pseudoMoves(const Board& board, Color color);
    static void addPawnMoves(const Board& board, Square from, std::vector<Move>& out);
    static void addKnightMoves(const Board& board, Square from, std::vector<Move>& out);
    static void addSlidingMoves(const Board& board, Square from, std::vector<Move>& out, bool rook, bool bishop);
    static void addKingMoves(Board& board, Square from, std::vector<Move>& out);
    static bool isSquareAttacked(Board& board, Square sq, Color byColor);
};
