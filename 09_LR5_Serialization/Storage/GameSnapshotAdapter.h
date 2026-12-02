#pragma once
#include "../Memento/GameMemento.h"
#include "../../01_Core/GameController.h"
#include <string>

// Связывает DTO Memento с реальной моделью игры. DTO не хранит указатели.
class GameSnapshotAdapter {
public:
    static GameMemento createMemento(const GameController& game);
    static GameMemento capture(const GameController& game) { return createMemento(game); }
    static void restore(GameController& game, const GameMemento& snapshot);
    static void save(const GameController& game, const std::string& file);
    static void load(GameController& game, const std::string& file);
};
