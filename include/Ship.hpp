#pragma once
#include <string>

// A ship only knows its own name, length, and damage. It does NOT know
// where it sits on the board — Board owns that, so placement logic lives
// in exactly one place.
class Ship {
public:
    Ship(std::string name, int length);

    void registerHit();
    bool isSunk() const;

    const std::string& getName() const { return m_name; }
    int getLength() const { return m_length; }
    int getHits() const { return m_hits; }

private:
    std::string m_name;
    int m_length;
    int m_hits = 0;
};
