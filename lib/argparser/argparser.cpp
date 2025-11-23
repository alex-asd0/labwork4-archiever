#include "argparser.h"

#include "argument_operations.h"
#include "help.h"
#include "parser.h"

#include <cstring>
#include <iostream>
#include <cstdlib>

namespace nargparse {

ArgumentParser::ArgumentParser(const char* name, size_t max_arg_length) 
:max_char_arg_length_(max_arg_length)
{   
    name_ = arg_operations::CopyChar(name);
    args_ = new argument::Argument[1];
    capacity_ = 1;
    size_ = 0;
}

void ArgumentParser::AddFlag(
    const char* short_name, const char* full_name, 
    bool* flag, const char* description, bool default_value) {

    *flag = default_value;
    argument::Argument arg = {
        .type = argument::ArgumentType::kFlag,
        .values_mode = ArgumentValuesMode::kNargsOptional,
        .value_bool = flag,
    };
    Add(
        arg,
        nullptr, short_name, full_name, description
    );
}

void ArgumentParser::AddArgument(
    const char* short_name, const char* full_name,
    int* value, const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const int&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kInt,
        .values_mode = values_mode,
        .value_int = value,
        .validate_int = validate,
    };
    Add(
        arg,
        name, short_name, full_name, description
    );
}

void ArgumentParser::AddArgument(
    const char* short_name, const char* full_name,
    float* value, const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const float&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kFloat,
        .values_mode = values_mode,
        .value_float = value,
        .validate_float = validate,
    };
    Add(
        arg,
        name, short_name, full_name, description
    );
}

void ArgumentParser::AddArgument(
    const char* short_name, const char* full_name,
    char (*value)[], const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const char* const&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kChars,
        .values_mode = values_mode,
        .value_chars = value,
        .validate_char = validate,
    };
    Add(
        arg,
        name, short_name, full_name, description
    );
}

void ArgumentParser::AddArgument(
    int* value, const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const int&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kInt,
        .values_mode = values_mode,
        .value_int = value,
        .validate_int = validate,
    };
    Add(
        arg,
        name, nullptr, nullptr, description
    );
}

void ArgumentParser::AddArgument(
    float* value, const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const float&), const char* description
) {
    argument::Argument arg = {
        .type = argument::ArgumentType::kFloat,
        .values_mode = values_mode,
        .value_float = value,
        .validate_float = validate,
    };
    Add(
        arg,
        name, nullptr, nullptr, description
    );
}

void ArgumentParser::AddArgument(
    char (*value)[], const char* name, ArgumentValuesMode values_mode, 
    bool (*validate)(const char* const&), const char* description
) {
    argument::Argument arg = {
        .type=argument::ArgumentType::kChars,
        .values_mode=values_mode,
        .value_chars = value,
        .validate_char = validate,
    };
    Add(
        arg,
        name, nullptr, nullptr, description
    );
}
void ArgumentParser::AllocateMemory() {
    if (size_ < capacity_) {
        return;
    }

    argument::Argument* args = args_;

    capacity_ *= 2;
    argument::Argument* new_args = new argument::Argument[capacity_];

    for (int i = 0; i < size_; ++i) {
        new_args[i] = args[i];
    }
    delete[] args;
    args_ = new_args;
}

const argument::Argument* ArgumentParser::GetArgs() const {
    return args_;
}

int ArgumentParser::GetSize() const {
    return size_;
}

int ArgumentParser::GetMaxArgLength() const{
    return max_char_arg_length_;
}


void ArgumentParser::Add(argument::Argument& arg,
    const char* name, const char* short_name, 
    const char* full_name, const char* description
) {
    namespace ao = arg_operations;
    arg.name = ao::CopyChar(name);
    arg.short_name = ao::CopyChar(short_name);
    arg.full_name = ao::CopyChar(full_name);
    arg.description = ao::CopyChar(description);

    if (!ao::IsNamed(arg)) {
        throw ao::kUnnamedArgumentError;
    }

    if (!ao::IsUnique(*this, arg)) {
        throw ao::kUnuniqueArgumentNameError;
    }
    AllocateMemory();

    args_[size_++] = arg;
    if (args_[size_ - 1].type == argument::ArgumentType::kInt) {
        args_[size_ - 1].values.ints = new int[1];
    }
    else if (args_[size_ - 1].type == argument::ArgumentType::kFloat) {
        args_[size_ - 1].values.floats = new float[1];
    }
    else if (args_[size_ - 1].type == argument::ArgumentType::kChars) {
        args_[size_ - 1].values.chars = new char*[1];
        args_[size_ - 1].values.chars[0] = 
        new char[max_char_arg_length_];
    }
}

void ArgumentParser::AddHelp(char* help) {
    if (help) {
        std::strcpy(help_, help);
        return;
    }
    help::Generate(*this);
}

void ArgumentParser::PrintHelp() const {
    std::cout << help_;
}

const char* ArgumentParser::GetHelp() const {
    return help_;
}

void ArgumentParser::ChangeHelp(int iter, const char* info) {
    std::strcpy(&help_[iter], info);
}

bool ArgumentParser::Parse(int argc, char** argv) {
    const char* new_argv[argc];
    for (int i = 0; i < argc; ++i) {
        new_argv[i] = argv[i];
    }
    return Parse(argc, new_argv);
}

bool ArgumentParser::Parse(int argc, const char** argv) {
    if (argc == 2 && (std::strcmp(argv[1], "--help") == 0)) {
        PrintHelp();
        return true;
    }

    int pos_arg_index = -1;
    for (int i = 1; i < argc; ++i) {
        int index = parsing::FindArgByName(*this, argv[i]);

        if (check_types::IsEqualSignSyntax(argv[i])) {
            index = parsing::FindArgByNameEqualSyntax(*this, argv[i]);
            argv[i] = &(argv[i][parsing::FindEqualInArgv(argv[i]) + 1]);
            i--;
        } 
        else if (index == -1) {
            pos_arg_index = parsing::FindNextPositionalArg(*this, pos_arg_index);
            if (pos_arg_index == -1) {
                // no more positional args
                return false;
            }
            index = pos_arg_index;
            i--;
        }

        argument::Argument& arg = args_[index];
        if (arg.type == argument::ArgumentType::kFlag) {
            *arg.value_bool = true;
            continue;
        }
        bool code = true;
        while (i + 1 < argc && parsing::ReadValueToArg(*this, arg, argv[i + 1], code)) {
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
    
    for (int i = 0; i < size_; ++i) {
        if (arg_operations::status::IsMissed(args_[i])) {
            return false;
        }
    }

    return true;
}


int ArgumentParser::GetRepeatedCount(const char* name) {
    int arg_index = arg_operations::values::GetArgIndexByName(*this, name);
    if (arg_index == -1) {
        return -1;
    }
    const argument::Argument& arg = args_[arg_index];
    if (!arg_operations::status::IsManyValues(arg)) {
        return -1;
    }
    return arg.values.size;
}

bool ArgumentParser::GetRepeated(
    const char* name, int index, void* value
) {
    int arg_index = arg_operations::values::GetRepeatedArgumentIndex(*this, name, index);
    if (arg_index == -1) {
        return false;
    }
    argument::Argument& arg = args_[arg_index];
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
        std::strcpy(static_cast<char*>(value), arg.values.chars[index]);
    }
    return true;
}


ArgumentParser::~ArgumentParser() {
    delete[] name_;
    for (int i = 0; i < size_; ++i) {
        arg_operations::Free(args_[i]);
    }
    delete[] args_;
}
} // namespace nargparse
