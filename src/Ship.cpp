#include "Ship.hpp"

Ship::Ship(std::string name, int length)
    : m_name(std::move(name)), m_length(length) {}

void Ship::registerHit() {
    if (m_hits < m_length) {
        ++m_hits;
    }
}

bool Ship::isSunk() const {
    return m_hits >= m_length;
}
