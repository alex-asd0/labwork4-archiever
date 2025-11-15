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

struct ArgumentParser {
    char* name;
    
    argument::Argument* args;
    int capacity = 1;
    int size = 0;
    
    size_t max_char_arg_length;
    char help[kMaxHelpSize];
};

ArgumentParser CreateParser(
    const char* name, size_t max_char_arg_length=kBaseMaxCharArgLength
);

void AddFlag(
    ArgumentParser& parser, const char* short_name, 
    const char* full_name, bool* flag, const char* description=nullptr, 
    bool default_value=false
);

void AddArgument(
    ArgumentParser& parser, const char* short_name, const char* full_name,
    int* value, const char* name=nullptr, ArgumentValuesMode values_mode=kNargsRequired, 
    bool (*validate)(const int&)=nullptr, const char* description=nullptr
);

void AddArgument(
    ArgumentParser& parser, const char* short_name, const char* full_name,
    float* value, const char* name=nullptr, ArgumentValuesMode values_mode=kNargsRequired,
    bool (*validate)(const float&)=nullptr, const char* description=nullptr
);

void AddArgument(
    ArgumentParser& parser, const char* short_name, const char* full_name,
    char (*value)[], const char* name=nullptr, ArgumentValuesMode values_mode=kNargsRequired,
    bool (*validate)(const char* const&)=nullptr, const char* description=nullptr
);


void AddArgument(
    ArgumentParser& parser, int* value, const char* name,
    ArgumentValuesMode values_mode=kNargsRequired, 
    bool (*validate)(const int&)=nullptr, const char* description=nullptr
);

    void AddArgument(
    ArgumentParser& parser, float* value, const char* name,
    ArgumentValuesMode values_mode=kNargsRequired, 
    bool (*validate)(const float&)=nullptr, const char* description=nullptr
);

void AddArgument(
    ArgumentParser& parser, char (*value)[], const char* name,
    ArgumentValuesMode values_mode=kNargsRequired, 
    bool (*validate)(const char* const&)=nullptr, const char* description=nullptr
);

void AddHelp(ArgumentParser& parser, char* help=nullptr);

void PrintHelp(ArgumentParser& parser);

bool Parse(ArgumentParser& parser, int argc, const char** argv);

bool Parse(ArgumentParser& parser, int argc, char** argv);

int GetRepeatedCount(ArgumentParser& parser, const char* name);

bool GetRepeated(ArgumentParser& parser, const char* name, int index, void* value);

void FreeParser(ArgumentParser& parser);
} // namespace nargparse
