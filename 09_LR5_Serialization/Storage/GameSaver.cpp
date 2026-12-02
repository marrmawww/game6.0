#include "GameSaver.h"
#include "FileValidator.h"
#include "JsonValue.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cstdio>
#ifdef _WIN32
#include <windows.h>
#endif

static JsonValue strings(const std::vector<std::string>& values) {
    JsonValue a=JsonValue::array(); for(const auto& v:values)a.push(JsonValue::str(v)); return a;
}
static JsonValue integers(const std::vector<int>& values) {
    JsonValue a=JsonValue::array(); for(int v:values)a.push(JsonValue::num(v)); return a;
}
static JsonValue buildingJson(const BuildingData& b) {
    JsonValue v=JsonValue::object();
    v["type"]=JsonValue::str(b.type); v["health"]=JsonValue::num(b.health);
    v["x"]=JsonValue::num(b.x); v["y"]=JsonValue::num(b.y);
    v["level"]=JsonValue::num(b.level); v["buildProgress"]=JsonValue::num(b.buildProgress);
    v["upgradeProgress"]=JsonValue::num(b.upgradeProgress); return v;
}
static JsonValue mementoJson(const GameMemento& m) {
    JsonValue root=JsonValue::object();
    root["format"]=JsonValue::str("GameMemento");
    root["version"]=JsonValue::num(m.version);
    JsonValue map=JsonValue::object();
    map["width"]=JsonValue::num(m.mapData.width); map["height"]=JsonValue::num(m.mapData.height);
    map["terrainRows"]=strings(m.mapData.terrainRows); root["mapData"]=map;

    JsonValue bases=JsonValue::array();
    for(const auto& b:m.baseData) {
        JsonValue v=JsonValue::object();
        v["name"]=JsonValue::str(b.name); v["symbol"]=JsonValue::num(static_cast<unsigned char>(b.symbol));
        v["health"]=JsonValue::num(b.health); v["maxHealth"]=JsonValue::num(b.maxHealth);
        v["defenseLevel"]=JsonValue::num(b.defenseLevel); v["maxUnits"]=JsonValue::num(b.maxUnits);
        v["x"]=JsonValue::num(b.x); v["y"]=JsonValue::num(b.y);
        v["gold"]=JsonValue::num(b.gold); v["wood"]=JsonValue::num(b.wood);
        v["metal"]=JsonValue::num(b.metal); v["energy"]=JsonValue::num(b.energy);
        v["healedThisTurn"]=JsonValue::num(b.healedThisTurn);
        v["activeBuildingProcess"]=JsonValue::boolean(b.activeBuildingProcess);
        JsonValue buildings=JsonValue::array(); for(const auto& x:b.buildings)buildings.push(buildingJson(x));
        JsonValue queue=JsonValue::array(); for(const auto& x:b.buildingQueue)queue.push(buildingJson(x));
        v["buildings"]=buildings; v["buildingQueue"]=queue; bases.push(v);
    }
    root["baseData"]=bases;

    JsonValue units=JsonValue::array();
    for(const auto& u:m.unitsData) {
        JsonValue v=JsonValue::object();
        v["id"]=JsonValue::num(u.id); v["type"]=JsonValue::num(u.type);
        v["health"]=JsonValue::num(u.health); v["maxHealth"]=JsonValue::num(u.maxHealth);
        v["attack"]=JsonValue::num(u.attack); v["armor"]=JsonValue::num(u.armor);
        v["x"]=JsonValue::num(u.x); v["y"]=JsonValue::num(u.y);
        v["actionPoints"]=JsonValue::num(u.actionPoints); v["movePoints"]=JsonValue::num(u.movePoints);
        v["attackBuffValue"]=JsonValue::num(u.attackBuffValue); v["attackBuffTurns"]=JsonValue::num(u.attackBuffTurns);
        v["speedBuffValue"]=JsonValue::num(u.speedBuffValue); v["speedBuffTurns"]=JsonValue::num(u.speedBuffTurns);
        v["rangeBuffValue"]=JsonValue::num(u.rangeBuffValue); v["rangeBuffTurns"]=JsonValue::num(u.rangeBuffTurns);
        v["stuckTurns"]=JsonValue::num(u.stuckTurns); v["speed"]=JsonValue::num(u.speed); v["range"]=JsonValue::num(u.range);
        v["ownerSymbol"]=JsonValue::num(static_cast<unsigned char>(u.ownerSymbol));
        v["order"]=JsonValue::str(u.order); v["state"]=JsonValue::str(u.state); units.push(v);
    }
    root["unitsData"]=units;

    JsonValue objects=JsonValue::array();
    for(const auto& n:m.neutralObjectsData) {
        JsonValue v=JsonValue::object();
        v["type"]=JsonValue::str(n.type); v["x"]=JsonValue::num(n.x); v["y"]=JsonValue::num(n.y);
        v["usesLeft"]=JsonValue::num(n.usesLeft); v["charges"]=JsonValue::num(n.charges);
        v["used"]=JsonValue::boolean(n.used); v["damage"]=JsonValue::num(n.damage);
        v["lootGold"]=JsonValue::num(n.lootGold); v["lootWood"]=JsonValue::num(n.lootWood);
        v["lootMetal"]=JsonValue::num(n.lootMetal); v["lootEnergy"]=JsonValue::num(n.lootEnergy);
        v["oncePerUnit"]=JsonValue::boolean(n.oncePerUnit); v["visitors"]=integers(n.visitors);
        objects.push(v);
    }
    root["neutralObjectsData"]=objects;

    JsonValue progress=JsonValue::object();
    progress["currentResearch"]=JsonValue::str(m.gameProgressData.currentResearch);
    progress["researchProgress"]=JsonValue::num(m.gameProgressData.researchProgress);
    progress["turnNumber"]=JsonValue::num(m.gameProgressData.turnNumber);
    progress["rngSeed"]=JsonValue::num(m.gameProgressData.rngSeed);
    progress["productionQueue"]=strings(m.gameProgressData.productionQueue);
    progress["activeMissions"]=strings(m.gameProgressData.activeMissions);
    root["gameProgressData"]=progress;
    if (m.sessionData.present) {
        JsonValue session=JsonValue::object();
        session["started"]=JsonValue::boolean(m.sessionData.started);
        session["finished"]=JsonValue::boolean(m.sessionData.finished);
        session["playerCount"]=JsonValue::num(m.sessionData.playerCount);
        session["currentPlayer"]=JsonValue::num(m.sessionData.currentPlayer);
        session["actionsLeft"]=JsonValue::num(m.sessionData.actionsLeft);
        session["rulesName"]=JsonValue::str(m.sessionData.rulesName);
        session["controlPointX"]=integers(m.sessionData.controlPointX);
        session["controlPointY"]=integers(m.sessionData.controlPointY);
        session["controlOwners"]=integers(m.sessionData.controlOwners);
        session["scores"]=integers(m.sessionData.scores);
        root["sessionData"]=session;
    }
    return root;
}
static std::string jsonBody(const GameMemento& m) { return mementoJson(m).dump(); }

std::string GameSaver::calculateChecksum(const GameMemento& m) {
    const std::string body=jsonBody(m);
    std::ostringstream value;
    value<<std::hex<<std::setw(8)<<std::setfill('0')<<FileValidator::crc32(body);
    return value.str();
}
void GameSaver::save(const GameMemento& m,const std::string& filename) const {
    if(m.version!=1) throw std::invalid_argument("Неподдерживаемая версия снимка");
    if(m.mapData.width<=0||m.mapData.height<=0||m.mapData.terrainRows.size()!=static_cast<size_t>(m.mapData.height))
        throw std::invalid_argument("Некорректный снимок: размеры карты и число строк не совпадают");
    for(const auto& row:m.mapData.terrainRows) if(row.size()!=static_cast<size_t>(m.mapData.width))
        throw std::invalid_argument("Некорректный снимок: длина строки карты не совпадает с шириной");
    const std::string body=jsonBody(m);
    m.checksum=calculateChecksum(m);
    const std::string temporary=filename+".tmp";
    {
        std::ofstream out(temporary.c_str(),std::ios::binary|std::ios::trunc);
        if(!out)throw std::runtime_error("Не удалось создать временный файл сохранения");
        out<<FileValidator::signature()<<'\n'<<m.version<<'\n'
           <<std::hex<<std::setw(8)<<std::setfill('0')<<FileValidator::crc32(body)<<'\n';
        out.write(body.data(),static_cast<std::streamsize>(body.size()));out.flush();
        if(!out){out.close();std::remove(temporary.c_str());throw std::runtime_error("Ошибка записи временного файла сохранения");}
    }
#ifdef _WIN32
    if(!MoveFileExA(temporary.c_str(),filename.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        std::remove(temporary.c_str());throw std::runtime_error("Не удалось атомарно заменить файл сохранения");
    }
#else
    if(std::rename(temporary.c_str(),filename.c_str())!=0){std::remove(temporary.c_str());throw std::runtime_error("Не удалось атомарно заменить файл сохранения");}
#endif
}
