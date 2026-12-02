#include "GameSaver.h"
#include "GameLoader.h"
#include "JsonValue.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

static GameMemento fixture() {
    GameMemento m;
    m.mapData.width = 2;
    m.mapData.height = 1;
    m.mapData.terrainRows.push_back("..");
    m.gameProgressData.turnNumber = 7;
    m.gameProgressData.currentResearch = "engineering";
    UnitData u;
    u.id = 1; u.type = 0; u.health = 80; u.maxHealth = 100;
    u.attack = 12; u.armor = 3; u.x = 5; u.y = 5;
    u.actionPoints = 2; u.movePoints = 2.0; u.ownerSymbol = 'B';
    u.order = "idle"; u.state = "alive";
    m.unitsData.push_back(u);
    return m;
}

int main() {
    const std::string file = "lr5_scenario.sav";
    GameSaver saver;
    GameLoader loader;

    // Scenario 1: save the current state and verify a JSON document is written.
    GameMemento original = fixture();
    saver.save(original, file);
    assert(!original.checksum.empty());
    {
        std::ifstream in(file.c_str(), std::ios::binary);
        std::string signature, version, checksum, json;
        std::getline(in, signature); std::getline(in, version);
        std::getline(in, checksum);
        std::getline(in, json);
        JsonValue document = JsonValue::parse(json);
        assert(document.at("format").asString() == "GameMemento");
        assert(document.at("mapData").type == JsonValue::Object);
        assert(document.at("unitsData").type == JsonValue::Array);
        assert(document.at("unitsData").arrayValue.size() == 1);
        assert(document.at("gameProgressData").type == JsonValue::Object);
        assert(document.objectValue.find("payload") == document.objectValue.end());
    }

    // Scenario 2: load the saved state and verify positions and characteristics.
    GameMemento loaded = loader.load(file);
    assert(loaded.unitsData.size() == 1);
    assert(loaded.unitsData[0].x == 5 && loaded.unitsData[0].y == 5);
    assert(loaded.unitsData[0].health == 80 && loaded.unitsData[0].attack == 12);
    assert(loaded.gameProgressData.turnNumber == 7);
    assert(!loaded.checksum.empty());

    // Scenario 3: corrupt one byte; validation must reject the save.
    {
        std::fstream io(file.c_str(), std::ios::in | std::ios::out | std::ios::binary);
        io.seekg(0, std::ios::end);
        const auto size = io.tellg();
        assert(size > 0);
        io.seekg(size - std::streamoff(2));
        char c = 0; io.read(&c, 1);
        io.seekp(size - std::streamoff(2));
        c = (c == 'x') ? 'y' : 'x';
        io.write(&c, 1);
    }
    bool rejected = false;
    try { (void)loader.load(file); } catch (const std::exception&) { rejected = true; }
    assert(rejected);

    // Scenario 4: save during a session, continue changing in-memory state,
    // then load the snapshot and verify the earlier state is recovered.
    GameMemento midSession = fixture();
    midSession.gameProgressData.turnNumber = 12;
    midSession.unitsData[0].x = 10;
    midSession.unitsData[0].y = 10;
    saver.save(midSession, file);
    midSession.gameProgressData.turnNumber = 13;
    midSession.unitsData[0].health = 1;
    GameMemento resumed = loader.load(file);
    assert(resumed.gameProgressData.turnNumber == 12);
    assert(resumed.unitsData[0].x == 10 && resumed.unitsData[0].y == 10);
    assert(resumed.unitsData[0].health == 80);

    std::remove(file.c_str());
    std::cout << "All four LR5 serialization scenarios passed\n";
    return 0;
}
