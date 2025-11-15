#pragma once

#include <string>
#include <fstream>

namespace hamming {

class Archieve {
private:
    std::string name_;
    std::ifstream file_;
    int code_length_ = 0;

public:
    explicit Archieve(const std::string& name);

    void FindCode(); 
};

}