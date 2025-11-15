#include "argument_operations.h"

#include "argparser.h"

#include <cstring>

namespace arg_operations {
constexpr const char kUnnamedArgumentError[] = "no name for argument";
constexpr const char kUnuniqueArgumentNameError[] = "not unique name for argument\n";

void AllocateMemory(nargparse::ArgumentParser& parser) {
    if (parser.size < parser.capacity) {
        return;
    }

    namespace argum = nargparse::argument;
    argum::Argument* args = parser.args;

    parser.capacity *= 2;
    argum::Argument* new_args = new argum::Argument[parser.capacity];

    for (int i = 0; i < parser.size; ++i) {
        new_args[i] = args[i];
    }
    delete[] args;
    parser.args = new_args;
}

char* CopyChar(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }
    char* copied = new char[std::strlen(name) + 1];
    std::strcpy(copied, name);
    return copied;
}

bool IsUnique(const nargparse::ArgumentParser& parser,
const nargparse::argument::Argument& arg) {
    for (int i = 0; i < parser.size; ++i) {
        nargparse::argument::Argument& arg2 = parser.args[i];
        if (arg.name && arg2.name && std::strcmp(arg.name, arg2.name) == 0

        || arg.short_name && arg2.short_name 
        && std::strcmp(arg.short_name, arg2.short_name) == 0

        || arg.full_name && arg2.full_name 
        && std::strcmp(arg.full_name, arg2.full_name) == 0) {
            return false;
        }
    }
    return true;
}

bool IsNamed(const nargparse::argument::Argument& arg) {
    return arg.name || arg.short_name || arg.full_name;
}

void Add(
    nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg,
    const char* name, const char* short_name, 
    const char* full_name, const char* description
) {
    arg.name = CopyChar(name);
    arg.short_name = CopyChar(short_name);
    arg.full_name = CopyChar(full_name);
    arg.description = CopyChar(description);

    if (!IsNamed(arg)) {
        throw kUnnamedArgumentError;
    }

    if (!IsUnique(parser, arg)) {
        throw kUnuniqueArgumentNameError;
    }
    arg_operations::AllocateMemory(parser);


    parser.args[parser.size++] = arg;
    namespace argum = nargparse::argument;
    if (parser.args[parser.size - 1].type == argum::ArgumentType::kInt) {
        parser.args[parser.size - 1].values.ints = new int[1];
    }
    else if (parser.args[parser.size - 1].type == argum::ArgumentType::kFloat) {
        parser.args[parser.size - 1].values.floats = new float[1];
    }
    else if (parser.args[parser.size - 1].type == argum::ArgumentType::kChars) {
        parser.args[parser.size - 1].values.chars = new char*[1];
        parser.args[parser.size - 1].values.chars[0] = 
        new char[parser.max_char_arg_length];
    }
}

void Free(nargparse::argument::Argument& arg) {
    delete[] arg.name;

    delete[] arg.short_name;

    delete[] arg.full_name;

    delete[] arg.description;

    values::Free(arg);
}

namespace status{
bool IsRequired(nargparse::argument::Argument& arg) {
    return (arg.values_mode == nargparse::ArgumentValuesMode::kNargsOneOrMore
    || arg.values_mode == nargparse::ArgumentValuesMode::kNargsRequired);
}

bool IsMissed(nargparse::argument::Argument& arg) {
    return (IsRequired(arg) && !arg.written);
}

bool IsManyValues(nargparse::argument::Argument& arg) {
    if (arg.values_mode == nargparse::ArgumentValuesMode::kNargsOneOrMore
    || arg.values_mode == nargparse::ArgumentValuesMode::kNargsZeroOrMore) {
        return true;
    }
    return false;
}
} // namespace status

namespace values {
void Free(nargparse::argument::Argument& arg) {
    namespace argum = nargparse::argument;
    
    if (arg.type == argum::ArgumentType::kInt) {
        delete[] arg.values.ints;
    }
    else if (arg.type == argum::ArgumentType::kFloat) {
        delete[] arg.values.floats;
    }
    else if (arg.type == argum::ArgumentType::kChars) {
        for (int i = 0; i < arg.values.capacity; ++i) {
            delete[] arg.values.chars[i];
        }
        delete[] arg.values.chars;
    }
}

void AllocateMemory(nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg, void* values
) {
    if (arg.values.size < arg.values.capacity) {
        return;
    }
    arg.values.capacity *= 2;
    namespace argum = nargparse::argument;
    
    if (arg.type == argum::ArgumentType::kInt) {
        arg.values.ints = new int[arg.values.capacity];
    } else if (arg.type == argum::ArgumentType::kFloat) {
        arg.values.floats = new float[arg.values.capacity];
    } else {
        arg.values.chars = new char*[arg.values.capacity];
        for (int i = 0; i < arg.values.capacity; ++i) {
            arg.values.chars[i] = new char[parser.max_char_arg_length];
        }
    }

    for (int i = 0; i < arg.values.size; ++i) {
        if (arg.type == argum::ArgumentType::kInt) {
            arg.values.ints[i] = static_cast<int*>(values)[i];
        } else if (arg.type == argum::ArgumentType::kFloat) {
            arg.values.floats[i] = static_cast<float*>(values)[i];
        } else {
            std::strcpy(arg.values.chars[i], static_cast<char**>(values)[i]);
            delete[] static_cast<char**>(values)[i];
        }
    }
    
    if (arg.type == argum::ArgumentType::kInt) {
        delete[] static_cast<int*>(values);
    }
    else if (arg.type == argum::ArgumentType::kFloat) {
        delete[] static_cast<float*>(values);
    }
    else if (arg.type == argum::ArgumentType::kChars) {
        delete[] static_cast<char**>(values);
    }
}

void Add(nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg, const void* value) {
    namespace argum = nargparse::argument;
    if (arg.type == argum::ArgumentType::kInt) {
        values::AllocateMemory(parser, arg, arg.values.ints);
        arg.values.ints[arg.values.size++] = *static_cast<const int*>(value);
    }
    else if (arg.type == argum::ArgumentType::kFloat) {
        values::AllocateMemory(parser, arg, arg.values.floats);
        arg.values.floats[arg.values.size++] = *static_cast<const float*>(value);
    }
    else if (arg.type == argum::ArgumentType::kChars) {
        values::AllocateMemory(parser, arg, arg.values.chars);
        std::strcpy(
            arg.values.chars[arg.values.size++], 
            static_cast<const char*>(value)
        );
    }
    arg.written = true;
}

    
int GetArgIndexByName(nargparse::ArgumentParser& parser, const char* name) {
    for (int i = 0; i < parser.size; ++i) {
        if (parser.args[i].name && std::strcmp(parser.args[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int GetRepeatedArgumentIndex(
    nargparse::ArgumentParser& parser, const char* name, int index
) {
    int arg_index = GetArgIndexByName(parser, name);

    if (arg_index == -1) {
        return -1;
    }
    nargparse::argument::Argument& arg = parser.args[arg_index];
    if (!status::IsManyValues(arg)) {
        return -1;
    }

    if (index >= arg.values.size) {
        return -1;
    }
    return arg_index;
}

} // namespace values
} // namespace arg_operations
