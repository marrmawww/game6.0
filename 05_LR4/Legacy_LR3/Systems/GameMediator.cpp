#include "GameMediator.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

GameMediator::GameMediator(GameController& game, Base& player, Base& enemy)
    : game_(game), player_(&player), enemy_(&enemy) {
    units_.reset(new UnitManager(game_, *player_, *enemy_));
    resources_.reset(new ResourceSystem(*player_));
    combat_.reset(new CombatSystem(game_, *units_, *enemy_));
    buildings_.reset(new BuildingManager(*player_));
}

void GameMediator::rebindBases() {
    const auto& bases = game_.getBases();
    if (bases.size() < 2) throw std::runtime_error("Для игрового интерфейса необходимы как минимум две базы");
    // Первые две базы сохраняют адреса при восстановлении, поэтому старые ссылки остаются валидными.
    player_ = bases[0].get();
    enemy_ = bases[1].get();
    std::unique_ptr<UnitManager> newUnits(new UnitManager(game_, *player_, *enemy_));
    std::unique_ptr<ResourceSystem> newResources(new ResourceSystem(*player_));
    std::unique_ptr<CombatSystem> newCombat(new CombatSystem(game_, *newUnits, *enemy_));
    std::unique_ptr<BuildingManager> newBuildings(new BuildingManager(*player_));
    units_.swap(newUnits); resources_.swap(newResources); combat_.swap(newCombat); buildings_.swap(newBuildings);
}

bool GameMediator::createUnit(UnitKind kind, int x, int y) {
    return static_cast<bool>(units_->create(kind, x, y));
}
bool GameMediator::moveUnit(int id, int x, int y) { return units_->moveTo(id, x, y); }
bool GameMediator::attack(int a, int t) { return combat_->attack(a, t); }
bool GameMediator::attackBase(int id) { return combat_->attackBase(id); }
bool GameMediator::collectResource(int id) { return units_->collectAtPosition(id); }
bool GameMediator::useObject(int id) {
    std::shared_ptr<Unit> u = units_->findPlayerUnit(id);
    return u && game_.interactWithObject(*u);
}
bool GameMediator::buildHospital() { return buildings_->buildHospital(); }
bool GameMediator::upgradeHospital() { return buildings_->upgradeHospital(); }
bool GameMediator::healUnit(int id) { return buildings_->healUnit(id); }
void GameMediator::endTurn() { game_.endTurn(); }
void GameMediator::showMap() const { game_.printMap(std::cout); }
int GameMediator::turn() const { return game_.getTurn(); }

std::string GameMediator::stats(const std::string& section) const {
    std::ostringstream out;
    if (section == "all") out << "База: " << player_->describe() << "\n";
    if (section == "all" || section == "resources") out << resources_->getInfo() << "\n";
    if (section == "all" || section == "buildings") out << buildings_->getInfo() << "\n";
    if (section == "all" || section == "units") out << units_->listUnits();
    out << "Текущий ход: " << game_.getTurn();
    return out.str();
}
