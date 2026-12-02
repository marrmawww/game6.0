#include "GameSnapshotAdapter.h"
#include "GameSaver.h"
#include "GameLoader.h"
#include "../../02_Units/UnitFactory.h"
#include "../../02_Units/Archer.h"
#include "../../04_NeutralObjects/Trap.h"
#include "../../04_NeutralObjects/TreasureChest.h"
#include "../../04_NeutralObjects/Altar.h"
#include "../../04_NeutralObjects/EnergySource.h"
#include "../../04_NeutralObjects/Strategies.h"
#include "../../03_Terrain/Forest.h"
#include "../../03_Terrain/Mountains.h"
#include "../../03_Terrain/Plains.h"
#include "../../03_Terrain/Swamp.h"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>

static char terrainCode(const Terrain& t) {
    const std::string n=t.getName();
    if(n=="Лес") return '*'; if(n=="Болото") return '~'; if(n=="Горы") return '^'; return '.';
}
static UnitKind checkedKind(int v) {
    if(v<0 || v>=KIND_COUNT) throw std::runtime_error("Неизвестный тип юнита в сохранении");
    return static_cast<UnitKind>(v);
}
GameMemento GameSnapshotAdapter::createMemento(const GameController& game) {
    GameMemento m; m.gameProgressData.turnNumber=game.getTurn(); m.gameProgressData.rngSeed=static_cast<int>(game.seed_);
    m.gameProgressData.currentResearch=game.currentResearch_;
    m.gameProgressData.researchProgress=game.researchProgress_;
    m.gameProgressData.productionQueue=game.productionQueue_;
    m.gameProgressData.activeMissions=game.activeMissions_;
    const TerrainMap& map=game.map(); m.mapData.width=map.getWidth(); m.mapData.height=map.getHeight();
    for(int y=0;y<map.getHeight();++y){ std::string row; for(int x=0;x<map.getWidth();++x) row+=terrainCode(map.getRealTerrain(x,y)); m.mapData.terrainRows.push_back(row); }
    const auto& bases=game.getBases();
    for(const auto& bp:bases){
        const Base& b=*bp; BaseData bd; bd.name=b.name_; bd.symbol=b.symbol_; bd.health=b.health_; bd.maxHealth=b.maxHealth_; bd.defenseLevel=b.defenseLevel_; bd.maxUnits=static_cast<int>(b.maxUnits_); bd.x=b.x_; bd.y=b.y_;
        bd.gold=b.resources_.gold; bd.wood=b.resources_.wood; bd.metal=b.resources_.metal; bd.energy=b.resources_.energy; bd.healedThisTurn=b.healedThisTurn_; bd.activeBuildingProcess=b.activeBuildingProcess_;
        for(const auto& x:b.builtBuildings_) { BuildingData v; v.type=x.name_; v.level=x.level_; v.buildProgress=x.constructionTurnsRemaining_; v.upgradeProgress=x.upgradeTurnsRemaining_; bd.buildings.push_back(v); }
        for(const auto& x:b.buildingQueue_) { BuildingData v; v.type=x.name_; v.level=x.level_; v.buildProgress=x.constructionTurnsRemaining_; v.upgradeProgress=x.upgradeTurnsRemaining_; bd.buildingQueue.push_back(v); }
        m.baseData.push_back(bd);
        for(const auto& up:b.units_){ const Unit& u=*up; UnitData d; d.id=u.id_; d.type=static_cast<int>(u.getKind()); d.health=u.health_.getValue(); d.maxHealth=u.health_.getMax(); d.attack=u.attack_.getValue(); d.armor=u.armor_.getValue(); d.x=u.x_; d.y=u.y_; d.actionPoints=static_cast<int>(u.movePoints_); d.movePoints=u.movePoints_; d.speed=u.speed_; d.range=u.getRange(); d.attackBuffValue=u.attackBuff_.value; d.attackBuffTurns=u.attackBuff_.turns; d.speedBuffValue=u.speedBuff_.value; d.speedBuffTurns=u.speedBuff_.turns; d.rangeBuffValue=u.rangeBuff_.value; d.rangeBuffTurns=u.rangeBuff_.turns; d.stuckTurns=u.stuckTurns_; d.ownerSymbol=b.symbol_; d.order=u.currentOrder_; d.state=u.isAlive()?"alive":"dead"; m.unitsData.push_back(d); }
    }
    for(int y=0;y<map.getHeight();++y) for(int x=0;x<map.getWidth();++x) {
        NeutralObject* o=map.getNeutralObjectAt(x,y); if(!o) continue;
        NeutralObjectData n; n.x=x; n.y=y; n.type=o->getName(); n.usesLeft=o->usesLeft_; n.charges=(o->usesLeft_ < 0 ? 0 : o->usesLeft_); n.used=(o->usesLeft_ == 0);
        n.visitors=o->visitors_; n.oncePerUnit=o->oncePerUnit_;
        if(auto t=dynamic_cast<Trap*>(o)) { n.type="Trap"; if(auto d=dynamic_cast<DamageStrategy*>(t->strategy_.get())) n.damage=d->damage_; }
        else if(auto c=dynamic_cast<TreasureChest*>(o)) { n.type="TreasureChest"; if(auto r=dynamic_cast<ResourceStrategy*>(c->strategy_.get())) { n.lootGold=r->loot_.gold; n.lootWood=r->loot_.wood; n.lootMetal=r->loot_.metal; n.lootEnergy=r->loot_.energy; } }
        else if(dynamic_cast<Altar*>(o)) n.type="Altar";
        else if(dynamic_cast<EnergySource*>(o)) n.type="EnergySource";
        else throw std::runtime_error("Неизвестный тип нейтрального объекта");
        m.neutralObjectsData.push_back(n);
    }
    return m;
}
void GameSnapshotAdapter::restore(GameController& game,const GameMemento& m) {
    // Полная проверка снимка до изменения работающей игры.
    if (m.mapData.width <= 0 || m.mapData.height <= 0 ||
        m.mapData.width > 1000 || m.mapData.height > 1000 ||
        m.mapData.terrainRows.size() != static_cast<size_t>(m.mapData.height))
        throw std::runtime_error("Некорректные размеры карты сохранения");
    for (const auto& row : m.mapData.terrainRows) {
        if (row.size() != static_cast<size_t>(m.mapData.width))
            throw std::runtime_error("Некорректная ширина строки карты");
        for (char c : row)
            if (c != '.' && c != '*' && c != '~' && c != '^')
                throw std::runtime_error("Неизвестный тип ландшафта");
    }
    // GameMediator и менеджеры ЛР4 используют первые две базы как игрока и противника.
    if (m.baseData.size() < 2)
        throw std::runtime_error("Сохранение должно содержать минимум две базы");
    std::set<char> symbols;
    std::map<char, size_t> unitsPerBase;
    for (const auto& b : m.baseData) {
        if (!symbols.insert(b.symbol).second)
            throw std::runtime_error("В сохранении повторяется символ базы");
        if (b.x < 0 || b.y < 0 || b.x >= m.mapData.width || b.y >= m.mapData.height ||
            b.health < 0 || b.maxHealth <= 0 || b.health > b.maxHealth ||
            b.maxUnits < 0 || b.healedThisTurn < 0)
            throw std::runtime_error("Некорректные данные базы");
        for (const auto& building : b.buildings)
            if (building.level < 1 || building.buildProgress < 0 || building.upgradeProgress < 0)
                throw std::runtime_error("Некорректное состояние здания");
        for (const auto& building : b.buildingQueue)
            if (building.level < 1 || building.buildProgress < 0 || building.upgradeProgress < 0)
                throw std::runtime_error("Некорректная очередь строительства");
    }
    std::set<int> ids;
    for (const auto& u : m.unitsData) {
        if (u.id <= 0 || !ids.insert(u.id).second)
            throw std::runtime_error("Повторяющийся или некорректный ID юнита");
        if (u.x < 0 || u.y < 0 || u.x >= m.mapData.width || u.y >= m.mapData.height)
            throw std::runtime_error("Координаты юнита вне карты");
        checkedKind(u.type);
        if ((u.state != "alive" && u.state != "dead") || (u.state == "alive") != (u.health > 0) ||
            u.actionPoints != static_cast<int>(u.movePoints) || u.health < 0 || u.maxHealth <= 0 || u.health > u.maxHealth ||
            u.attack < 0 || u.armor < 0 || u.movePoints < 0 || u.speed < 0 ||
            u.range < 1 || u.attackBuffTurns < 0 || u.speedBuffTurns < 0 ||
            u.rangeBuffTurns < 0 || u.stuckTurns < 0)
            throw std::runtime_error("Некорректные характеристики юнита");
        if (!symbols.count(u.ownerSymbol))
            throw std::runtime_error("Юнит ссылается на отсутствующую базу");
        ++unitsPerBase[u.ownerSymbol];
    }
    for (const auto& b : m.baseData)
        if (unitsPerBase[b.symbol] > static_cast<size_t>(b.maxUnits))
            throw std::runtime_error("В сохранении превышен лимит юнитов базы");
    std::set<std::pair<int,int> > objectCells;
    for (const auto& n : m.neutralObjectsData) {
        if (n.x < 0 || n.y < 0 || n.x >= m.mapData.width || n.y >= m.mapData.height ||
            !objectCells.insert(std::make_pair(n.x,n.y)).second ||
            n.usesLeft < -1 || n.charges != (n.usesLeft < 0 ? 0 : n.usesLeft) || n.used != (n.usesLeft == 0) || n.damage < 0 || n.lootGold < 0 || n.lootWood < 0 ||
            n.lootMetal < 0 || n.lootEnergy < 0)
            throw std::runtime_error("Некорректные данные нейтрального объекта");
        if (n.type != "Trap" && n.type != "TreasureChest" &&
            n.type != "Altar" && n.type != "EnergySource")
            throw std::runtime_error("Неизвестный тип нейтрального объекта");
        for (int visitor : n.visitors)
            if (!ids.count(visitor))
                throw std::runtime_error("Нейтральный объект ссылается на отсутствующий ID юнита");
    }
    if (m.gameProgressData.turnNumber < 0 || m.gameProgressData.researchProgress < 0)
        throw std::runtime_error("Некорректный игровой прогресс");

    // Подготовительный этап: все потенциально бросающие исключения операции выполняются
    // на временных объектах. До точки commit живая игра не изменяется.
    TerrainMap stagedMap(m.mapData.width, m.mapData.height);
    stagedMap.loadFromText(m.mapData.terrainRows);
    for (const auto& n : m.neutralObjectsData) {
        std::unique_ptr<NeutralObject> obj;
        if (n.type == "Trap") obj.reset(new Trap(n.damage));
        else if (n.type == "TreasureChest")
            obj.reset(new TreasureChest(Resources(n.lootGold,n.lootWood,n.lootMetal,n.lootEnergy)));
        else if (n.type == "Altar") obj.reset(new Altar());
        else obj.reset(new EnergySource());
        obj->usesLeft_ = n.usesLeft;
        obj->visitors_ = n.visitors;
        obj->oncePerUnit_ = n.oncePerUnit;
        stagedMap.objects_[n.y][n.x] = std::move(obj);
    }

    const size_t oldCount = game.bases_.size();
    const size_t newCount = m.baseData.size();
    if (oldCount < 2)
        throw std::runtime_error("Текущая игра должна содержать две базовые стороны");

    std::vector<std::unique_ptr<Base> > stagedBaseObjects(newCount);
    std::vector<Base*> targetBases(newCount, nullptr);
    for (size_t i = 0; i < newCount; ++i) {
        const BaseData& d = m.baseData[i];
        std::unique_ptr<Base> b(new Base(d.name,d.symbol,d.x,d.y,d.maxHealth,
            static_cast<size_t>(d.maxUnits),d.defenseLevel,
            Resources(d.gold,d.wood,d.metal,d.energy)));
        b->health_ = d.health;
        b->healedThisTurn_ = d.healedThisTurn;
        b->activeBuildingProcess_ = d.activeBuildingProcess;
        for (const auto& x : d.buildings) {
            Building v(x.type,x.buildProgress);
            v.level_ = x.level; v.upgradeTurnsRemaining_ = x.upgradeProgress;
            b->builtBuildings_.push_back(v);
        }
        for (const auto& x : d.buildingQueue) {
            Building v(x.type,x.buildProgress);
            v.level_ = x.level; v.upgradeTurnsRemaining_ = x.upgradeProgress;
            b->buildingQueue_.push_back(v);
        }
        stagedBaseObjects[i] = std::move(b);
        targetBases[i] = i < oldCount ? game.bases_[i].get() : stagedBaseObjects[i].get();
    }

    std::vector<std::vector<std::shared_ptr<Unit> > > stagedUnits(newCount);
    std::vector<size_t> stagedAlive(newCount,0);
    for (const auto& d : m.unitsData) {
        size_t ownerIndex = 0;
        while (ownerIndex < newCount && m.baseData[ownerIndex].symbol != d.ownerSymbol) ++ownerIndex;
        if (ownerIndex == newCount) throw std::runtime_error("Не найден владелец юнита");
        std::unique_ptr<Unit> raw = factoryFor(checkedKind(d.type)).createUnit(
            checkedKind(d.type),d.x,d.y);
        raw->id_ = d.id;
        raw->currentOrder_ = d.order;
        raw->health_ = Health(d.maxHealth);
        raw->health_.decrease(d.maxHealth-d.health);
        raw->armor_ = Armor(d.armor);
        raw->attack_ = Attack(d.attack);
        raw->movePoints_ = d.movePoints;
        raw->speed_ = d.speed;
        raw->attackBuff_.value = d.attackBuffValue;
        raw->attackBuff_.turns = d.attackBuffTurns;
        raw->speedBuff_.value = d.speedBuffValue;
        raw->speedBuff_.turns = d.speedBuffTurns;
        raw->rangeBuff_.value = d.rangeBuffValue;
        raw->rangeBuff_.turns = d.rangeBuffTurns;
        raw->stuckTurns_ = d.stuckTurns;
        if (auto ar = dynamic_cast<Archer*>(raw.get())) ar->range_ = d.range;
        raw->owner_ = targetBases[ownerIndex];
        raw->destroyedSent_ = !raw->isAlive();
        std::shared_ptr<Unit> unit(raw.release());
        unit->subscribe(targetBases[ownerIndex]);
        stagedUnits[ownerIndex].push_back(unit);
        if (unit->isAlive()) ++stagedAlive[ownerIndex];
    }

    // Подготовить также динамические поля прогресса до commit.
    std::string stagedResearch = m.gameProgressData.currentResearch;
    std::vector<std::string> stagedProduction = m.gameProgressData.productionQueue;
    std::vector<std::string> stagedMissions = m.gameProgressData.activeMissions;
    std::vector<std::unique_ptr<Base> > nextBases;
    nextBases.reserve(newCount);

    // COMMIT: после этой точки выполняются только swap/перемещения и простые присваивания.
    // Первые две базы сохраняют адреса, поэтому ссылки менеджеров ЛР4 остаются валидными.
    for (auto& bp : game.bases_) {
        Base& b = *bp;
        for (auto& u : b.units_) {
            u->unsubscribe(&b);
            u->setOwner(nullptr);
        }
    }
    game.map_.swap(stagedMap);

    for (size_t i = 0; i < std::min(oldCount,newCount); ++i) {
        Base& live = *game.bases_[i];
        Base& staged = *stagedBaseObjects[i];
        live.name_.swap(staged.name_);
        std::swap(live.symbol_,staged.symbol_);
        std::swap(live.x_,staged.x_); std::swap(live.y_,staged.y_);
        std::swap(live.health_,staged.health_); std::swap(live.maxHealth_,staged.maxHealth_);
        std::swap(live.maxUnits_,staged.maxUnits_);
        std::swap(live.defenseLevel_,staged.defenseLevel_);
        std::swap(live.resources_,staged.resources_);
        live.builtBuildings_.swap(staged.builtBuildings_);
        live.buildingQueue_.swap(staged.buildingQueue_);
        std::swap(live.activeBuildingProcess_,staged.activeBuildingProcess_);
        std::swap(live.healedThisTurn_,staged.healedThisTurn_);
        live.units_.swap(stagedUnits[i]);
        live.history_.clear();
        live.aliveCount_ = stagedAlive[i];
    }
    for (size_t i = oldCount; i < newCount; ++i) {
        stagedBaseObjects[i]->units_.swap(stagedUnits[i]);
        stagedBaseObjects[i]->aliveCount_ = stagedAlive[i];
    }

    for (size_t i = 0; i < std::min(oldCount,newCount); ++i)
        nextBases.push_back(std::move(game.bases_[i]));
    for (size_t i = oldCount; i < newCount; ++i)
        nextBases.push_back(std::move(stagedBaseObjects[i]));
    game.bases_.swap(nextBases);

    int maxId = 0;
    for (const auto& d : m.unitsData) maxId = std::max(maxId,d.id);
    Unit::ensureNextIdAtLeast(maxId);
    game.turn_ = m.gameProgressData.turnNumber;
    game.seed_ = m.gameProgressData.rngSeed;
    game.currentResearch_.swap(stagedResearch);
    game.researchProgress_ = m.gameProgressData.researchProgress;
    game.productionQueue_.swap(stagedProduction);
    game.activeMissions_.swap(stagedMissions);
}
void GameSnapshotAdapter::save(const GameController& game,const std::string& file){ GameSaver().save(createMemento(game),file); }
void GameSnapshotAdapter::load(GameController& game,const std::string& file){ GameMemento temp=GameLoader().load(file); restore(game,temp); }

// integration extension
