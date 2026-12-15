#include "Game.hpp"
#include <ctime>
#include <algorithm>

Game::Game()
    : m_window(sf::VideoMode({960u, 640u}), "Battleship") {
    m_window.setFramerateLimit(60);
    m_rng.seed(static_cast<unsigned int>(time(nullptr)));

    // Try a couple of common system font locations. If none load, we just
    // skip drawing text rather than crashing — the boards still work.
    const char* fontPaths[] = {
        "assets/font.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };
    for (const char* path : fontPaths) {
        if (m_font.openFromFile(path)) {
            m_fontLoaded = true;
            break;
        }
    }

    resetGame();
}

void Game::resetGame() {
    m_playerBoard = Board();
    m_aiBoard = Board();
    m_state = GameState::Placing;
    m_currentShipToPlace = 0;
    m_placingHorizontal = true;
    m_aiTargetQueue.clear();

    // Standard fleet — same lengths as your console version.
    m_shipsToPlace = {
        {"Carrier", 5},
        {"Battleship", 4},
        {"Cruiser", 3},
        {"Submarine", 3},
        {"Destroyer", 2}
    };

    placeAiShipsRandomly();
    m_statusMessage = "Place your Carrier (5). Click a cell. Press R to rotate.";
}

void Game::placeAiShipsRandomly() {
    std::vector<ShipSpec> fleet = {
        {"Carrier", 5}, {"Battleship", 4}, {"Cruiser", 3},
        {"Submarine", 3}, {"Destroyer", 2}
    };
    std::uniform_int_distribution<int> coordDist(0, BOARD_SIZE - 1);
    std::uniform_int_distribution<int> dirDist(0, 1);

    for (const auto& spec : fleet) {
        bool placed = false;
        while (!placed) {
            int x = coordDist(m_rng);
            int y = coordDist(m_rng);
            bool horizontal = dirDist(m_rng) == 0;
            if (m_aiBoard.canPlaceShip(x, y, spec.length, horizontal)) {
                m_aiBoard.placeShip(x, y, spec.length, horizontal, spec.name);
                placed = true;
            }
        }
    }
}

void Game::run() {
    while (m_window.isOpen()) {
        processEvents();

        // Give the AI's move a short delay so it doesn't fire instantly —
        // feels more like a turn, less like a glitch.
        if (m_state == GameState::AiTurn) {
            if (!m_aiMovePending) {
                m_aiMovePending = true;
                m_aiMoveClock.restart();
            } else if (m_aiMoveClock.getElapsedTime().asSeconds() > 0.6f) {
                doAiTurn();
                m_aiMovePending = false;
            }
        }

        render();
    }
}

void Game::processEvents() {
    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }

        if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
            if (keyEvent->code == sf::Keyboard::Key::R && m_state == GameState::Placing) {
                m_placingHorizontal = !m_placingHorizontal;
            }
        }

        if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mouseEvent->button == sf::Mouse::Button::Left) {
                sf::Vector2i pixel(mouseEvent->position.x, mouseEvent->position.y);
                if (m_state == GameState::Placing) {
                    handlePlacementClick(pixel);
                } else if (m_state == GameState::PlayerTurn) {
                    handleFiringClick(pixel);
                }
            }
        }
    }
}

sf::Vector2i Game::pixelToCell(sf::Vector2i pixel, int originX, int originY) const {
    int cx = (pixel.x - originX) / CELL_SIZE;
    int cy = (pixel.y - originY) / CELL_SIZE;
    return {cx, cy};
}

void Game::handlePlacementClick(sf::Vector2i mousePixel) {
    sf::Vector2i cell = pixelToCell(mousePixel, LEFT_BOARD_X, LEFT_BOARD_Y);
    if (!Board::inBounds(cell.x, cell.y)) return;
    if (m_currentShipToPlace >= m_shipsToPlace.size()) return;

    const ShipSpec& spec = m_shipsToPlace[m_currentShipToPlace];
    if (m_playerBoard.placeShip(cell.x, cell.y, spec.length, m_placingHorizontal, spec.name)) {
        ++m_currentShipToPlace;
        if (m_currentShipToPlace < m_shipsToPlace.size()) {
            const auto& next = m_shipsToPlace[m_currentShipToPlace];
            m_statusMessage = "Place your " + next.name + " (" +
                               std::to_string(next.length) + "). R to rotate.";
        } else {
            m_state = GameState::PlayerTurn;
            m_statusMessage = "Your turn - click the enemy grid on the right to fire.";
        }
    } else {
        m_statusMessage = "Can't place there. Try another cell.";
    }
}

void Game::handleFiringClick(sf::Vector2i mousePixel) {
    sf::Vector2i cell = pixelToCell(mousePixel, RIGHT_BOARD_X, RIGHT_BOARD_Y);
    if (!Board::inBounds(cell.x, cell.y)) return;

    std::string sunkName;
    FireResult result = m_aiBoard.fireAt(cell.x, cell.y, sunkName);

    switch (result) {
        case FireResult::AlreadyShot:
            m_statusMessage = "Already fired there - pick another cell.";
            return; // doesn't consume a turn
        case FireResult::Miss:
            m_statusMessage = "Miss!";
            break;
        case FireResult::Hit:
            m_statusMessage = "Direct hit!";
            break;
        case FireResult::Sunk:
            m_statusMessage = "You sunk the enemy's " + sunkName + "!";
            break;
        default:
            return;
    }

    if (m_aiBoard.allShipsSunk()) {
        m_statusMessage = "VICTORY! You destroyed the entire enemy fleet.";
        m_state = GameState::GameOver;
        return;
    }

    m_state = GameState::AiTurn;
}

void Game::addAdjacentTargets(int x, int y) {
    const int dx[] = {-1, 1, 0, 0};
    const int dy[] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        int nx = x + dx[i];
        int ny = y + dy[i];
        if (Board::inBounds(nx, ny) && !m_playerBoard.wasShotAt(nx, ny)) {
            m_aiTargetQueue.push_back({nx, ny});
        }
    }
}

void Game::doAiTurn() {
    int x = -1, y = -1;
    std::string sunkName;
    FireResult result = FireResult::AlreadyShot;

    // Same hunt/target loop as your console AI: pop a queued adjacent cell
    // if we have one, otherwise fire randomly. Keep trying until the shot
    // actually lands on a fresh cell.
    std::uniform_int_distribution<int> coordDist(0, BOARD_SIZE - 1);
    while (result == FireResult::AlreadyShot || result == FireResult::Invalid) {
        if (!m_aiTargetQueue.empty()) {
            sf::Vector2i target = m_aiTargetQueue.back();
            m_aiTargetQueue.pop_back();
            x = target.x;
            y = target.y;
        } else {
            x = coordDist(m_rng);
            y = coordDist(m_rng);
        }
        result = m_playerBoard.fireAt(x, y, sunkName);
    }

    if (result == FireResult::Miss) {
        m_statusMessage = "Enemy fires and misses.";
    } else if (result == FireResult::Hit) {
        m_statusMessage = "Enemy hit your ship!";
        addAdjacentTargets(x, y);
    } else if (result == FireResult::Sunk) {
        m_statusMessage = "Enemy sunk your " + sunkName + "!";
        m_aiTargetQueue.clear();
    }

    if (m_playerBoard.allShipsSunk()) {
        m_statusMessage = "DEFEAT - the enemy destroyed your fleet.";
        m_state = GameState::GameOver;
        return;
    }

    m_state = GameState::PlayerTurn;
}

void Game::drawText(const std::string& str, float x, float y, unsigned int size, sf::Color color) {
    if (!m_fontLoaded) return;
    sf::Text text(m_font, str, size);
    text.setPosition({x, y});
    text.setFillColor(color);
    m_window.draw(text);
}

void Game::drawBoard(const Board& board, int originX, int originY, bool revealShips) {
    for (int y = 0; y < BOARD_SIZE; ++y) {
        for (int x = 0; x < BOARD_SIZE; ++x) {
            sf::RectangleShape cellShape({static_cast<float>(CELL_SIZE - 2), static_cast<float>(CELL_SIZE - 2)});
            cellShape.setPosition({static_cast<float>(originX + x * CELL_SIZE),
                                    static_cast<float>(originY + y * CELL_SIZE)});

            CellState state = board.getCellState(x, y);
            sf::Color fill = sf::Color(30, 60, 110); // water
            if (state == CellState::ShipPart && revealShips) {
                fill = sf::Color(120, 120, 120); // visible ship
            } else if (state == CellState::Hit) {
                fill = sf::Color(200, 50, 50); // hit
            } else if (state == CellState::Miss) {
                fill = sf::Color(200, 200, 220); // miss
            }
            cellShape.setFillColor(fill);
            m_window.draw(cellShape);
        }
    }
}

void Game::drawPlacementPreview() {
    if (m_currentShipToPlace >= m_shipsToPlace.size()) return;
    sf::Vector2i mousePixel = sf::Mouse::getPosition(m_window);
    sf::Vector2i cell = pixelToCell(mousePixel, LEFT_BOARD_X, LEFT_BOARD_Y);
    if (!Board::inBounds(cell.x, cell.y)) return;

    int length = m_shipsToPlace[m_currentShipToPlace].length;
    bool valid = m_playerBoard.canPlaceShip(cell.x, cell.y, length, m_placingHorizontal);

    for (int i = 0; i < length; ++i) {
        int cx = m_placingHorizontal ? cell.x + i : cell.x;
        int cy = m_placingHorizontal ? cell.y : cell.y + i;
        if (!Board::inBounds(cx, cy)) continue;

        sf::RectangleShape preview({static_cast<float>(CELL_SIZE - 2), static_cast<float>(CELL_SIZE - 2)});
        preview.setPosition({static_cast<float>(LEFT_BOARD_X + cx * CELL_SIZE),
                              static_cast<float>(LEFT_BOARD_Y + cy * CELL_SIZE)});
        preview.setFillColor(valid ? sf::Color(80, 200, 120, 180) : sf::Color(200, 80, 80, 180));
        m_window.draw(preview);
    }
}

void Game::render() {
    m_window.clear(sf::Color(15, 20, 35));

    drawText("Your Fleet", static_cast<float>(LEFT_BOARD_X), 50, 28, sf::Color::White);
    drawText("Enemy Waters", static_cast<float>(RIGHT_BOARD_X), 50, 28, sf::Color::White);

    drawBoard(m_playerBoard, LEFT_BOARD_X, LEFT_BOARD_Y, true);
    drawBoard(m_aiBoard, RIGHT_BOARD_X, RIGHT_BOARD_Y, false);

    if (m_state == GameState::Placing) {
        drawPlacementPreview();
    }

    drawText(m_statusMessage, 40.f, 600.f, 22, sf::Color(255, 220, 120));

    m_window.display();
}
