#pragma once

enum class PieceType { None, Pawn, Knight, Bishop, Rook, Queen, King };
enum class Color { None, White, Black };

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::None;

    bool isEmpty() const { return type == PieceType::None; }
    bool isEnemy(Color c) const { return !isEmpty() && color != c; }
};

inline Color opposite(Color c) {
    return c == Color::White ? Color::Black : Color::White;
}
