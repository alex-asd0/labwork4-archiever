#include "argparser.h"

#include "argument_operations.h"
#include "help.h"
#include "parser.h"

#include <cstring>
#include <iostream>
#include <cstdlib>

namespace nargparse {

ArgumentParser CreateParser(const char* name, size_t max_arg_length) {
    ArgumentParser parser = {
        .name = arg_operations::CopyChar(name),
        .args = new argument::Argument[1],
        .capacity = 1,
        .size = 0,
        .max_char_arg_length = max_arg_length,
    };

    return parser;
}

void AddFlag(
    ArgumentParser& parser, 
    const char* short_name, const char* full_name, 
    bool* flag, const char* description, bool default_value) {

    *flag = default_value;
    argument::Argument arg = {
        .type = argument::ArgumentType::kFlag,
        .values_mode = ArgumentValuesMode::kNargsOptional,
        .value_bool = flag,
    };
    arg_operations::Add(
        parser,
        arg,
        nullptr, short_name, full_name, description
    );
}

void AddArgument(
    ArgumentParser& parser, const char* short_name, const char* full_name,
    int* value, const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const int&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kInt,
        .values_mode = values_mode,
        .value_int = value,
        .validate_int = validate,
    };
    arg_operations::Add(
        parser,
        arg,
        name, short_name, full_name, description
    );
}

void AddArgument(
    ArgumentParser& parser, const char* short_name, const char* full_name,
    float* value, const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const float&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kFloat,
        .values_mode = values_mode,
        .value_float = value,
        .validate_float = validate,
    };
    arg_operations::Add(
        parser,
        arg,
        name, short_name, full_name, description
    );
}

void AddArgument(
    ArgumentParser& parser, const char* short_name, const char* full_name,
    char (*value)[], const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const char* const&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kChars,
        .values_mode = values_mode,
        .value_chars = value,
        .validate_char = validate,
    };
    arg_operations::Add(
        parser,
        arg,
        name, short_name, full_name, description
    );
}

void AddArgument(
    ArgumentParser& parser, int* value, 
    const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const int&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kInt,
        .values_mode = values_mode,
        .value_int = value,
        .validate_int = validate,
    };
    arg_operations::Add(
        parser,
        arg,
        name, nullptr, nullptr, description
    );
}

void AddArgument(
    ArgumentParser& parser, float* value, 
    const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const float&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kFloat,
        .values_mode = values_mode,
        .value_float = value,
        .validate_float = validate,
    };
    arg_operations::Add(
        parser,
        arg,
        name, nullptr, nullptr, description
    );
}

void AddArgument(
    ArgumentParser& parser, char (*value)[], 
    const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const char* const&), const char* description
) {
    argument::Argument arg = {
        .type=argument::ArgumentType::kChars,
        .values_mode=values_mode,
        .value_chars = value,
        .validate_char = validate,
    };
    arg_operations::Add(
        parser,
        arg,
        name, nullptr, nullptr, description
    );
}


void AddHelp(ArgumentParser& parser, char* help) {
    if (help) {
        std::strcpy(parser.help, help);
        return;
    }
    help::Generate(parser);
}

void PrintHelp(ArgumentParser& parser) {
    std::cout << parser.help;
}


bool Parse(ArgumentParser& parser, int argc, char** argv) {
    const char* new_argv[argc];
    for (int i = 0; i < argc; ++i) {
        new_argv[i] = argv[i];
    }
    return Parse(parser, argc, new_argv);
}

bool Parse(ArgumentParser& parser, int argc, const char** argv) {
    if (argc == 2 && (std::strcmp(argv[1], "--help") == 0)) {
        PrintHelp(parser);
        return true;
    }

    int pos_arg_index = -1;
    for (int i = 1; i < argc; ++i) {
        int index = parsing::FindArgByName(parser, argv[i]);

        if (check_types::IsEqualSignSyntax(argv[i])) {
            index = parsing::FindArgByNameEqualSyntax(parser, argv[i]);
            argv[i] = &(argv[i][parsing::FindEqualInArgv(argv[i]) + 1]);
            i--;
        } 
        else if (index == -1) {
            pos_arg_index = parsing::FindNextPositionalArg(parser, pos_arg_index);
            if (pos_arg_index == -1) {
                // no more positional args
                return false;
            }
            index = pos_arg_index;
            i--;
        }

        argument::Argument& arg = parser.args[index];
        if (arg.type == argument::ArgumentType::kFlag) {
            *arg.value_bool = true;
            continue;
        }
        bool code = true;
        while (i + 1 < argc && parsing::ReadValueToArg(parser, arg, argv[i + 1], code)) {
            i++;
        }
        if (!code || !arg.written) {
            return false;
        }
                    
        if (!arg_operations::status::IsManyValues(arg)) {
            i++;
            if (i >= argc) {
                return false;
            }
        }
    }
    
    for (int i = 0; i < parser.size; ++i) {
        if (arg_operations::status::IsMissed(parser.args[i])) {
            return false;
        }
    }

    return true;
}


int GetRepeatedCount(ArgumentParser& parser, const char* name) {
    int arg_index = arg_operations::values::GetArgIndexByName(parser, name);
    if (arg_index == -1) {
        return -1;
    }
    argument::Argument& arg = parser.args[arg_index];
    if (!arg_operations::status::IsManyValues(arg)) {
        return -1;
    }
    return arg.values.size;
}

bool GetRepeated(
    ArgumentParser& parser, const char* name, int index, void* value
) {
    int arg_index = arg_operations::values::GetRepeatedArgumentIndex(parser, name, index);
    if (arg_index == -1) {
        return false;
    }
    argument::Argument& arg = parser.args[arg_index];
    if (!arg_operations::status::IsManyValues(arg)) {
        return false;
    }
    if (index >= arg.values.size) {
        return false;
    }
    if (arg.type == argument::ArgumentType::kInt) {
        *static_cast<int*>(value) = arg.values.ints[index];
    }
    if (arg.type == argument::ArgumentType::kFloat) {        
        *static_cast<float*>(value) = arg.values.floats[index];
    }
    if (arg.type == argument::ArgumentType::kChars) {   
        *static_cast<const char**>(value) = arg.values.chars[index];
    }
    return true;
}


void FreeParser(ArgumentParser& parser) {
    delete[] parser.name;
    for (int i = 0; i < parser.size; ++i) {
        arg_operations::Free(parser.args[i]);
    }
    delete[] parser.args;
}
} // namespace nargparse
