#pragma once
#include <string>
#include <istream>
class FileValidator {
public:
    static const char* signature();
    static unsigned int crc32(const std::string& bytes);
    static bool validate(const std::string& filename, std::string* error = 0);
    static bool validateSignature(std::istream& in);
    static bool validateVersion(std::istream& in, int expected = 1);
    static bool validateChecksum(std::istream& in);
};