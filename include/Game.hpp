#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <vector>
#include <string>
#include "Board.hpp"

enum class GameState { Placing, PlayerTurn, AiTurn, GameOver };

struct ShipSpec {
    std::string name;
    int length;
};

class Game {
public:
    Game();
    void run();

private:
    // setup
    void resetGame();
    void placeAiShipsRandomly();

    // main loop
    void processEvents();
    void render();

    // input per phase
    void handlePlacementClick(sf::Vector2i mousePixel);
    void handleFiringClick(sf::Vector2i mousePixel);

    // AI (ported from the console version's hunt/target queue)
    void doAiTurn();
    void addAdjacentTargets(int x, int y);

    // rendering helpers
    void drawBoard(const Board& board, int originX, int originY, bool revealShips);
    void drawText(const std::string& str, float x, float y, unsigned int size,
                  sf::Color color);
    void drawPlacementPreview();

    sf::Vector2i pixelToCell(sf::Vector2i pixel, int originX, int originY) const;

private:
    sf::RenderWindow m_window;
    sf::Font m_font;
    bool m_fontLoaded = false;

    Board m_playerBoard;
    Board m_aiBoard;
    GameState m_state = GameState::Placing;

    std::vector<ShipSpec> m_shipsToPlace;
    std::size_t m_currentShipToPlace = 0;
    bool m_placingHorizontal = true;

    std::mt19937 m_rng;
    std::vector<sf::Vector2i> m_aiTargetQueue;

    std::string m_statusMessage;
    sf::Clock m_aiMoveClock;
    bool m_aiMovePending = false;

    static constexpr int CELL_SIZE = 36;
    static constexpr int LEFT_BOARD_X = 40;
    static constexpr int LEFT_BOARD_Y = 90;
    static constexpr int RIGHT_BOARD_X = 540;
    static constexpr int RIGHT_BOARD_Y = 90;
};
