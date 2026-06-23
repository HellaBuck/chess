#include "Board.h"
#include <sstream>
#include <stdexcept>

const std::string Board::startFen =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

static PieceType charToPieceType(char c) {
    switch (std::tolower(c)) {
        case 'p': return PieceType::Pawn;
        case 'n': return PieceType::Knight;
        case 'b': return PieceType::Bishop;
        case 'r': return PieceType::Rook;
        case 'q': return PieceType::Queen;
        case 'k': return PieceType::King;
        default:  return PieceType::None;
    }
}

static char pieceTypeToChar(PieceType t) {
    switch (t) {
        case PieceType::Pawn:   return 'p';
        case PieceType::Knight: return 'n';
        case PieceType::Bishop: return 'b';
        case PieceType::Rook:   return 'r';
        case PieceType::Queen:  return 'q';
        case PieceType::King:   return 'k';
        default:                return '.';
    }
}

Board::Board() {
    loadFen(startFen);
}

void Board::loadFen(const std::string& fen) {
    for (auto& row : cells)
        for (auto& cell : row)
            cell = Piece{};

    std::istringstream ss(fen);
    std::string piecePart, side, castle, ep, half, full;
    ss >> piecePart >> side >> castle >> ep >> half >> full;

    int row = 7, col = 0;
    for (char c : piecePart) {
        if (c == '/') { --row; col = 0; }
        else if (std::isdigit(c)) { col += c - '0'; }
        else {
            Piece p;
            p.type  = charToPieceType(c);
            p.color = std::isupper(c) ? Color::White : Color::Black;
            cells[row][col] = p;
            ++col;
        }
    }

    sideToMove = (side == "w") ? Color::White : Color::Black;

    castleWK = castle.find('K') != std::string::npos;
    castleWQ = castle.find('Q') != std::string::npos;
    castleBK = castle.find('k') != std::string::npos;
    castleBQ = castle.find('q') != std::string::npos;

    enPassantTarget = Square{};
    if (ep != "-" && ep.size() == 2) {
        enPassantTarget.col = ep[0] - 'a';
        enPassantTarget.row = ep[1] - '1';
    }

    halfMoveClock  = half.empty() ? 0  : std::stoi(half);
    fullMoveNumber = full.empty() ? 1  : std::stoi(full);
}

std::string Board::toFen() const {
    std::string fen;
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int c = 0; c < 8; ++c) {
            const Piece& p = cells[r][c];
            if (p.isEmpty()) { ++empty; }
            else {
                if (empty) { fen += std::to_string(empty); empty = 0; }
                char ch = pieceTypeToChar(p.type);
                fen += (p.color == Color::White) ? std::toupper(ch) : ch;
            }
        }
        if (empty) fen += std::to_string(empty);
        if (r > 0) fen += '/';
    }

    fen += (sideToMove == Color::White) ? " w " : " b ";

    std::string castle;
    if (castleWK) castle += 'K';
    if (castleWQ) castle += 'Q';
    if (castleBK) castle += 'k';
    if (castleBQ) castle += 'q';
    fen += castle.empty() ? "-" : castle;

    if (enPassantTarget.valid())
        fen += std::string(" ") + char('a' + enPassantTarget.col) + char('1' + enPassantTarget.row);
    else
        fen += " -";

    fen += " " + std::to_string(halfMoveClock) + " " + std::to_string(fullMoveNumber);
    return fen;
}

void Board::makeMove(Move& move) {
    // Save state for undo
    move.capturedPiece    = at(move.to);
    move.enPassantBefore  = enPassantTarget;
    move.castleWK         = castleWK;
    move.castleWQ         = castleWQ;
    move.castleBK         = castleBK;
    move.castleBQ         = castleBQ;
    move.halfMoveClock    = halfMoveClock;

    Piece moving = at(move.from);

    // Half-move clock
    if (moving.type == PieceType::Pawn || !at(move.to).isEmpty())
        halfMoveClock = 0;
    else
        ++halfMoveClock;

    // En passant target update
    enPassantTarget = Square{};
    if (moving.type == PieceType::Pawn) {
        int dr = move.to.row - move.from.row;
        if (std::abs(dr) == 2)
            enPassantTarget = { (move.from.row + move.to.row) / 2, move.from.col };
    }

    // En passant capture
    if (move.isEnPassant) {
        int captRow = move.from.row;
        move.capturedPiece = at(captRow, move.to.col);
        at(captRow, move.to.col) = Piece{};
    }

    // Castling rook moves
    if (move.isCastleKingside) {
        int r = move.from.row;
        at(r, 5) = at(r, 7);
        at(r, 7) = Piece{};
    }
    if (move.isCastleQueenside) {
        int r = move.from.row;
        at(r, 3) = at(r, 0);
        at(r, 0) = Piece{};
    }

    // Castling rights
    if (moving.type == PieceType::King) {
        if (moving.color == Color::White) { castleWK = false; castleWQ = false; }
        else                              { castleBK = false; castleBQ = false; }
    }
    if (moving.type == PieceType::Rook) {
        if (move.from.row == 0) {
            if (move.from.col == 0) castleWQ = false;
            if (move.from.col == 7) castleWK = false;
        }
        if (move.from.row == 7) {
            if (move.from.col == 0) castleBQ = false;
            if (move.from.col == 7) castleBK = false;
        }
    }
    // If a rook is captured
    if (move.to.row == 0 && move.to.col == 0) castleWQ = false;
    if (move.to.row == 0 && move.to.col == 7) castleWK = false;
    if (move.to.row == 7 && move.to.col == 0) castleBQ = false;
    if (move.to.row == 7 && move.to.col == 7) castleBK = false;

    // Move piece
    at(move.to)   = moving;
    at(move.from) = Piece{};

    // Promotion
    if (move.isPromotion)
        at(move.to).type = move.promoteTo;

    // Side to move
    if (sideToMove == Color::Black) ++fullMoveNumber;
    sideToMove = opposite(sideToMove);
}

void Board::undoMove(const Move& move) {
    sideToMove = opposite(sideToMove);
    if (sideToMove == Color::Black) --fullMoveNumber;

    Piece moved = at(move.to);

    // Undo promotion
    if (move.isPromotion)
        moved.type = PieceType::Pawn;

    at(move.from) = moved;
    at(move.to)   = move.capturedPiece;

    // Undo en passant capture
    if (move.isEnPassant) {
        at(move.to) = Piece{};
        int captRow = move.from.row;
        at(captRow, move.to.col) = Piece{ PieceType::Pawn, opposite(sideToMove) };
    }

    // Undo castling rook
    if (move.isCastleKingside) {
        int r = move.from.row;
        at(r, 7) = at(r, 5);
        at(r, 5) = Piece{};
    }
    if (move.isCastleQueenside) {
        int r = move.from.row;
        at(r, 0) = at(r, 3);
        at(r, 3) = Piece{};
    }

    enPassantTarget = move.enPassantBefore;
    castleWK        = move.castleWK;
    castleWQ        = move.castleWQ;
    castleBK        = move.castleBK;
    castleBQ        = move.castleBQ;
    halfMoveClock   = move.halfMoveClock;
}

Square Board::kingSquare(Color c) const {
    for (int r = 0; r < 8; ++r)
        for (int col = 0; col < 8; ++col)
            if (cells[r][col].type == PieceType::King && cells[r][col].color == c)
                return { r, col };
    return {};
}
