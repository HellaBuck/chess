#include "Game.h"
#include "UI.h"

int main() {
    Game game;
    UI ui(game);
    ui.run();
    return 0;
}
