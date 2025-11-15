#include "help.h"

#include "argparser.h"

#include <cstring>

namespace help {
void AddInfo(const char* info, nargparse::ArgumentParser& parser, int& iter) {
    if (iter + std::strlen(info) >= nargparse::kMaxHelpSize) {
        return;
    }
    parser.ChangeHelp(iter, info);
    iter += std::strlen(info);
    if (info == kLineDelimeter) {
        return;
    }
    parser.ChangeHelp(iter, kDataDelimeter);
    iter += std::strlen(kDataDelimeter);
}

void AddTypeInfo(
    const nargparse::argument::Argument& arg,
    nargparse::ArgumentParser& parser, int& iter
) {
    namespace argum = nargparse::argument;
    switch (arg.type){
        case argum::ArgumentType::kChars:
            AddInfo(kCharTypeName, parser, iter);
            break;
        case argum::ArgumentType::kFlag:
            AddInfo(kFlagTypeName, parser, iter);
            break;
        case argum::ArgumentType::kFloat:
            AddInfo(kFloatTypeName, parser, iter);
            break;
        case argum::ArgumentType::kInt:
            AddInfo(kIntTypeName, parser, iter);
            break;
    }
}

void AddValuesModeInfo(
    const nargparse::argument::Argument& arg,
    nargparse::ArgumentParser& parser, int& iter
) {
    switch (arg.values_mode) {
        case nargparse::ArgumentValuesMode::kNargsOneOrMore:
            AddInfo(kOneOrMoreName, parser, iter);
            break;
        case nargparse::ArgumentValuesMode::kNargsOptional:
            AddInfo(kOptionalName, parser, iter);
            break;
        case nargparse::ArgumentValuesMode::kNargsRequired:
            AddInfo(kRequiredName, parser, iter);
            break;
        case nargparse::ArgumentValuesMode::kNargsZeroOrMore:
            AddInfo(kZeroOrMoreName, parser, iter);
            break;
    }
}

void AddNameInfo(
    const nargparse::argument::Argument& arg,
    nargparse::ArgumentParser& parser, int& iter
) {
    if (arg.short_name) {
        AddInfo(arg.short_name, parser, iter);
    }
    if (arg.full_name) {
        AddInfo(arg.full_name, parser, iter);
    } 
    if (arg.name) {
        AddInfo(arg.name, parser, iter);
    }
    if (arg.description) {
        AddInfo(arg.description, parser, iter);
    }
}

void Generate(nargparse::ArgumentParser& parser) {
    int help_iter = 0;
    for (int i = 0; i < parser.GetSize(); ++i) {
        const nargparse::argument::Argument& arg = parser.GetArgs()[i];
        AddNameInfo(arg, parser, help_iter);
        AddTypeInfo(arg, parser, help_iter);
        AddValuesModeInfo(arg, parser, help_iter);

        AddInfo(kLineDelimeter, parser, help_iter);
    }
}
} // namespace help