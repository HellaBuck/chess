#include "AI.h"
#include "MoveGenerator.h"
#include <algorithm>
#include <limits>
#include <random>

// Centipawn piece values
int AI::pieceValue(PieceType t) {
    switch (t) {
        case PieceType::Pawn:   return 100;
        case PieceType::Knight: return 320;
        case PieceType::Bishop: return 330;
        case PieceType::Rook:   return 500;
        case PieceType::Queen:  return 900;
        case PieceType::King:   return 20000;
        default: return 0;
    }
}

// Piece-square tables indexed [row][col], row=0 = rank 1 (white home rank)
static const int pawnPST[8][8] = {
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 5, 10, 10,-20,-20, 10, 10,  5},
    { 5, -5,-10,  0,  0,-10, -5,  5},
    { 0,  0,  0, 20, 20,  0,  0,  0},
    { 5,  5, 10, 25, 25, 10,  5,  5},
    {10, 10, 20, 30, 30, 20, 10, 10},
    {50, 50, 50, 50, 50, 50, 50, 50},
    { 0,  0,  0,  0,  0,  0,  0,  0},
};
static const int knightPST[8][8] = {
    {-50,-40,-30,-30,-30,-30,-40,-50},
    {-40,-20,  0,  0,  0,  0,-20,-40},
    {-30,  0, 10, 15, 15, 10,  0,-30},
    {-30,  5, 15, 20, 20, 15,  5,-30},
    {-30,  0, 15, 20, 20, 15,  0,-30},
    {-30,  5, 10, 15, 15, 10,  5,-30},
    {-40,-20,  0,  5,  5,  0,-20,-40},
    {-50,-40,-30,-30,-30,-30,-40,-50},
};
static const int bishopPST[8][8] = {
    {-20,-10,-10,-10,-10,-10,-10,-20},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-10,  0,  5, 10, 10,  5,  0,-10},
    {-10,  5,  5, 10, 10,  5,  5,-10},
    {-10,  0, 10, 10, 10, 10,  0,-10},
    {-10, 10, 10, 10, 10, 10, 10,-10},
    {-10,  5,  0,  0,  0,  0,  5,-10},
    {-20,-10,-10,-10,-10,-10,-10,-20},
};
static const int rookPST[8][8] = {
    { 0,  0,  0,  5,  5,  0,  0,  0},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    { 5, 10, 10, 10, 10, 10, 10,  5},
    { 0,  0,  0,  0,  0,  0,  0,  0},
};
static const int queenPST[8][8] = {
    {-20,-10,-10, -5, -5,-10,-10,-20},
    {-10,  0,  5,  0,  0,  0,  0,-10},
    {-10,  5,  5,  5,  5,  5,  0,-10},
    {  0,  0,  5,  5,  5,  5,  0, -5},
    { -5,  0,  5,  5,  5,  5,  0, -5},
    {-10,  0,  5,  5,  5,  5,  0,-10},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-20,-10,-10, -5, -5,-10,-10,-20},
};
static const int kingPST[8][8] = {
    { 20, 30, 10,  0,  0, 10, 30, 20},
    { 20, 20,  0,  0,  0,  0, 20, 20},
    {-10,-20,-20,-20,-20,-20,-20,-10},
    {-20,-30,-30,-40,-40,-30,-30,-20},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
};

int AI::pstBonus(PieceType t, Color c, Square sq) {
    int r   = (c == Color::White) ? sq.row : (7 - sq.row);
    int col = sq.col;
    switch (t) {
        case PieceType::Pawn:   return pawnPST[r][col];
        case PieceType::Knight: return knightPST[r][col];
        case PieceType::Bishop: return bishopPST[r][col];
        case PieceType::Rook:   return rookPST[r][col];
        case PieceType::Queen:  return queenPST[r][col];
        case PieceType::King:   return kingPST[r][col];
        default: return 0;
    }
}

int AI::evaluate(const Board& board, Color aiColor) {
    int score = 0;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            const Piece& p = board.at(r, c);
            if (p.isEmpty()) continue;
            int val = pieceValue(p.type) + pstBonus(p.type, p.color, {r, c});
            score += (p.color == aiColor) ? val : -val;
        }
    return score;
}

int AI::moveScore(const Board& board, const Move& m) {
    if (!board.at(m.to).isEmpty())
        return 10 * pieceValue(board.at(m.to).type) - pieceValue(board.at(m.from).type);
    if (m.isPromotion)
        return pieceValue(m.promoteTo);
    return 0;
}

int AI::minimax(Board& board, int depth, int alpha, int beta, Color aiColor) {
    bool maximizing = (board.sideToMove == aiColor);

    if (MoveGenerator::hasInsufficientMaterial(board)) return 0;
    if (board.halfMoveClock >= 100) return 0;

    auto moves = MoveGenerator::legalMoves(board, board.sideToMove);

    if (moves.empty()) {
        if (MoveGenerator::isInCheck(board, board.sideToMove))
            return maximizing ? (-100000 - depth) : (100000 + depth);
        return 0; // stalemate
    }

    if (depth == 0) return evaluate(board, aiColor);

    // Move ordering: high-value captures and promotions first
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        return moveScore(board, a) > moveScore(board, b);
    });

    if (maximizing) {
        int best = std::numeric_limits<int>::min() / 2;
        for (Move& m : moves) {
            board.makeMove(m);
            int score = minimax(board, depth - 1, alpha, beta, aiColor);
            board.undoMove(m);
            if (score > best) best = score;
            if (best > alpha) alpha = best;
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max() / 2;
        for (Move& m : moves) {
            board.makeMove(m);
            int score = minimax(board, depth - 1, alpha, beta, aiColor);
            board.undoMove(m);
            if (score < best) best = score;
            if (best < beta) beta = best;
            if (beta <= alpha) break;
        }
        return best;
    }
}

Move AI::bestMove(Board board, int depth) {
    Color aiColor = board.sideToMove;
    auto moves = MoveGenerator::legalMoves(board, aiColor);
    if (moves.empty()) return Move{};

    // Shuffle first so equal-scored moves vary between games
    static std::mt19937 rng(std::random_device{}());
    std::shuffle(moves.begin(), moves.end(), rng);

    int best  = std::numeric_limits<int>::min() / 2;
    int alpha = std::numeric_limits<int>::min() / 2;
    int beta  = std::numeric_limits<int>::max() / 2;
    Move result = moves[0];

    for (Move& m : moves) {
        board.makeMove(m);
        int score = minimax(board, depth - 1, alpha, beta, aiColor);
        board.undoMove(m);
        if (score > best) {
            best   = score;
            result = m;
        }
        if (best > alpha) alpha = best;
    }
    return result;
}
