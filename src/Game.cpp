#include "Game.h"
#include <sstream>

Game::Game() { reset(); }

void Game::reset() {
    board = Board();
    state = GameState::Playing;
    drawReason = DrawReason::None;
    history.clear();
    sanHistory.clear();
    selectedSquare = Square{};
    selectedMoves.clear();
}

bool Game::selectSquare(Square sq) {
    if (state != GameState::Playing) return false;

    const Piece& p = board.at(sq);

    // Clicking a piece of the current side
    if (!p.isEmpty() && p.color == board.sideToMove) {
        selectedSquare = sq;
        selectedMoves  = MoveGenerator::legalMovesFrom(board, sq);
        return true;
    }

    // Clicking a destination
    if (selectedSquare.valid()) {
        for (const Move& m : selectedMoves) {
            if (m.to == sq) {
                if (m.isPromotion) {
                    pendingPromotion = m;
                    state = GameState::Promotion;
                } else {
                    applyMove(m);
                }
                selectedSquare = Square{};
                selectedMoves.clear();
                return true;
            }
        }
        // Clicked elsewhere — deselect
        selectedSquare = Square{};
        selectedMoves.clear();
    }
    return false;
}

bool Game::applyMove(Move move) {
    auto legal = MoveGenerator::legalMoves(board, board.sideToMove);
    bool found = false;
    for (Move& lm : legal) {
        if (lm.from == move.from && lm.to == move.to &&
            (!move.isPromotion || lm.promoteTo == move.promoteTo)) {
            move = lm; found = true; break;
        }
    }
    if (!found) return false;

    std::string san = toSan(move, legal);
    board.makeMove(move);
    history.push_back(move);

    // Append check / mate annotation
    Color nextSide = board.sideToMove;
    if (MoveGenerator::isCheckmate(board, nextSide))      san += '#';
    else if (MoveGenerator::isInCheck(board, nextSide))   san += '+';
    sanHistory.push_back(san);

    checkGameOver();
    return true;
}

void Game::confirmPromotion(PieceType piece) {
    pendingPromotion.promoteTo = piece;
    state = GameState::Playing;
    applyMove(pendingPromotion);
}

void Game::undoLastMove() {
    if (history.empty() || state == GameState::Promotion) return;
    board.undoMove(history.back());
    history.pop_back();
    if (!sanHistory.empty()) sanHistory.pop_back();
    state = GameState::Playing;
    drawReason = DrawReason::None;
    selectedSquare = Square{};
    selectedMoves.clear();
}

void Game::offerDraw() {
    if (state == GameState::Playing) {
        state = GameState::Draw;
        drawReason = DrawReason::Agreement;
    }
}

void Game::checkGameOver() {
    Color side = board.sideToMove;
    if (MoveGenerator::isCheckmate(board, side)) {
        state = (side == Color::White) ? GameState::BlackWins : GameState::WhiteWins;
    } else if (MoveGenerator::isStalemate(board, side)) {
        state = GameState::Draw;
        drawReason = DrawReason::Stalemate;
    } else if (board.halfMoveClock >= 100) {
        state = GameState::Draw;
        drawReason = DrawReason::FiftyMoves;
    } else if (MoveGenerator::hasInsufficientMaterial(board)) {
        state = GameState::Draw;
        drawReason = DrawReason::InsufficientMaterial;
    }
}

std::string Game::toSan(const Move& move, const std::vector<Move>& legal) {
    if (move.isCastleKingside)  return "O-O";
    if (move.isCastleQueenside) return "O-O-O";

    const Piece& p = board.at(move.from);
    std::string san;

    auto typeChar = [](PieceType t) -> char {
        switch (t) {
            case PieceType::Knight: return 'N';
            case PieceType::Bishop: return 'B';
            case PieceType::Rook:   return 'R';
            case PieceType::Queen:  return 'Q';
            case PieceType::King:   return 'K';
            default: return '\0';
        }
    };

    char pc = typeChar(p.type);
    if (pc) san += pc;

    // Disambiguation
    if (p.type != PieceType::Pawn && p.type != PieceType::King) {
        bool sameCol = false, sameRow = false, ambig = false;
        for (const Move& m : legal) {
            if (m.from == move.from || m.to != move.to) continue;
            if (board.at(m.from).type != p.type) continue;
            ambig = true;
            if (m.from.col == move.from.col) sameCol = true;
            if (m.from.row == move.from.row) sameRow = true;
        }
        if (ambig) {
            if (!sameCol)      san += char('a' + move.from.col);
            else if (!sameRow) san += char('1' + move.from.row);
            else               { san += char('a' + move.from.col); san += char('1' + move.from.row); }
        }
    }

    bool isCapture = !board.at(move.to).isEmpty() || move.isEnPassant;
    if (p.type == PieceType::Pawn && isCapture)
        san += char('a' + move.from.col);
    if (isCapture) san += 'x';

    san += char('a' + move.to.col);
    san += char('1' + move.to.row);

    if (move.isPromotion) {
        san += '=';
        san += typeChar(move.promoteTo);
    }

    return san;
}

std::vector<Move> Game::legalMovesNow() const {
    Board copy = board;
    return MoveGenerator::legalMoves(copy, copy.sideToMove);
}
