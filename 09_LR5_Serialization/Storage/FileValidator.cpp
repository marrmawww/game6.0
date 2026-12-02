#include "FileValidator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
const char* FileValidator::signature() { return "GAME_SAVE_V1"; }
unsigned int FileValidator::crc32(const std::string& s) {
    unsigned int crc = 0xFFFFFFFFu;
    for (size_t i=0;i<s.size();++i) {
        crc ^= static_cast<unsigned char>(s[i]);
        for (int j=0;j<8;++j) crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
    }
    return crc ^ 0xFFFFFFFFu;
}
bool FileValidator::validateSignature(std::istream& in) {
    std::string s; return static_cast<bool>(std::getline(in,s)) && s == signature();
}
bool FileValidator::validateVersion(std::istream& in, int expected) {
    int v=0; std::string line;
    if (!std::getline(in,line)) return false;
    std::istringstream ss(line); char extra;
    return (ss >> v) && !(ss >> extra) && v == expected;
}
bool FileValidator::validateChecksum(std::istream& in) {
    std::string sum, body, line;
    if (!std::getline(in,sum)) return false;
    std::ostringstream data;
    while (std::getline(in,line)) { data << line; if (!in.eof()) data << '\n'; }
    std::istringstream ss(sum); unsigned int expected=0; char extra;
    ss >> std::hex >> expected;
    if (!ss || (ss >> extra)) return false;
    return expected == crc32(data.str());
}
bool FileValidator::validate(const std::string& filename, std::string* error) {
    std::ifstream in(filename.c_str(), std::ios::binary);
    if (!in) { if(error)*error="Не удалось открыть файл"; return false; }
    if (!validateSignature(in)) { if(error)*error="Неверная сигнатура"; return false; }
    if (!validateVersion(in)) { if(error)*error="Неподдерживаемая версия"; return false; }
    if (!validateChecksum(in)) { if(error)*error="Контрольная сумма не совпадает"; return false; }
    return true;
}