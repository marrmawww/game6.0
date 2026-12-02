#pragma once
#include <memory>
#include <ostream>
#include <vector>
#include "Base.h"
#include "TerrainMap.h"
#include "Unit.h"

class GameSnapshotAdapter;

class GameController {
public:
    GameController(int width, int height, int seed = 1);

    TerrainMap& map() { return map_; }
    const TerrainMap& map() const { return map_; }

    Base& addBase(const std::string& name, char symbol, int x, int y,
                  int health, size_t maxUnits, int defenseLevel);

 
    std::shared_ptr<Unit> spawnUnit(Base& base, UnitType type, int x, int y);

    bool moveUnit(Unit& unit, int dx, int dy);

    bool attackUnit(Unit& attacker, Unit& target);
    bool attackBase(Unit& attacker, Base& base);

   
    bool interactWithObject(Unit& unit);

    void endTurn();
    int getTurn() const { return turn_; }
    void setResearchProgress(const std::string& name, int progress) { currentResearch_ = name; researchProgress_ = progress; }
    void enqueueProduction(const std::string& item) { productionQueue_.push_back(item); }
    void clearProductionQueue() { productionQueue_.clear(); }
    void setActiveMissions(const std::vector<std::string>& missions) { activeMissions_ = missions; }
    const std::vector<std::string>& getProductionQueue() const { return productionQueue_; }
    const std::string& getCurrentResearch() const { return currentResearch_; }
    int getResearchProgress() const { return researchProgress_; }
    const std::vector<std::string>& getActiveMissions() const { return activeMissions_; }
    void setTurnForRestore(int value) { turn_ = value; }
    const std::vector<std::unique_ptr<Base> >& getBases() const { return bases_; }


    void printMap(std::ostream& os) const;


private:
    friend class GameSnapshotAdapter;
    char getCellSymbol(int x, int y) const;
    bool isCellFree(int x, int y) const;
    int nextRandom();   

    TerrainMap map_;
    std::vector<std::unique_ptr<Base> > bases_;
    long long seed_;
    int turn_;
    std::string currentResearch_;
    int researchProgress_ = 0;
    std::vector<std::string> productionQueue_;
    std::vector<std::string> activeMissions_;
};
