#pragma once
#include "Board.h"
#include "MoveGenerator.h"
#include <vector>
#include <string>

enum class GameState  { Playing, Promotion, WhiteWins, BlackWins, Draw };
enum class DrawReason { None, Stalemate, FiftyMoves, InsufficientMaterial, Agreement };
enum class GameMode   { PvP, PvAI };
enum class Difficulty { Easy = 2, Medium = 4, Hard = 6 };

class Game {
public:
    Board board;
    GameState  state      = GameState::Playing;
    DrawReason drawReason = DrawReason::None;

    GameMode   mode       = GameMode::PvP;
    Difficulty difficulty = Difficulty::Medium;
    Color      humanColor = Color::White;

    std::vector<Move>        history;
    std::vector<std::string> sanHistory;

    Square            selectedSquare;
    std::vector<Move> selectedMoves;

    Move pendingPromotion;

    Game();
    void reset();
    void resetWithSettings(GameMode m, Difficulty d, Color humanCol = Color::White);

    bool selectSquare(Square sq);
    bool applyMove(Move move);
    void confirmPromotion(PieceType piece);
    void undoLastMove();
    void offerDraw();

    bool isAiTurn() const;

    std::vector<Move> legalMovesNow() const;

private:
    void checkGameOver();
    std::string toSan(const Move& move, const std::vector<Move>& legal);
};
