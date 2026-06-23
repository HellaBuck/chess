#pragma once
#include "Board.h"
#include "MoveGenerator.h"
#include <vector>
#include <string>

enum class GameState { Playing, Promotion, WhiteWins, BlackWins, Draw };
enum class DrawReason { None, Stalemate, FiftyMoves, InsufficientMaterial, Agreement };

class Game {
public:
    Board board;
    GameState state = GameState::Playing;
    DrawReason drawReason = DrawReason::None;

    std::vector<Move> history;
    std::vector<std::string> sanHistory;

    Square selectedSquare;
    std::vector<Move> selectedMoves; // legal moves from selectedSquare

    // Pending promotion
    Move pendingPromotion;

    Game();
    void reset();

    bool selectSquare(Square sq);
    bool applyMove(Move move);
    void confirmPromotion(PieceType piece);
    void undoLastMove();
    void offerDraw();

    std::vector<Move> legalMovesNow() const;

private:
    void checkGameOver();
    std::string toSan(const Move& move, const std::vector<Move>& legal);
};
