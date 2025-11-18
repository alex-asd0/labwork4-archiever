#pragma once

#include <cinttypes>
#include <cstddef>

namespace nargparse{
const size_t kBaseMaxCharArgLength = 120;
const size_t kMaxHelpSize = 500;

enum ArgumentValuesMode{
    kNargsZeroOrMore,
    kNargsOneOrMore,
    kNargsRequired,
    kNargsOptional
};

namespace argument {
struct MultipleArgumentValues{
    int capacity = 1;
    int size = 0;
    int* ints;
    float* floats;
    char** chars;
};

enum class ArgumentType {
    kFlag = 0,
    kInt,
    kFloat,
    kChars,
};
struct Argument{
    ArgumentType type;
    ArgumentValuesMode values_mode = ArgumentValuesMode::kNargsRequired;

    bool written = false;

    char* name = nullptr; // unique name
    char* short_name = nullptr; // command names
    char* full_name = nullptr;
    char* description = nullptr;

    bool* value_bool = nullptr;
    int* value_int = nullptr;
    float* value_float = nullptr;
    char (*value_chars)[] = nullptr;
    MultipleArgumentValues values;
    
    bool (*validate_int)(const int&) = nullptr;
    bool (*validate_float)(const float&) = nullptr;
    bool (*validate_char)(const char* const&) = nullptr;
};
} // namespace argument

class ArgumentParser {
private:
    char* name_;
    
    argument::Argument* args_;
    int capacity_ = 1;
    int size_ = 0;
    
    size_t max_char_arg_length_;
    char help_[kMaxHelpSize];

    void AllocateMemory();

    void Add(
    argument::Argument& arg,
    const char* name, const char* short_name, 
    const char* full_name, const char* description
    );

public:
    ArgumentParser(const char* name, size_t max_arg_length=kBaseMaxCharArgLength);

    ArgumentParser(const ArgumentParser& other) = delete;

    ~ArgumentParser();

    const argument::Argument* GetArgs() const;

    int GetSize() const;

    int GetMaxArgLength() const;

    void AddFlag(
        const char* short_name, const char* full_name, bool* flag,
    const char* description=nullptr, bool default_value=false
    );

    void AddArgument(
    const char* short_name, const char* full_name,
    int* value, const char* name=nullptr, 
    ArgumentValuesMode values_mode=kNargsRequired, 
    bool (*validate)(const int&)=nullptr, const char* description=nullptr
    );

    void AddArgument(
        const char* short_name, const char* full_name,
        float* value, const char* name=nullptr, 
        ArgumentValuesMode values_mode=kNargsRequired,
        bool (*validate)(const float&)=nullptr, const char* description=nullptr
    );

    void AddArgument(
        const char* short_name, const char* full_name,
        char (*value)[], const char* name=nullptr, 
        ArgumentValuesMode values_mode=kNargsRequired,
        bool (*validate)(const char* const&)=nullptr, const char* description=nullptr
    );


    void AddArgument(
        int* value, const char* name,
        ArgumentValuesMode values_mode=kNargsRequired, 
        bool (*validate)(const int&)=nullptr, const char* description=nullptr
    );

        void AddArgument(
        float* value, const char* name,
        ArgumentValuesMode values_mode=kNargsRequired, 
        bool (*validate)(const float&)=nullptr, const char* description=nullptr
    );

    void AddArgument(
        char (*value)[], const char* name,
        ArgumentValuesMode values_mode=kNargsRequired, 
        bool (*validate)(const char* const&)=nullptr, const char* description=nullptr
    );


    void AddHelp(char* help=nullptr);

    void PrintHelp() const;

    const char* GetHelp() const;

    void ChangeHelp(int iter, const char* info);

    bool Parse(int argc, const char** argv);

    bool Parse(int argc, char** argv);

    int GetRepeatedCount(const char* name);

    bool GetRepeated(const char* name, int index, void* value);
};
} // namespace nargparse
