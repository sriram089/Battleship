#pragma once
#include <array>
#include <vector>
#include <string>
#include "Ship.hpp"

constexpr int BOARD_SIZE = 10;

enum class CellState { Empty, ShipPart, Hit, Miss };

// Mirrors your console version's return codes, just named instead of
// magic numbers: -1 -> AlreadyShot, 0 -> Miss, 1 -> Hit, 2 -> Sunk.
enum class FireResult { Invalid, AlreadyShot, Miss, Hit, Sunk };

class Board {
public:
    Board();

    bool canPlaceShip(int x, int y, int length, bool horizontal) const;
    bool placeShip(int x, int y, int length, bool horizontal, const std::string& name);

    // Fires at (x,y). sunkShipName is filled in only when the result is Sunk
    // (same pattern as your receiveAttack(row, col, sunkShipName) did).
    FireResult fireAt(int x, int y, std::string& sunkShipName);

    bool allShipsSunk() const;
    CellState getCellState(int x, int y) const;
    bool wasShotAt(int x, int y) const;
    int shipCount() const { return static_cast<int>(m_ships.size()); }

    static bool inBounds(int x, int y);

private:
    std::array<std::array<CellState, BOARD_SIZE>, BOARD_SIZE> m_cells;
    std::array<std::array<int, BOARD_SIZE>, BOARD_SIZE> m_shipIndexAt;
    std::vector<Ship> m_ships;
};
