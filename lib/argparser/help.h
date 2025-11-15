#pragma once

#include "argparser.h"

namespace help {
    constexpr const char* kCharTypeName = "word";
    constexpr const char* kIntTypeName = "int";
    constexpr const char* kFloatTypeName = "float";
    constexpr const char* kFlagTypeName = "flag";

    constexpr const char* kDataDelimeter = " ";
    constexpr const char* kLineDelimeter = "\n";

    constexpr const char* kOneOrMoreName = "required many values argument";
    constexpr const char* kRequiredName = "one required argument";
    constexpr const char* kOptionalName =  "optional argument";
    constexpr const char* kZeroOrMoreName = "optional many values argument";

    void AddInfo(const char* info, char* help, int& iter);

    void AddTypeInfo(nargparse::argument::Argument& arg, char* help, int& iter);

    void AddValuesModeInfo(nargparse::argument::Argument& arg, char* help, int& iter);

    void AddNameInfo(nargparse::argument::Argument& arg, char* help, int& iter);

    void Generate(nargparse::ArgumentParser& parser);
} // namespace help
