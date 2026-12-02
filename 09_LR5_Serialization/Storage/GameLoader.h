#pragma once
#include <string>
#include "../Memento/GameMemento.h"
class GameLoader {
public:
    GameMemento load(const std::string& filename) const;
};