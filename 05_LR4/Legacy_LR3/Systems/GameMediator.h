#pragma once
#include <string>
#include <memory>
#include "GameController.h"
#include "UnitManager.h"
#include "ResourceSystem.h"
#include "CombatSystem.h"
#include "BuildingManager.h"

class GameMediator {
public:
    GameMediator(GameController& game, Base& player, Base& enemy);
    bool createUnit(UnitKind kind, int x, int y);
    bool moveUnit(int id, int x, int y);
    bool attack(int attackerId, int targetId);
    bool attackBase(int attackerId);
    bool collectResource(int id);
    bool useObject(int id);
    bool buildHospital();
    bool upgradeHospital();
    bool healUnit(int id);
    void endTurn();
    void showMap() const;
    std::string stats(const std::string& section = "all") const;
    int turn() const;
    GameController& gameController() { return game_; }
    void rebindBases();
private:
    GameController& game_;
    Base* player_;
    Base* enemy_;
    std::unique_ptr<UnitManager> units_;
    std::unique_ptr<ResourceSystem> resources_;
    std::unique_ptr<CombatSystem> combat_;
    std::unique_ptr<BuildingManager> buildings_;
};
