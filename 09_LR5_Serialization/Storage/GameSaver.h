#pragma once
#include <string>
#include "../Memento/GameMemento.h"
class GameSaver {
public:
    void save(const GameMemento& memento, const std::string& filename) const;
    static std::string calculateChecksum(const GameMemento& memento);
};