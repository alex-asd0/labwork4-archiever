#include <string>

namespace hamming {

class Archieve {
private:
    std::string name_;

    int code_length_ = 0;

public:
    explicit Archieve(const std::string& name) 
    : name_(name)
    {
        CheckType();
    }
    void CheckType() {
        
    }
};

}