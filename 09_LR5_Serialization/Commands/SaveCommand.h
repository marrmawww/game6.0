#pragma once
#include <string>
#include "../Memento/GameMemento.h"
#include "../Storage/GameSaver.h"
class SaveCommand {
public:
    SaveCommand(const GameMemento& snapshot, const std::string& filename)
        : snapshot_(snapshot), filename_(filename) {}
    bool execute() const { saver_.save(snapshot_, filename_); return true; }
private:
    const GameMemento& snapshot_;
    std::string filename_;
    GameSaver saver_;
};