#include "Board.hpp"

Board::Board() {
    for (auto& row : m_cells) row.fill(CellState::Empty);
    for (auto& row : m_shipIndexAt) row.fill(-1);
}

bool Board::inBounds(int x, int y) {
    return x >= 0 && x < BOARD_SIZE && y >= 0 && y < BOARD_SIZE;
}

bool Board::canPlaceShip(int x, int y, int length, bool horizontal) const {
    for (int i = 0; i < length; ++i) {
        int cx = horizontal ? x + i : x;
        int cy = horizontal ? y : y + i;
        if (!inBounds(cx, cy)) return false;
        if (m_cells[cy][cx] != CellState::Empty) return false;
    }
    return true;
}

bool Board::placeShip(int x, int y, int length, bool horizontal, const std::string& name) {
    if (!canPlaceShip(x, y, length, horizontal)) return false;

    m_ships.emplace_back(name, length);
    int shipIndex = static_cast<int>(m_ships.size()) - 1;

    for (int i = 0; i < length; ++i) {
        int cx = horizontal ? x + i : x;
        int cy = horizontal ? y : y + i;
        m_cells[cy][cx] = CellState::ShipPart;
        m_shipIndexAt[cy][cx] = shipIndex;
    }
    return true;
}

FireResult Board::fireAt(int x, int y, std::string& sunkShipName) {
    if (!inBounds(x, y)) return FireResult::Invalid;

    CellState& cell = m_cells[y][x];
    if (cell == CellState::Hit || cell == CellState::Miss) {
        return FireResult::AlreadyShot;
    }

    if (cell == CellState::ShipPart) {
        cell = CellState::Hit;
        int id = m_shipIndexAt[y][x];
        m_ships[id].registerHit();
        if (m_ships[id].isSunk()) {
            sunkShipName = m_ships[id].getName();
            return FireResult::Sunk;
        }
        return FireResult::Hit;
    }

    cell = CellState::Miss;
    return FireResult::Miss;
}

bool Board::allShipsSunk() const {
    if (m_ships.empty()) return false;
    for (const auto& ship : m_ships) {
        if (!ship.isSunk()) return false;
    }
    return true;
}

CellState Board::getCellState(int x, int y) const {
    if (!inBounds(x, y)) return CellState::Empty;
    return m_cells[y][x];
}

bool Board::wasShotAt(int x, int y) const {
    if (!inBounds(x, y)) return false;
    CellState c = m_cells[y][x];
    return c == CellState::Hit || c == CellState::Miss;
}
