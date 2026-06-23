#include "UI.h"
#include <filesystem>
#include <algorithm>
#include <sstream>

namespace fs = std::filesystem;

UI::UI(Game& game)
    : game(game)
    , window(sf::VideoMode(WIN_W, WIN_H), "Chess", sf::Style::Titlebar | sf::Style::Close)
{
    window.setFramerateLimit(60);
    loadAssets();
}

void UI::loadAssets() {
    // Font
    std::vector<std::string> fontPaths = {
        "assets/fonts/arial.ttf",
        "assets/fonts/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf"
    };
    for (const auto& fp : fontPaths)
        if (font.loadFromFile(fp)) break;

    // Pieces  (expects e.g. assets/pieces/wp.png  bq.png etc.)
    const std::string colorStr[] = { "w", "b" };
    const std::string typeStr[]  = { "p","n","b","r","q","k" };
    for (auto& cs : colorStr)
        for (auto& ts : typeStr) {
            std::string key = cs + ts;
            sf::Texture tex;
            if (tex.loadFromFile("assets/pieces/" + key + ".png")) {
                tex.setSmooth(true);
                textures[key] = std::move(tex);
            }
        }
}

void UI::run() {
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event))
            handleEvent(event);

        render();
    }
}

void UI::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::Closed)
        window.close();

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Z && event.key.control)
            game.undoLastMove();
        if (event.key.code == sf::Keyboard::F)
            flipped = !flipped;
        if (event.key.code == sf::Keyboard::R)
            game.reset();
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);

        if (game.state == GameState::Promotion) {
            handlePromotionClick(pixel);
        } else if (game.state == GameState::Playing) {
            handleClick(pixel);
        } else {
            // Game over — click 'New Game' area
            if (pixel.x > BOARD_W && pixel.y > WIN_H - 60)
                game.reset();
        }
    }
}

void UI::handleClick(sf::Vector2i pixel) {
    if (pixel.x >= BOARD_W) {
        // Panel buttons
        if (pixel.y > WIN_H - 120 && pixel.y < WIN_H - 80)
            game.undoLastMove();
        if (pixel.y > WIN_H - 70 && pixel.y < WIN_H - 30)
            game.offerDraw();
        return;
    }
    Square sq = pixelToSquare(pixel);
    if (sq.valid())
        game.selectSquare(sq);
}

void UI::handlePromotionClick(sf::Vector2i pixel) {
    // Overlay: 4 pieces drawn horizontally in the center
    const std::vector<PieceType> choices = {
        PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight
    };
    int startX = BOARD_W / 2 - 2 * CELL;
    int startY = WIN_H / 2 - CELL / 2;
    for (int i = 0; i < 4; ++i) {
        sf::IntRect rect(startX + i * CELL, startY, CELL, CELL);
        if (rect.contains(pixel.x, pixel.y)) {
            game.confirmPromotion(choices[i]);
            return;
        }
    }
}

Square UI::pixelToSquare(sf::Vector2i pixel) const {
    int col = pixel.x / CELL;
    int row = pixel.y / CELL;
    if (flipped) { col = 7 - col; row = row; }
    else          { row = 7 - row; }
    if (col < 0 || col > 7 || row < 0 || row > 7) return {};
    return { row, col };
}

sf::Vector2f UI::squareToPixel(Square sq) const {
    float x, y;
    if (flipped) {
        x = (7 - sq.col) * CELL;
        y = sq.row * CELL;
    } else {
        x = sq.col * CELL;
        y = (7 - sq.row) * CELL;
    }
    return { x, y };
}

std::string UI::pieceKey(Piece p) const {
    std::string key;
    key += (p.color == Color::White) ? 'w' : 'b';
    switch (p.type) {
        case PieceType::Pawn:   key += 'p'; break;
        case PieceType::Knight: key += 'n'; break;
        case PieceType::Bishop: key += 'b'; break;
        case PieceType::Rook:   key += 'r'; break;
        case PieceType::Queen:  key += 'q'; break;
        case PieceType::King:   key += 'k'; break;
        default: break;
    }
    return key;
}

void UI::render() {
    window.clear(sf::Color(30, 30, 30));
    drawBoard();
    drawHighlights();
    drawPieces();
    drawPanel();
    if (game.state == GameState::Promotion)  drawPromotionOverlay();
    if (game.state == GameState::WhiteWins ||
        game.state == GameState::BlackWins  ||
        game.state == GameState::Draw)       drawGameOverOverlay();
    window.display();
}

void UI::drawBoard() {
    sf::RectangleShape cell(sf::Vector2f(CELL, CELL));
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            cell.setFillColor(boardColors[(r + c) % 2 == 0 ? 1 : 0]);
            auto pos = squareToPixel({r, c});
            cell.setPosition(pos);
            window.draw(cell);
        }

    // Rank / file labels
    if (!font.getInfo().family.empty()) {
        for (int i = 0; i < 8; ++i) {
            sf::Text t;
            t.setFont(font);
            t.setCharacterSize(12);
            // file
            char file = 'a' + (flipped ? 7 - i : i);
            t.setString(std::string(1, file));
            t.setFillColor(boardColors[(i % 2 == 0) ? 0 : 1]);
            t.setPosition(i * CELL + 2, WIN_H - 16.f);
            window.draw(t);
            // rank
            char rank = '1' + (flipped ? i : 7 - i);
            t.setString(std::string(1, rank));
            t.setFillColor(boardColors[(i % 2 == 0) ? 0 : 1]);
            t.setPosition(2.f, i * CELL + 2);
            window.draw(t);
        }
    }
}

void UI::drawHighlights() {
    sf::RectangleShape overlay(sf::Vector2f(CELL, CELL));

    // Last move
    if (!game.history.empty()) {
        const Move& last = game.history.back();
        for (Square sq : { last.from, last.to }) {
            overlay.setFillColor(lastMoveColor);
            overlay.setPosition(squareToPixel(sq));
            window.draw(overlay);
        }
    }

    // King in check
    if (MoveGenerator::isInCheck(game.board, game.board.sideToMove)) {
        Square ks = game.board.kingSquare(game.board.sideToMove);
        overlay.setFillColor(checkColor);
        overlay.setPosition(squareToPixel(ks));
        window.draw(overlay);
    }

    // Selected square
    if (game.selectedSquare.valid()) {
        overlay.setFillColor(highlightColor);
        overlay.setPosition(squareToPixel(game.selectedSquare));
        window.draw(overlay);

        // Legal move dots
        for (const Move& m : game.selectedMoves) {
            bool isCapture = !game.board.at(m.to).isEmpty();
            sf::Vector2f center = squareToPixel(m.to) + sf::Vector2f(CELL / 2.f, CELL / 2.f);
            if (!isCapture) {
                sf::CircleShape dot(CELL * 0.15f);
                dot.setFillColor(dotColor);
                dot.setOrigin(CELL * 0.15f, CELL * 0.15f);
                dot.setPosition(center);
                window.draw(dot);
            } else {
                sf::CircleShape ring(CELL * 0.48f);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineColor(dotColor);
                ring.setOutlineThickness(CELL * 0.08f);
                ring.setOrigin(CELL * 0.48f, CELL * 0.48f);
                ring.setPosition(center);
                window.draw(ring);
            }
        }
    }
}

void UI::drawPieces() {
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            Piece p = game.board.at(r, c);
            if (p.isEmpty()) continue;
            std::string key = pieceKey(p);
            auto it = textures.find(key);
            if (it == textures.end()) {
                // Fallback: draw Unicode glyph
                if (font.getInfo().family.empty()) continue;
                static const std::map<PieceType, std::string> glyphs = {
                    {PieceType::King,"K"},{PieceType::Queen,"Q"},
                    {PieceType::Rook,"R"},{PieceType::Bishop,"B"},
                    {PieceType::Knight,"N"},{PieceType::Pawn,"P"}
                };
                sf::Text t;
                t.setFont(font);
                t.setCharacterSize(54);
                t.setString(glyphs.at(p.type));
                t.setFillColor(p.color == Color::White ? sf::Color::White : sf::Color(30,30,30));
                if (p.color == Color::White) t.setOutlineColor(sf::Color(30,30,30));
                else                         t.setOutlineColor(sf::Color::White);
                t.setOutlineThickness(1.5f);
                auto pos = squareToPixel({r,c});
                auto bounds = t.getLocalBounds();
                t.setPosition(pos.x + (CELL - bounds.width)/2 - bounds.left,
                              pos.y + (CELL - bounds.height)/2 - bounds.top - 4);
                window.draw(t);
                continue;
            }
            sf::Sprite sprite(it->second);
            auto pos = squareToPixel({r, c});
            float scale = (float)CELL / it->second.getSize().x;
            sprite.setScale(scale, scale);
            sprite.setPosition(pos);
            window.draw(sprite);
        }
}

void UI::drawPanel() {
    sf::RectangleShape panel(sf::Vector2f(PANEL_W, WIN_H));
    panel.setPosition(BOARD_W, 0);
    panel.setFillColor(sf::Color(40, 40, 40));
    window.draw(panel);

    if (font.getInfo().family.empty()) return;

    // Title
    sf::Text title;
    title.setFont(font);
    title.setCharacterSize(18);
    title.setFillColor(sf::Color(200, 200, 200));
    title.setString("Moves");
    title.setPosition(BOARD_W + 10, 8);
    window.draw(title);

    // Move history
    int visibleRows = (WIN_H - 100) / 18;
    int startIdx = std::max(0, (int)game.sanHistory.size() - visibleRows + (game.sanHistory.size() % 2 != 0 ? 1 : 0));
    startIdx -= startIdx % 2;

    float y = 34.f;
    for (int i = startIdx; i < (int)game.sanHistory.size(); i += 2) {
        sf::Text moveNum;
        moveNum.setFont(font);
        moveNum.setCharacterSize(13);
        moveNum.setFillColor(sf::Color(120, 120, 120));
        moveNum.setString(std::to_string(i / 2 + 1) + ".");
        moveNum.setPosition(BOARD_W + 6, y);
        window.draw(moveNum);

        sf::Text wMove;
        wMove.setFont(font);
        wMove.setCharacterSize(13);
        wMove.setFillColor(sf::Color(230, 230, 230));
        wMove.setString(game.sanHistory[i]);
        wMove.setPosition(BOARD_W + 36, y);
        window.draw(wMove);

        if (i + 1 < (int)game.sanHistory.size()) {
            sf::Text bMove;
            bMove.setFont(font);
            bMove.setCharacterSize(13);
            bMove.setFillColor(sf::Color(230, 230, 230));
            bMove.setString(game.sanHistory[i + 1]);
            bMove.setPosition(BOARD_W + 120, y);
            window.draw(bMove);
        }
        y += 18.f;
    }

    // Turn indicator
    sf::Text turnText;
    turnText.setFont(font);
    turnText.setCharacterSize(14);
    bool whiteTurn = game.board.sideToMove == Color::White;
    turnText.setFillColor(whiteTurn ? sf::Color::White : sf::Color(100,100,100));
    turnText.setString(whiteTurn ? "White to move" : "Black to move");
    turnText.setPosition(BOARD_W + 10, WIN_H - 140.f);
    window.draw(turnText);

    // Undo button
    auto drawButton = [&](float y2, const std::string& label, sf::Color bg) {
        sf::RectangleShape btn(sf::Vector2f(PANEL_W - 20, 34));
        btn.setPosition(BOARD_W + 10, y2);
        btn.setFillColor(bg);
        window.draw(btn);
        sf::Text txt;
        txt.setFont(font);
        txt.setCharacterSize(13);
        txt.setFillColor(sf::Color::White);
        txt.setString(label);
        auto b = txt.getLocalBounds();
        txt.setPosition(BOARD_W + 10 + (PANEL_W - 20 - b.width) / 2 - b.left,
                        y2 + (34 - b.height) / 2 - b.top);
        window.draw(txt);
    };

    drawButton(WIN_H - 100.f, "Undo (Ctrl+Z)", sf::Color(70, 70, 90));
    drawButton(WIN_H -  58.f, "Draw",           sf::Color(70, 90, 70));
}

void UI::drawPromotionOverlay() {
    // Dimmed background
    sf::RectangleShape dim(sf::Vector2f(WIN_W, WIN_H));
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    window.draw(dim);

    const std::vector<PieceType> choices = {
        PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight
    };
    Color c = game.board.sideToMove; // side that's promoting is the one who just moved
    // Actually the pending promotion belongs to the player who was moving before
    // We detect by whose turn it was when promotion was triggered
    // (stored as the color of the pawn in pendingPromotion)
    Color promoColor = game.board.at(game.pendingPromotion.from).color;
    // The pawn hasn't moved yet (move is pending), so it's still on from-square

    int startX = BOARD_W / 2 - 2 * CELL;
    int startY = WIN_H / 2 - CELL / 2;

    sf::RectangleShape bg(sf::Vector2f(4 * CELL + 8, CELL + 8));
    bg.setPosition(startX - 4, startY - 4);
    bg.setFillColor(sf::Color(60, 60, 60));
    window.draw(bg);

    for (int i = 0; i < 4; ++i) {
        Piece p; p.type = choices[i]; p.color = promoColor;
        std::string key = pieceKey(p);
        float x = startX + i * CELL;

        sf::RectangleShape cell(sf::Vector2f(CELL, CELL));
        cell.setPosition(x, startY);
        cell.setFillColor(sf::Color(90, 90, 90));
        window.draw(cell);

        auto it = textures.find(key);
        if (it != textures.end()) {
            sf::Sprite sprite(it->second);
            float scale = (float)CELL / it->second.getSize().x;
            sprite.setScale(scale, scale);
            sprite.setPosition(x, startY);
            window.draw(sprite);
        } else if (!font.getInfo().family.empty()) {
            static const std::map<PieceType, std::string> glyphs = {
                {PieceType::Queen,"Q"},{PieceType::Rook,"R"},
                {PieceType::Bishop,"B"},{PieceType::Knight,"N"}
            };
            sf::Text t;
            t.setFont(font);
            t.setCharacterSize(54);
            t.setString(glyphs.at(choices[i]));
            t.setFillColor(promoColor == Color::White ? sf::Color::White : sf::Color(30,30,30));
            auto bounds = t.getLocalBounds();
            t.setPosition(x + (CELL - bounds.width)/2 - bounds.left,
                          startY + (CELL - bounds.height)/2 - bounds.top - 4);
            window.draw(t);
        }
    }

    if (!font.getInfo().family.empty()) {
        sf::Text hint;
        hint.setFont(font);
        hint.setCharacterSize(14);
        hint.setFillColor(sf::Color(200, 200, 200));
        hint.setString("Choose promotion piece");
        auto b = hint.getLocalBounds();
        hint.setPosition((BOARD_W - b.width) / 2.f - b.left, startY - 30.f);
        window.draw(hint);
    }
}

void UI::drawGameOverOverlay() {
    sf::RectangleShape dim(sf::Vector2f(WIN_W, WIN_H));
    dim.setFillColor(sf::Color(0, 0, 0, 140));
    window.draw(dim);

    if (font.getInfo().family.empty()) return;

    std::string line1, line2;
    switch (game.state) {
        case GameState::WhiteWins: line1 = "White wins!";    line2 = "Checkmate"; break;
        case GameState::BlackWins: line1 = "Black wins!";    line2 = "Checkmate"; break;
        case GameState::Draw:
            line1 = "Draw";
            switch (game.drawReason) {
                case DrawReason::Stalemate:            line2 = "Stalemate";              break;
                case DrawReason::FiftyMoves:           line2 = "50-move rule";           break;
                case DrawReason::InsufficientMaterial: line2 = "Insufficient material";  break;
                case DrawReason::Agreement:            line2 = "By agreement";           break;
                default: break;
            }
            break;
        default: break;
    }

    auto drawCentered = [&](const std::string& str, float y, unsigned int size, sf::Color color) {
        sf::Text t;
        t.setFont(font);
        t.setCharacterSize(size);
        t.setFillColor(color);
        t.setString(str);
        auto b = t.getLocalBounds();
        t.setPosition((BOARD_W - b.width) / 2.f - b.left, y);
        window.draw(t);
    };

    drawCentered(line1, WIN_H / 2.f - 60, 40, sf::Color::White);
    drawCentered(line2, WIN_H / 2.f,      22, sf::Color(200, 200, 200));
    drawCentered("R — New game  |  Ctrl+Z — Undo last", WIN_H / 2.f + 40, 16, sf::Color(160, 160, 160));
}
