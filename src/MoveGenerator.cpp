#include "MoveGenerator.h"
#include <algorithm>

static bool inBounds(int r, int c) { return r >= 0 && r < 8 && c >= 0 && c < 8; }

void MoveGenerator::addPawnMoves(const Board& board, Square from, std::vector<Move>& out) {
    const Piece& p = board.at(from);
    int dir     = (p.color == Color::White) ? 1 : -1;
    int startRow = (p.color == Color::White) ? 1 : 6;
    int promoRow = (p.color == Color::White) ? 7 : 0;

    auto addPawnMove = [&](Square to, bool isPromo) {
        if (isPromo) {
            for (auto pt : { PieceType::Queen, PieceType::Rook,
                             PieceType::Bishop, PieceType::Knight }) {
                Move m; m.from = from; m.to = to;
                m.isPromotion = true; m.promoteTo = pt;
                out.push_back(m);
            }
        } else {
            Move m; m.from = from; m.to = to;
            out.push_back(m);
        }
    };

    // Push one
    Square one{ from.row + dir, from.col };
    if (inBounds(one.row, one.col) && board.at(one).isEmpty()) {
        addPawnMove(one, one.row == promoRow);
        // Push two
        if (from.row == startRow) {
            Square two{ from.row + 2 * dir, from.col };
            if (board.at(two).isEmpty()) {
                Move m; m.from = from; m.to = two;
                out.push_back(m);
            }
        }
    }

    // Captures
    for (int dc : { -1, 1 }) {
        Square cap{ from.row + dir, from.col + dc };
        if (!inBounds(cap.row, cap.col)) continue;
        bool normalCap  = board.at(cap).isEnemy(p.color);
        bool epCap      = board.enPassantTarget.valid() && board.enPassantTarget == cap;
        if (normalCap) {
            addPawnMove(cap, cap.row == promoRow);
        } else if (epCap) {
            Move m; m.from = from; m.to = cap; m.isEnPassant = true;
            out.push_back(m);
        }
    }
}

void MoveGenerator::addKnightMoves(const Board& board, Square from, std::vector<Move>& out) {
    const Piece& p = board.at(from);
    static const int dr[] = { 2, 2,-2,-2, 1, 1,-1,-1 };
    static const int dc[] = { 1,-1, 1,-1, 2,-2, 2,-2 };
    for (int i = 0; i < 8; ++i) {
        int r = from.row + dr[i], c = from.col + dc[i];
        if (!inBounds(r, c)) continue;
        const Piece& dest = board.at(r, c);
        if (!dest.isEmpty() && dest.color == p.color) continue;
        Move m; m.from = from; m.to = { r, c };
        out.push_back(m);
    }
}

void MoveGenerator::addSlidingMoves(const Board& board, Square from,
                                    std::vector<Move>& out, bool rook, bool bishop) {
    const Piece& p = board.at(from);
    const int rookDirs[4][2]   = {{1,0},{-1,0},{0,1},{0,-1}};
    const int bishopDirs[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};

    auto slide = [&](const int dirs[][2], int n) {
        for (int d = 0; d < n; ++d) {
            for (int step = 1; step < 8; ++step) {
                int r = from.row + dirs[d][0] * step;
                int c = from.col + dirs[d][1] * step;
                if (!inBounds(r, c)) break;
                const Piece& dest = board.at(r, c);
                if (!dest.isEmpty() && dest.color == p.color) break;
                Move m; m.from = from; m.to = { r, c };
                out.push_back(m);
                if (!dest.isEmpty()) break;
            }
        }
    };

    if (rook)   slide(rookDirs,   4);
    if (bishop) slide(bishopDirs, 4);
}

bool MoveGenerator::isSquareAttacked(Board& board, Square sq, Color byColor) {
    // Generate all pseudo moves for byColor and see if any land on sq
    // (cheaper: check each piece type pattern directly)
    // Knight
    static const int knDr[] = { 2, 2,-2,-2, 1, 1,-1,-1 };
    static const int knDc[] = { 1,-1, 1,-1, 2,-2, 2,-2 };
    for (int i = 0; i < 8; ++i) {
        int r = sq.row + knDr[i], c = sq.col + knDc[i];
        if (inBounds(r, c)) {
            const Piece& p = board.at(r, c);
            if (p.type == PieceType::Knight && p.color == byColor) return true;
        }
    }
    // Sliding
    const int rookDirs[4][2]   = {{1,0},{-1,0},{0,1},{0,-1}};
    const int bishopDirs[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    auto checkSlide = [&](const int dirs[][2], int n, PieceType pt1, PieceType pt2) {
        for (int d = 0; d < n; ++d)
            for (int step = 1; step < 8; ++step) {
                int r = sq.row + dirs[d][0]*step, c = sq.col + dirs[d][1]*step;
                if (!inBounds(r,c)) break;
                const Piece& p = board.at(r, c);
                if (p.isEmpty()) continue;
                if (p.color == byColor && (p.type == pt1 || p.type == pt2)) return true;
                break;
            }
        return false;
    };
    if (checkSlide(rookDirs,   4, PieceType::Rook,   PieceType::Queen)) return true;
    if (checkSlide(bishopDirs, 4, PieceType::Bishop, PieceType::Queen)) return true;
    // King
    for (int dr = -1; dr <= 1; ++dr)
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int r = sq.row+dr, c = sq.col+dc;
            if (inBounds(r,c)) {
                const Piece& p = board.at(r,c);
                if (p.type == PieceType::King && p.color == byColor) return true;
            }
        }
    // Pawn
    int pawnDir = (byColor == Color::White) ? -1 : 1;
    for (int dc : {-1, 1}) {
        int r = sq.row + pawnDir, c = sq.col + dc;
        if (inBounds(r,c)) {
            const Piece& p = board.at(r,c);
            if (p.type == PieceType::Pawn && p.color == byColor) return true;
        }
    }
    return false;
}

void MoveGenerator::addKingMoves(Board& board, Square from, std::vector<Move>& out) {
    const Piece& p = board.at(from);
    Color enemy = opposite(p.color);

    for (int dr = -1; dr <= 1; ++dr)
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int r = from.row+dr, c = from.col+dc;
            if (!inBounds(r,c)) continue;
            const Piece& dest = board.at(r,c);
            if (!dest.isEmpty() && dest.color == p.color) continue;
            Move m; m.from = from; m.to = {r,c};
            out.push_back(m);
        }

    // Castling
    int r = from.row;
    bool wk = (p.color == Color::White);
    bool ckRight  = wk ? board.castleWK : board.castleBK;
    bool ckLeft   = wk ? board.castleWQ : board.castleBQ;

    if (ckRight &&
        board.at(r, 5).isEmpty() && board.at(r, 6).isEmpty() &&
        !isSquareAttacked(board, {r, 4}, enemy) &&
        !isSquareAttacked(board, {r, 5}, enemy) &&
        !isSquareAttacked(board, {r, 6}, enemy)) {
        Move m; m.from = from; m.to = {r, 6}; m.isCastleKingside = true;
        out.push_back(m);
    }
    if (ckLeft &&
        board.at(r, 3).isEmpty() && board.at(r, 2).isEmpty() && board.at(r, 1).isEmpty() &&
        !isSquareAttacked(board, {r, 4}, enemy) &&
        !isSquareAttacked(board, {r, 3}, enemy) &&
        !isSquareAttacked(board, {r, 2}, enemy)) {
        Move m; m.from = from; m.to = {r, 2}; m.isCastleQueenside = true;
        out.push_back(m);
    }
}

std::vector<Move> MoveGenerator::pseudoMoves(const Board& board, Color color) {
    std::vector<Move> moves;
    moves.reserve(64);
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            const Piece& p = board.at(r, c);
            if (p.isEmpty() || p.color != color) continue;
            Square from{r, c};
            switch (p.type) {
                case PieceType::Pawn:   addPawnMoves(board, from, moves); break;
                case PieceType::Knight: addKnightMoves(board, from, moves); break;
                case PieceType::Bishop: addSlidingMoves(board, from, moves, false, true); break;
                case PieceType::Rook:   addSlidingMoves(board, from, moves, true,  false); break;
                case PieceType::Queen:  addSlidingMoves(board, from, moves, true,  true); break;
                default: break;
            }
        }
    return moves;
}

bool MoveGenerator::isInCheck(Board& board, Color color) {
    Square ks = board.kingSquare(color);
    if (!ks.valid()) return false;
    return isSquareAttacked(board, ks, opposite(color));
}

std::vector<Move> MoveGenerator::legalMoves(Board& board, Color color) {
    // King moves need mutable board for attack checks
    std::vector<Move> pseudo = pseudoMoves(board, color);

    // Add king castling (needs board mutability for attack checks)
    Square ks = board.kingSquare(color);
    if (ks.valid()) addKingMoves(board, ks, pseudo);

    std::vector<Move> legal;
    legal.reserve(pseudo.size());
    for (Move& m : pseudo) {
        board.makeMove(m);
        if (!isInCheck(board, color))
            legal.push_back(m);
        board.undoMove(m);
    }
    return legal;
}

std::vector<Move> MoveGenerator::legalMovesFrom(Board& board, Square from) {
    std::vector<Move> all = legalMoves(board, board.at(from).color);
    std::vector<Move> result;
    for (const Move& m : all)
        if (m.from == from)
            result.push_back(m);
    return result;
}

bool MoveGenerator::isCheckmate(Board& board, Color color) {
    return isInCheck(board, color) && legalMoves(board, color).empty();
}

bool MoveGenerator::isStalemate(Board& board, Color color) {
    return !isInCheck(board, color) && legalMoves(board, color).empty();
}

bool MoveGenerator::hasInsufficientMaterial(const Board& board) {
    int wMinors = 0, bMinors = 0;
    bool wRookOrMore = false, bRookOrMore = false;
    bool wPawn = false, bPawn = false;

    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            const Piece& p = board.at(r, c);
            if (p.isEmpty() || p.type == PieceType::King) continue;
            bool w = p.color == Color::White;
            if (p.type == PieceType::Pawn)                          (w ? wPawn : bPawn) = true;
            else if (p.type == PieceType::Rook || p.type == PieceType::Queen)
                                                                    (w ? wRookOrMore : bRookOrMore) = true;
            else                                                    ++(w ? wMinors : bMinors);
        }

    if (wPawn || bPawn || wRookOrMore || bRookOrMore) return false;
    // K vs K, K+minor vs K, K+minor vs K+minor
    return (wMinors <= 1 && bMinors <= 1);
}
