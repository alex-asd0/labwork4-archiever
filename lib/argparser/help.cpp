#include "help.h"

#include "argparser.h"

#include <cstring>

namespace help {
void AddInfo(const char* info, char* help, int& iter) {
    if (iter + std::strlen(info) >= nargparse::kMaxHelpSize) {
        return;
    }
    std::strcpy(&help[iter], info);
    iter += std::strlen(info);
    if (info == kLineDelimeter) {
        return;
    }
    std::strcpy(&help[iter], kDataDelimeter);
    iter += std::strlen(kDataDelimeter);
}

void AddTypeInfo(nargparse::argument::Argument& arg, char* help, int& iter) {
    namespace argum = nargparse::argument;
    switch (arg.type){
        case argum::ArgumentType::kChars:
            AddInfo(kCharTypeName, help, iter);
            break;
        case argum::ArgumentType::kFlag:
            AddInfo(kFlagTypeName, help, iter);
            break;
        case argum::ArgumentType::kFloat:
            AddInfo(kFloatTypeName, help, iter);
            break;
        case argum::ArgumentType::kInt:
            AddInfo(kIntTypeName, help, iter);
            break;
    }
}

void AddValuesModeInfo(nargparse::argument::Argument& arg, char* help, int& iter) {
    switch (arg.values_mode) {
        case nargparse::ArgumentValuesMode::kNargsOneOrMore:
            AddInfo(kOneOrMoreName, help, iter);
            break;
        case nargparse::ArgumentValuesMode::kNargsOptional:
            AddInfo(kOptionalName, help, iter);
            break;
        case nargparse::ArgumentValuesMode::kNargsRequired:
            AddInfo(kRequiredName, help, iter);
            break;
        case nargparse::ArgumentValuesMode::kNargsZeroOrMore:
            AddInfo(kZeroOrMoreName, help, iter);
            break;
    }
}

void AddNameInfo(nargparse::argument::Argument& arg, char* help, int& iter) {
    if (arg.short_name) {
        AddInfo(arg.short_name, help, iter);
    }
    if (arg.full_name) {
        AddInfo(arg.full_name, help, iter);
    } 
    if (arg.name) {
        AddInfo(arg.name, help, iter);
    }
    if (arg.description) {
        AddInfo(arg.description, help, iter);
    }
}

void Generate(nargparse::ArgumentParser& parser) {
    int help_iter = 0;
    for (int i = 0; i < parser.size; ++i) {
        nargparse::argument::Argument& arg = parser.args[i];
        AddNameInfo(arg, parser.help, help_iter);
        AddTypeInfo(arg, parser.help, help_iter);
        AddValuesModeInfo(arg, parser.help, help_iter);

        AddInfo(kLineDelimeter, parser.help, help_iter);
    }
}
} // namespace help