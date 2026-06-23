#pragma once
#include "Game.h"
#include <SFML/Graphics.hpp>
#include <array>
#include <map>
#include <string>

class UI {
public:
    static constexpr int CELL     = 100;
    static constexpr int BOARD_W  = 8 * CELL;
    static constexpr int PANEL_W  = 220;
    static constexpr int WIN_W    = BOARD_W + PANEL_W;
    static constexpr int WIN_H    = BOARD_W;

    UI(Game& game);
    void run();

private:
    Game& game;
    sf::RenderWindow window;
    sf::Font font;

    std::map<std::string, sf::Texture> textures; // e.g. "wp", "bq"
    std::array<sf::Color, 2> boardColors = {
        sf::Color(240, 217, 181),
        sf::Color(181, 136, 99)
    };
    sf::Color highlightColor    = sf::Color(255, 255,   0, 100);
    sf::Color lastMoveColor     = sf::Color(205, 210,   0, 120);
    sf::Color checkColor        = sf::Color(220,   0,   0, 160);
    sf::Color dotColor          = sf::Color( 50,  50,  50, 140);

    void loadAssets();
    void handleEvent(const sf::Event& event);
    void handleClick(sf::Vector2i pixel);
    void handlePromotionClick(sf::Vector2i pixel);

    void render();
    void drawBoard();
    void drawHighlights();
    void drawPieces();
    void drawPanel();
    void drawPromotionOverlay();
    void drawGameOverOverlay();

    Square pixelToSquare(sf::Vector2i pixel) const;
    sf::Vector2f squareToPixel(Square sq) const;

    std::string pieceKey(Piece p) const;
    bool flipped = false; // board orientation
};
