#pragma once
#include <string>
#include "../Memento/GameMemento.h"
#include "../Storage/GameLoader.h"
class LoadCommand {
public:
    explicit LoadCommand(const std::string& filename) : filename_(filename) {}
    GameMemento execute() const { return loader_.load(filename_); }
private:
    std::string filename_;
    GameLoader loader_;
};