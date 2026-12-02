#include "GameLoader.h"
#include "FileValidator.h"
#include "JsonValue.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <set>
#include <utility>
#include <cmath>

static int integer(const JsonValue& o,const std::string& k){return o.at(k).asInt();}
static double real(const JsonValue& o,const std::string& k){double v=o.at(k).asNumber();if(!std::isfinite(v))throw std::runtime_error("JSON: нечисловое значение "+k);return v;}
static std::string stringValue(const JsonValue& o,const std::string& k){return o.at(k).asString();}
static bool booleanValue(const JsonValue& o,const std::string& k){return o.at(k).asBool();}
static std::vector<std::string> readStrings(const JsonValue& a){
    if(a.type!=JsonValue::Array)throw std::runtime_error("JSON: ожидался массив строк");
    std::vector<std::string> out;for(const auto& v:a.arrayValue)out.push_back(v.asString());return out;
}
static std::vector<int> readInts(const JsonValue& a){
    if(a.type!=JsonValue::Array)throw std::runtime_error("JSON: ожидался массив целых чисел");
    std::vector<int> out;for(const auto& v:a.arrayValue)out.push_back(v.asInt());return out;
}
static BuildingData readBuilding(const JsonValue& v){
    BuildingData b;b.type=stringValue(v,"type");b.health=integer(v,"health");b.x=integer(v,"x");b.y=integer(v,"y");
    b.level=integer(v,"level");b.buildProgress=integer(v,"buildProgress");b.upgradeProgress=integer(v,"upgradeProgress");return b;
}
static GameMemento parseMemento(const std::string& body){
    JsonValue root=JsonValue::parse(body);
    if(root.type!=JsonValue::Object)throw std::runtime_error("JSON: корень должен быть объектом");
    if(stringValue(root,"format")!="GameMemento")throw std::runtime_error("JSON: неверный формат снимка");
    GameMemento m;m.version=integer(root,"version");
    const JsonValue& map=root.at("mapData");
    m.mapData.width=integer(map,"width");m.mapData.height=integer(map,"height");
    m.mapData.terrainRows=readStrings(map.at("terrainRows"));

    const JsonValue& bases=root.at("baseData");
    if(bases.type!=JsonValue::Array)throw std::runtime_error("JSON: baseData должен быть массивом");
    for(const auto& v:bases.arrayValue){
        BaseData b;b.name=stringValue(v,"name");
        int sym=integer(v,"symbol");if(sym<0||sym>255)throw std::runtime_error("Некорректный символ базы");b.symbol=static_cast<char>(sym);
        b.health=integer(v,"health");b.maxHealth=integer(v,"maxHealth");b.defenseLevel=integer(v,"defenseLevel");
        b.maxUnits=integer(v,"maxUnits");b.x=integer(v,"x");b.y=integer(v,"y");
        b.gold=integer(v,"gold");b.wood=integer(v,"wood");b.metal=integer(v,"metal");b.energy=integer(v,"energy");
        b.healedThisTurn=integer(v,"healedThisTurn");b.activeBuildingProcess=booleanValue(v,"activeBuildingProcess");
        const JsonValue& buildings=v.at("buildings");if(buildings.type!=JsonValue::Array)throw std::runtime_error("JSON: buildings должен быть массивом");
        for(const auto& x:buildings.arrayValue)b.buildings.push_back(readBuilding(x));
        const JsonValue& queue=v.at("buildingQueue");if(queue.type!=JsonValue::Array)throw std::runtime_error("JSON: buildingQueue должен быть массивом");
        for(const auto& x:queue.arrayValue)b.buildingQueue.push_back(readBuilding(x));
        m.baseData.push_back(b);
    }

    const JsonValue& units=root.at("unitsData");
    if(units.type!=JsonValue::Array)throw std::runtime_error("JSON: unitsData должен быть массивом");
    for(const auto& v:units.arrayValue){
        UnitData u;u.id=integer(v,"id");u.type=integer(v,"type");u.health=integer(v,"health");u.maxHealth=integer(v,"maxHealth");
        u.attack=integer(v,"attack");u.armor=integer(v,"armor");u.x=integer(v,"x");u.y=integer(v,"y");
        u.actionPoints=integer(v,"actionPoints");u.movePoints=real(v,"movePoints");
        u.attackBuffValue=integer(v,"attackBuffValue");u.attackBuffTurns=integer(v,"attackBuffTurns");
        u.speedBuffValue=integer(v,"speedBuffValue");u.speedBuffTurns=integer(v,"speedBuffTurns");
        u.rangeBuffValue=integer(v,"rangeBuffValue");u.rangeBuffTurns=integer(v,"rangeBuffTurns");
        u.stuckTurns=integer(v,"stuckTurns");u.speed=integer(v,"speed");u.range=integer(v,"range");
        int owner=integer(v,"ownerSymbol");if(owner<0||owner>255)throw std::runtime_error("Некорректный ownerSymbol");u.ownerSymbol=static_cast<char>(owner);
        u.order=stringValue(v,"order");u.state=stringValue(v,"state");
        m.unitsData.push_back(u);
    }

    const JsonValue& objects=root.at("neutralObjectsData");
    if(objects.type!=JsonValue::Array)throw std::runtime_error("JSON: neutralObjectsData должен быть массивом");
    for(const auto& v:objects.arrayValue){
        NeutralObjectData n;n.type=stringValue(v,"type");n.x=integer(v,"x");n.y=integer(v,"y");
        n.usesLeft=integer(v,"usesLeft");n.charges=integer(v,"charges");n.used=booleanValue(v,"used");
        n.damage=integer(v,"damage");n.lootGold=integer(v,"lootGold");n.lootWood=integer(v,"lootWood");
        n.lootMetal=integer(v,"lootMetal");n.lootEnergy=integer(v,"lootEnergy");
        n.oncePerUnit=booleanValue(v,"oncePerUnit");n.visitors=readInts(v.at("visitors"));m.neutralObjectsData.push_back(n);
    }

    const JsonValue& progress=root.at("gameProgressData");
    m.gameProgressData.currentResearch=stringValue(progress,"currentResearch");
    m.gameProgressData.researchProgress=integer(progress,"researchProgress");
    m.gameProgressData.turnNumber=integer(progress,"turnNumber");m.gameProgressData.rngSeed=integer(progress,"rngSeed");
    m.gameProgressData.productionQueue=readStrings(progress.at("productionQueue"));
    m.gameProgressData.activeMissions=readStrings(progress.at("activeMissions"));
    const auto sessionIt=root.objectValue.find("sessionData");
    if (sessionIt!=root.objectValue.end()) {
        const JsonValue& v=sessionIt->second; m.sessionData.present=true;
        m.sessionData.started=booleanValue(v,"started"); m.sessionData.finished=booleanValue(v,"finished");
        m.sessionData.playerCount=integer(v,"playerCount"); m.sessionData.currentPlayer=integer(v,"currentPlayer");
        m.sessionData.actionsLeft=integer(v,"actionsLeft"); m.sessionData.rulesName=stringValue(v,"rulesName");
        m.sessionData.controlPointX=readInts(v.at("controlPointX")); m.sessionData.controlPointY=readInts(v.at("controlPointY"));
        m.sessionData.controlOwners=readInts(v.at("controlOwners")); m.sessionData.scores=readInts(v.at("scores"));
        if (m.sessionData.playerCount<1 || m.sessionData.playerCount>2 || m.sessionData.currentPlayer<0 ||
            m.sessionData.currentPlayer>=m.sessionData.playerCount || m.sessionData.actionsLeft<0 ||
            m.sessionData.controlPointX.size()!=m.sessionData.controlPointY.size() ||
            m.sessionData.controlPointX.size()!=m.sessionData.controlOwners.size() ||
            m.sessionData.controlPointX.size()>1000 || m.sessionData.scores.size()>2)
            throw std::runtime_error("Некорректные данные игровой сессии");
        for (int owner:m.sessionData.controlOwners) if(owner < -1 || owner >= m.sessionData.playerCount)
            throw std::runtime_error("Некорректный владелец контрольной точки");
    }
    return m;
}

GameMemento GameLoader::load(const std::string& filename) const {
    std::ifstream in(filename.c_str(),std::ios::binary);
    if(!in)throw std::runtime_error("Не удалось открыть файл сохранения");
    if(!FileValidator::validateSignature(in))throw std::runtime_error("Неверная сигнатура GAME_SAVE_V1");
    int version=0;std::string versionLine;
    if(!std::getline(in,versionLine))throw std::runtime_error("Отсутствует версия сохранения");
    {std::istringstream v(versionLine);char extra;if(!(v>>version)||(v>>extra)||version!=1)throw std::runtime_error("Неподдерживаемая версия сохранения");}
    std::string checksum, body;
    std::ifstream second(filename.c_str(),std::ios::binary);
    std::string ignored;
    std::getline(second,ignored);std::getline(second,ignored);
    if(!std::getline(second,checksum))throw std::runtime_error("Отсутствует контрольная сумма");
    body.assign((std::istreambuf_iterator<char>(second)),std::istreambuf_iterator<char>());
    std::istringstream cs(checksum);unsigned int expected=0;char extra;
    cs>>std::hex>>expected;
    if(!cs||(cs>>extra)||expected!=FileValidator::crc32(body))throw std::runtime_error("Контрольная сумма не совпадает");

    GameMemento m=parseMemento(body);m.checksum=checksum;
    if(m.version!=version)throw std::runtime_error("Версия JSON и заголовка не совпадает");
    if(m.mapData.width<=0||m.mapData.height<=0||m.mapData.width>1000||m.mapData.height>1000||
       m.mapData.terrainRows.size()!=static_cast<size_t>(m.mapData.height))
        throw std::runtime_error("Некорректные размеры карты");
    for(const auto& row:m.mapData.terrainRows){
        if(row.size()!=static_cast<size_t>(m.mapData.width))throw std::runtime_error("Некорректная строка ландшафта");
        for(char c:row)if(c!='.'&&c!='*'&&c!='~'&&c!='^')throw std::runtime_error("Неизвестный тип ландшафта");
    }
    if(m.gameProgressData.turnNumber<0||m.gameProgressData.researchProgress<0)throw std::runtime_error("Некорректный прогресс игры");
    std::set<int> ids;
    for(const auto& u:m.unitsData){
        if(u.id<=0||!ids.insert(u.id).second||u.health<0||u.maxHealth<u.health||u.actionPoints<0||
           u.movePoints<0||u.speed<0||u.range<1||u.attackBuffTurns<0||u.speedBuffTurns<0||
           u.rangeBuffTurns<0||u.stuckTurns<0)throw std::runtime_error("Некорректные данные юнита");
    }
    std::set<char> symbols;for(const auto& b:m.baseData){
        if(b.health<0||b.maxHealth<b.health||b.maxUnits<0||!symbols.insert(b.symbol).second)
            throw std::runtime_error("Некорректные данные базы");
        for(const auto& x:b.buildings)if(x.level<1||x.buildProgress<0||x.upgradeProgress<0)throw std::runtime_error("Некорректное здание");
        for(const auto& x:b.buildingQueue)if(x.level<1||x.buildProgress<0||x.upgradeProgress<0)throw std::runtime_error("Некорректная очередь строительства");
    }
    std::set<std::pair<int,int>> cells;
    for(const auto& n:m.neutralObjectsData){
        if(n.x<0||n.y<0||n.x>=m.mapData.width||n.y>=m.mapData.height||!cells.insert({n.x,n.y}).second||
           n.usesLeft< -1||n.charges<0)throw std::runtime_error("Некорректный нейтральный объект");
        if(n.type!="Trap"&&n.type!="TreasureChest"&&n.type!="Altar"&&n.type!="EnergySource")
            throw std::runtime_error("Неизвестный тип нейтрального объекта");
        for(int id:n.visitors)if(id<=0)throw std::runtime_error("Некорректный посетитель объекта");
    }
    return m;
}
