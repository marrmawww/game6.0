#pragma once
#include <string>
#include <vector>

// DTO: только значения, никаких указателей на живые игровые объекты.
struct UnitData {
    int id, type, health, maxHealth, attack, armor, x, y, actionPoints;
    double movePoints;
    int attackBuffValue, attackBuffTurns, speedBuffValue, speedBuffTurns;
    int rangeBuffValue, rangeBuffTurns, stuckTurns, speed, range;
    char ownerSymbol;
    std::string order, state;
    UnitData() : id(0), type(0), health(0), maxHealth(0), attack(0), armor(0),
                 x(0), y(0), actionPoints(0), movePoints(0), attackBuffValue(0), attackBuffTurns(0),
                 speedBuffValue(0), speedBuffTurns(0), rangeBuffValue(0), rangeBuffTurns(0),
                 stuckTurns(0), speed(0), range(1), ownerSymbol('B') {}
};
struct BuildingData {
    std::string type;
    int health, x, y, level, buildProgress, upgradeProgress;
    BuildingData() : health(0), x(0), y(0), level(1), buildProgress(0), upgradeProgress(0) {}
};
struct BaseData {
    std::string name;
    char symbol;
    int health, maxHealth, defenseLevel, maxUnits, x, y, gold, wood, metal, energy, healedThisTurn;
    bool activeBuildingProcess;
    std::vector<BuildingData> buildings, buildingQueue;
    BaseData() : symbol('B'), health(0), maxHealth(0), defenseLevel(0), maxUnits(0), x(0), y(0),
                 gold(0), wood(0), metal(0), energy(0), healedThisTurn(0), activeBuildingProcess(false) {}
};
struct MapData {
    int width, height;
    std::vector<std::string> terrainRows;
    MapData() : width(0), height(0) {}
};
struct NeutralObjectData {
    std::string type;
    int x, y, usesLeft, charges, damage, lootGold, lootWood, lootMetal, lootEnergy;
    std::vector<int> visitors;
    bool used, oncePerUnit;
    NeutralObjectData() : x(0), y(0), usesLeft(0), charges(0), damage(0), lootGold(0), lootWood(0), lootMetal(0), lootEnergy(0), used(false), oncePerUnit(false) {}
};
struct GameProgressData {
    std::string currentResearch;
    int researchProgress, turnNumber, rngSeed;
    std::vector<std::string> productionQueue, activeMissions;
    GameProgressData() : researchProgress(0), turnNumber(0), rngSeed(1) {}
};
struct SessionData {
    bool present, started, finished;
    int playerCount, currentPlayer, actionsLeft;
    std::string rulesName;
    std::vector<int> controlPointX, controlPointY, controlOwners, scores;
    SessionData() : present(false), started(false), finished(false), playerCount(1), currentPlayer(0), actionsLeft(0) {}
};
class GameMemento {
public:
    int version;
    mutable std::string checksum;
    std::vector<UnitData> unitsData;
    std::vector<BaseData> baseData;
    MapData mapData;
    std::vector<NeutralObjectData> neutralObjectsData;
    GameProgressData gameProgressData;
    SessionData sessionData;
    GameMemento() : version(1) {}
    const std::vector<UnitData>& units() const { return unitsData; }
    const std::vector<BaseData>& bases() const { return baseData; }
    const MapData& map() const { return mapData; }
};