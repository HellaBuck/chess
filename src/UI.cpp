#include "UI.h"
#include "AI.h"
#include <algorithm>
#include <chrono>
#include <sstream>

// Convert UTF-8 std::string → sf::String (needed on Windows with MSVC /utf-8)
static sf::String u8s(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end());
}

UI::UI(Game& game)
    : game(game)
    , window(sf::VideoMode(WIN_W, WIN_H), "Chess", sf::Style::Titlebar | sf::Style::Close)
{
    window.setFramerateLimit(60);
    loadAssets();
}

void UI::loadAssets() {
    for (const auto& fp : {
            std::string("assets/fonts/arial.ttf"),
            std::string("assets/fonts/DejaVuSans.ttf"),
            std::string("C:/Windows/Fonts/arial.ttf"),
            std::string("C:/Windows/Fonts/segoeui.ttf") })
        if (font.loadFromFile(fp)) break;

    const std::string cs[] = {"w","b"};
    const std::string ts[] = {"p","n","b","r","q","k"};
    for (auto& c : cs)
        for (auto& t : ts) {
            std::string key = c + t;
            sf::Texture tex;
            if (tex.loadFromFile("assets/pieces/" + key + ".png")) {
                tex.setSmooth(true);
                textures[key] = std::move(tex);
            }
        }
}

// ─── Main loop ───────────────────────────────────────────────────────────────

void UI::run() {
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event))
            handleEvent(event);

        // Launch computer move calculation
        if (appState == AppState::Playing &&
            game.state == GameState::Playing &&
            game.isAiTurn() && !aiThinking) {
            aiThinking = true;
            Board boardCopy = game.board;
            int   depth     = static_cast<int>(game.difficulty);
            aiFuture = std::async(std::launch::async, [boardCopy, depth]() mutable {
                return AI::bestMove(boardCopy, depth);
            });
        }

        // Apply computer move when ready
        if (aiThinking && aiFuture.valid()) {
            if (aiFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
                Move m = aiFuture.get();
                if (game.state == GameState::Playing && game.isAiTurn())
                    game.applyMove(m);
                aiThinking = false;
            }
        }

        render();
    }
}

// ─── Event handling ──────────────────────────────────────────────────────────

void UI::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::Closed)
        window.close();

    if (event.type == sf::Event::KeyPressed) {
        if (appState == AppState::Playing) {
            if (event.key.code == sf::Keyboard::Escape)
                goToMenu();
            if (event.key.code == sf::Keyboard::F)
                flipped = !flipped;
            if (event.key.code == sf::Keyboard::Z && event.key.control) {
                aiThinking = false;
                game.undoLastMove();
            }
            if (event.key.code == sf::Keyboard::R)
                goToMenu();
        }
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2i px(event.mouseButton.x, event.mouseButton.y);
        switch (appState) {
            case AppState::Menu:            handleMenuClick(px);       break;
            case AppState::DifficultySelect:handleDifficultyClick(px); break;
            case AppState::Playing:
                if (game.state == GameState::Promotion)
                    handlePromotionClick(px);
                else
                    handleGameClick(px);
                break;
        }
    }
}

void UI::handleMenuClick(sf::Vector2i px) {
    float bw = 320.f, bh = 52.f;
    float bx = (WIN_W - bw) / 2.f;

    if (px.x >= bx && px.x < bx + bw) {
        if (px.y >= 360 && px.y < 360 + bh)
            startGame(GameMode::PvP, Difficulty::Medium);
        else if (px.y >= 430 && px.y < 430 + bh) {
            pendingMode = GameMode::PvAI;
            appState = AppState::DifficultySelect;
        }
    }
}

void UI::handleDifficultyClick(sf::Vector2i px) {
    float bw = 280.f, bh = 52.f;
    float bx = (WIN_W - bw) / 2.f;

    if (px.x >= bx && px.x < bx + bw) {
        if      (px.y >= 300 && px.y < 300 + bh) startGame(pendingMode, Difficulty::Easy);
        else if (px.y >= 370 && px.y < 370 + bh) startGame(pendingMode, Difficulty::Medium);
        else if (px.y >= 440 && px.y < 440 + bh) startGame(pendingMode, Difficulty::Hard);
        else if (px.y >= 520 && px.y < 520 + bh) appState = AppState::Menu;
    }
}

void UI::handleGameClick(sf::Vector2i px) {
    if (aiThinking) return; // block input while computer thinks

    if (game.state != GameState::Playing) {
        // Game over panel area — "New Game" button
        if (px.x > BOARD_W && px.y > WIN_H - 60)
            goToMenu();
        return;
    }

    if (px.x >= BOARD_W) {
        // Panel buttons
        if (px.y > WIN_H - 160 && px.y < WIN_H - 120) {
            aiThinking = false;
            game.undoLastMove();
        }
        if (px.y > WIN_H - 110 && px.y < WIN_H - 70)
            game.offerDraw();
        if (px.y > WIN_H - 58 && px.y < WIN_H - 14)
            goToMenu();
        return;
    }

    Square sq = pixelToSquare(px);
    if (sq.valid()) game.selectSquare(sq);
}

void UI::handlePromotionClick(sf::Vector2i px) {
    const std::vector<PieceType> choices = {
        PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight
    };
    int sx = BOARD_W / 2 - 2 * CELL;
    int sy = WIN_H  / 2 - CELL / 2;
    for (int i = 0; i < 4; ++i) {
        if (sf::IntRect(sx + i * CELL, sy, CELL, CELL).contains(px.x, px.y)) {
            game.confirmPromotion(choices[i]);
            return;
        }
    }
}

void UI::startGame(GameMode mode, Difficulty diff) {
    aiThinking = false;
    flipped    = (mode == GameMode::PvAI) ? false : false;
    game.resetWithSettings(mode, diff, Color::White);
    appState = AppState::Playing;
}

void UI::goToMenu() {
    aiThinking = false;
    appState   = AppState::Menu;
}

// ─── Rendering ───────────────────────────────────────────────────────────────

void UI::render() {
    window.clear(sf::Color(25, 25, 25));
    switch (appState) {
        case AppState::Menu:             drawMenu();             break;
        case AppState::DifficultySelect: drawDifficultySelect(); break;
        case AppState::Playing:
            drawBoard();
            drawHighlights();
            drawPieces();
            drawPanel();
            if (game.state == GameState::Promotion)  drawPromotionOverlay();
            if (game.state == GameState::WhiteWins ||
                game.state == GameState::BlackWins  ||
                game.state == GameState::Draw)       drawGameOverOverlay();
            break;
    }
    window.display();
}

// ─── Menu screens ────────────────────────────────────────────────────────────

void UI::drawMenu() {
    float cx = WIN_W / 2.f;
    float bw = 320.f, bh = 52.f;
    float bx = cx - bw / 2.f;

    drawCentered("CHESS",             140.f, 72, sf::Color::White);
    drawCentered("C++17  +  SFML 2", 228.f, 16, sf::Color(160, 160, 160));

    drawButton(bx, 360.f, bw, bh, "Игрок  vs  Игрок",        sf::Color(60, 100, 140));
    drawButton(bx, 430.f, bw, bh, "Игрок  vs  Компьютер",    sf::Color(60, 130, 80));

    drawCentered(u8s("F — перевернуть доску   Ctrl+Z — отмена"), 530.f, 13, sf::Color(90, 90, 90));
}

void UI::drawDifficultySelect() {
    float cx = WIN_W / 2.f;
    float bw = 280.f, bh = 52.f;
    float bx = cx - bw / 2.f;

    drawCentered(u8s("Уровень сложности"), 200.f, 36, sf::Color::White);

    drawButton(bx, 300.f, bw, bh, "Лёгкий   (глубина 2)",  sf::Color(70, 150, 70));
    drawButton(bx, 370.f, bw, bh, "Средний  (глубина 4)",  sf::Color(200, 160, 30));
    drawButton(bx, 440.f, bw, bh, "Сложный  (глубина 6)",  sf::Color(180, 60, 60));
    drawButton(bx, 520.f, bw, bh, "Назад",                 sf::Color(70, 70, 70));
}

// ─── Board ───────────────────────────────────────────────────────────────────

void UI::drawBoard() {
    sf::RectangleShape cell(sf::Vector2f(CELL, CELL));
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            cell.setFillColor(boardColors[(r + c) % 2 == 0 ? 1 : 0]);
            cell.setPosition(squareToPixel({r, c}));
            window.draw(cell);
        }

    if (font.getInfo().family.empty()) return;
    for (int i = 0; i < 8; ++i) {
        sf::Text t;
        t.setFont(font); t.setCharacterSize(12);
        t.setFillColor(boardColors[(i % 2 == 0) ? 0 : 1]);
        t.setString(std::string(1, char('a' + (flipped ? 7 - i : i))));
        t.setPosition(i * CELL + 2.f, WIN_H - 16.f);
        window.draw(t);
        t.setString(std::string(1, char('1' + (flipped ? i : 7 - i))));
        t.setPosition(2.f, i * CELL + 2.f);
        window.draw(t);
    }
}

void UI::drawHighlights() {
    sf::RectangleShape ov(sf::Vector2f(CELL, CELL));

    if (!game.history.empty()) {
        const Move& last = game.history.back();
        for (Square sq : {last.from, last.to}) {
            ov.setFillColor(lastMoveColor);
            ov.setPosition(squareToPixel(sq));
            window.draw(ov);
        }
    }

    if (MoveGenerator::isInCheck(game.board, game.board.sideToMove)) {
        ov.setFillColor(checkColor);
        ov.setPosition(squareToPixel(game.board.kingSquare(game.board.sideToMove)));
        window.draw(ov);
    }

    if (game.selectedSquare.valid()) {
        ov.setFillColor(highlightColor);
        ov.setPosition(squareToPixel(game.selectedSquare));
        window.draw(ov);

        for (const Move& m : game.selectedMoves) {
            bool cap = !game.board.at(m.to).isEmpty();
            sf::Vector2f ctr = squareToPixel(m.to) + sf::Vector2f(CELL / 2.f, CELL / 2.f);
            if (!cap) {
                sf::CircleShape dot(CELL * 0.15f);
                dot.setFillColor(dotColor);
                dot.setOrigin(CELL * 0.15f, CELL * 0.15f);
                dot.setPosition(ctr);
                window.draw(dot);
            } else {
                sf::CircleShape ring(CELL * 0.48f);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineColor(dotColor);
                ring.setOutlineThickness(CELL * 0.08f);
                ring.setOrigin(CELL * 0.48f, CELL * 0.48f);
                ring.setPosition(ctr);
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
            auto pos = squareToPixel({r, c});
            if (it != textures.end()) {
                sf::Sprite sprite(it->second);
                float scale = (float)CELL / it->second.getSize().x;
                sprite.setScale(scale, scale);
                sprite.setPosition(pos);
                window.draw(sprite);
            } else if (!font.getInfo().family.empty()) {
                static const std::map<PieceType, std::string> gl = {
                    {PieceType::King,"K"},{PieceType::Queen,"Q"},
                    {PieceType::Rook,"R"},{PieceType::Bishop,"B"},
                    {PieceType::Knight,"N"},{PieceType::Pawn,"P"}
                };
                sf::Text t; t.setFont(font); t.setCharacterSize(54);
                t.setString(gl.at(p.type));
                t.setFillColor(p.color == Color::White ? sf::Color::White : sf::Color(30,30,30));
                t.setOutlineColor(p.color == Color::White ? sf::Color(30,30,30) : sf::Color::White);
                t.setOutlineThickness(1.5f);
                auto b = t.getLocalBounds();
                t.setPosition(pos.x + (CELL - b.width)/2 - b.left,
                              pos.y + (CELL - b.height)/2 - b.top - 4);
                window.draw(t);
            }
        }
}

// ─── Panel ───────────────────────────────────────────────────────────────────

void UI::drawPanel() {
    sf::RectangleShape panel(sf::Vector2f(PANEL_W, WIN_H));
    panel.setPosition(BOARD_W, 0);
    panel.setFillColor(sf::Color(40, 40, 40));
    window.draw(panel);

    if (font.getInfo().family.empty()) return;

    // Mode / difficulty label
    std::string modeLabel = (game.mode == GameMode::PvP) ? "Игрок vs Игрок" : "vs Компьютер";
    if (game.mode == GameMode::PvAI) {
        switch (game.difficulty) {
            case Difficulty::Easy:   modeLabel += " (Лёгкий)";  break;
            case Difficulty::Medium: modeLabel += " (Средний)"; break;
            case Difficulty::Hard:   modeLabel += " (Сложный)"; break;
        }
    }
    sf::Text mLabel; mLabel.setFont(font); mLabel.setCharacterSize(11);
    mLabel.setFillColor(sf::Color(130,130,130));
    mLabel.setString(u8s(modeLabel));
    mLabel.setPosition(BOARD_W + 8, 6);
    window.draw(mLabel);

    // Move list header
    sf::Text hdr; hdr.setFont(font); hdr.setCharacterSize(14);
    hdr.setFillColor(sf::Color(200,200,200));
    hdr.setString(u8s("Ходы"));
    hdr.setPosition(BOARD_W + 8, 24);
    window.draw(hdr);

    // Move history
    int visible = (WIN_H - 180) / 17;
    int startIdx = std::max(0, (int)game.sanHistory.size() - visible + (game.sanHistory.size() % 2 != 0 ? 1 : 0));
    startIdx -= startIdx % 2;
    float y = 44.f;
    for (int i = startIdx; i < (int)game.sanHistory.size(); i += 2) {
        sf::Text num, wm, bm;
        num.setFont(font); num.setCharacterSize(12);
        num.setFillColor(sf::Color(110,110,110));
        num.setString(std::to_string(i/2+1) + ".");
        num.setPosition(BOARD_W + 5, y); window.draw(num);

        wm.setFont(font); wm.setCharacterSize(12);
        wm.setFillColor(sf::Color(230,230,230));
        wm.setString(game.sanHistory[i]);
        wm.setPosition(BOARD_W + 34, y); window.draw(wm);

        if (i + 1 < (int)game.sanHistory.size()) {
            bm.setFont(font); bm.setCharacterSize(12);
            bm.setFillColor(sf::Color(230,230,230));
            bm.setString(game.sanHistory[i+1]);
            bm.setPosition(BOARD_W + 118, y); window.draw(bm);
        }
        y += 17.f;
    }

    // Turn / thinking indicator
    float indicY = WIN_H - 175.f;
    if (aiThinking) {
        sf::Text thk; thk.setFont(font); thk.setCharacterSize(13);
        thk.setFillColor(sf::Color(255, 200, 50));
        thk.setString(u8s("Компьютер думает..."));
        thk.setPosition(BOARD_W + 8, indicY);
        window.draw(thk);
    } else {
        bool whiteTurn = game.board.sideToMove == Color::White;
        sf::Text turn; turn.setFont(font); turn.setCharacterSize(13);
        turn.setFillColor(whiteTurn ? sf::Color::White : sf::Color(140,140,140));
        turn.setString(u8s(whiteTurn ? "Ход белых" : "Ход чёрных"));
        turn.setPosition(BOARD_W + 8, indicY);
        window.draw(turn);
    }

    float pw = PANEL_W - 16.f, px2 = BOARD_W + 8.f;
    drawButton(px2, WIN_H - 160.f, pw, 38.f, "Отменить (Ctrl+Z)", sf::Color(70, 70, 90));
    drawButton(px2, WIN_H - 114.f, pw, 38.f, "Ничья",             sf::Color(70, 90, 70));
    drawButton(px2, WIN_H -  58.f, pw, 38.f, "Меню (Esc)",        sf::Color(80, 50, 50));
}

// ─── Overlays ────────────────────────────────────────────────────────────────

void UI::drawPromotionOverlay() {
    sf::RectangleShape dim(sf::Vector2f(WIN_W, WIN_H));
    dim.setFillColor(sf::Color(0,0,0,170)); window.draw(dim);

    const std::vector<PieceType> choices = {
        PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight
    };
    Color promoColor = game.board.at(game.pendingPromotion.from).color;
    int sx = BOARD_W/2 - 2*CELL, sy = WIN_H/2 - CELL/2;

    sf::RectangleShape bg(sf::Vector2f(4*CELL+8.f, CELL+8.f));
    bg.setPosition(sx-4, sy-4); bg.setFillColor(sf::Color(60,60,60));
    window.draw(bg);

    for (int i = 0; i < 4; ++i) {
        float x = sx + i*CELL;
        sf::RectangleShape cell(sf::Vector2f(CELL,CELL));
        cell.setPosition(x, sy); cell.setFillColor(sf::Color(90,90,90));
        window.draw(cell);

        Piece p; p.type = choices[i]; p.color = promoColor;
        std::string key = pieceKey(p);
        auto it = textures.find(key);
        if (it != textures.end()) {
            sf::Sprite spr(it->second);
            float sc = (float)CELL / it->second.getSize().x;
            spr.setScale(sc, sc); spr.setPosition(x, sy);
            window.draw(spr);
        } else if (!font.getInfo().family.empty()) {
            static const std::map<PieceType,std::string> gl = {
                {PieceType::Queen,"Q"},{PieceType::Rook,"R"},
                {PieceType::Bishop,"B"},{PieceType::Knight,"N"}
            };
            sf::Text t; t.setFont(font); t.setCharacterSize(54);
            t.setString(gl.at(choices[i]));
            t.setFillColor(promoColor == Color::White ? sf::Color::White : sf::Color(30,30,30));
            auto b = t.getLocalBounds();
            t.setPosition(x+(CELL-b.width)/2-b.left, sy+(CELL-b.height)/2-b.top-4);
            window.draw(t);
        }
    }

    drawCentered(u8s("Выберите фигуру для превращения"), sy - 32.f, 14, sf::Color(200,200,200));
}

void UI::drawGameOverOverlay() {
    sf::RectangleShape dim(sf::Vector2f(WIN_W, WIN_H));
    dim.setFillColor(sf::Color(0,0,0,150)); window.draw(dim);
    if (font.getInfo().family.empty()) return;

    sf::String line1, line2;
    switch (game.state) {
        case GameState::WhiteWins: line1 = u8s("Белые победили!"); line2 = u8s("Мат"); break;
        case GameState::BlackWins: line1 = u8s("Чёрные победили!"); line2 = u8s("Мат"); break;
        case GameState::Draw:
            line1 = u8s("Ничья");
            switch (game.drawReason) {
                case DrawReason::Stalemate:            line2 = u8s("Пат");                    break;
                case DrawReason::FiftyMoves:           line2 = u8s("Правило 50 ходов");       break;
                case DrawReason::InsufficientMaterial: line2 = u8s("Недостаточно материала"); break;
                case DrawReason::Agreement:            line2 = u8s("По соглашению");          break;
                default: break;
            }
            break;
        default: break;
    }

    drawCentered(line1, WIN_H/2.f - 65, 42, sf::Color::White);
    drawCentered(line2, WIN_H/2.f,      22, sf::Color(190,190,190));
    drawCentered(u8s("R / Esc — Главное меню"), WIN_H/2.f + 46, 15, sf::Color(130,130,130));
}

// ─── Helpers ─────────────────────────────────────────────────────────────────

Square UI::pixelToSquare(sf::Vector2i px) const {
    int col = px.x / CELL;
    int row = flipped ? px.y / CELL : 7 - px.y / CELL;
    if (col < 0 || col > 7 || row < 0 || row > 7) return {};
    if (flipped) col = 7 - col;
    return {row, col};
}

sf::Vector2f UI::squareToPixel(Square sq) const {
    float x = flipped ? (7 - sq.col) * CELL : sq.col * CELL;
    float y = flipped ? sq.row * CELL        : (7 - sq.row) * CELL;
    return {x, y};
}

std::string UI::pieceKey(Piece p) const {
    std::string k;
    k += (p.color == Color::White) ? 'w' : 'b';
    switch (p.type) {
        case PieceType::Pawn:   k += 'p'; break;
        case PieceType::Knight: k += 'n'; break;
        case PieceType::Bishop: k += 'b'; break;
        case PieceType::Rook:   k += 'r'; break;
        case PieceType::Queen:  k += 'q'; break;
        case PieceType::King:   k += 'k'; break;
        default: break;
    }
    return k;
}

void UI::drawButton(float x, float y, float w, float h,
                    const std::string& label, sf::Color bg, sf::Color textColor) {
    sf::RectangleShape btn(sf::Vector2f(w, h));
    btn.setPosition(x, y); btn.setFillColor(bg);
    window.draw(btn);
    if (font.getInfo().family.empty()) return;
    sf::Text txt; txt.setFont(font); txt.setCharacterSize(14);
    txt.setFillColor(textColor); txt.setString(u8s(label));
    auto b = txt.getLocalBounds();
    txt.setPosition(x + (w - b.width)/2 - b.left, y + (h - b.height)/2 - b.top);
    window.draw(txt);
}

void UI::drawCentered(const sf::String& str, float y, unsigned int size, sf::Color color) {
    if (font.getInfo().family.empty()) return;
    sf::Text t; t.setFont(font); t.setCharacterSize(size);
    t.setFillColor(color); t.setString(str);
    auto b = t.getLocalBounds();
    t.setPosition((WIN_W - b.width)/2.f - b.left, y);
    window.draw(t);
}
