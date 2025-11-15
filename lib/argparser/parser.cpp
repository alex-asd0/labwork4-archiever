#include "parser.h"

#include "argparser.h"
#include "argument_operations.h"

#include <cstring>
#include <cstdlib>

namespace check_types {
int Abs(int n) {
    if (n < 0) {
        return -n;
    }
    return n;
}

bool IsInt(const char* s) {
    for (const char* i = s; *i != '\0'; ++i) {
        if (Abs('9' - *i) > 9 && (*i != '-' || i != s)) {
            return false;
        }
    }
    return true;
}

bool IsFloat(const char* s) {
    bool was_dot = false;
    for (const char* i = s; *i != '\0'; ++i) {
        if (Abs('9' - *i) > 9) {
            if ((was_dot || *i != '.') && (*i != '-' || i != s)) {
                return false;
            }
            was_dot = true;
        }
    }
    return true;
}

bool IsEqualSignSyntax(const char* s) {
    int equals_number = 0;
    for (const char* i = s; *i != '\0'; ++i) {
        if (*i == '=') {
            equals_number++;
        }
    }
    return equals_number == 1;
}

bool IsArgument(const char* s) {
    return s[0] == '-';
}

bool IsString(const char* s, int max_length, nargparse::argument::Argument& arg) {
        if (arg_operations::status::IsManyValues(arg)) {
            return (!IsArgument(s) 
        && std::strlen(s) < max_length);
        }
        return (std::strlen(s) < max_length);
    }
} // namespace check_types

namespace parsing {
int FindArgByName(nargparse::ArgumentParser& parser, const char* const name) {
    for (int i = 0; i < parser.GetSize(); ++i) {
        const nargparse::argument::Argument& arg = parser.GetArgs()[i];
        if (arg.short_name && std::strcmp(arg.short_name, name) == 0
        || arg.full_name && std::strcmp(arg.full_name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int FindNextPositionalArg(nargparse::ArgumentParser& parser, int current_pos_arg) {
    for (int i = current_pos_arg + 1; i < parser.GetSize(); ++i) {
        const nargparse::argument::Argument& arg = parser.GetArgs()[i];
        if (!arg_operations::status::IsManyValues(arg) && arg.written) {
            continue;
        }
        if (!arg.full_name && !arg.short_name) {
            return i;
        }
    }
    return -1;
}

int FindArgByNameEqualSyntax(nargparse::ArgumentParser& parser, const char* s) {
    for (int i = 0; i < parser.GetSize(); ++i) {
        const nargparse::argument::Argument& arg = parser.GetArgs()[i];
        if (arg.full_name 
            && (std::strstr(s, arg.full_name) 
                || std::strstr(s, arg.short_name))) {
            return i;
        }
    }
    return -1;
}

int FindEqualInArgv(const char* s) {
    int i = 0;
    for (const char* j = s; *j != '\0'; ++j) {
        if (*j == '=') {
            return i;
        }
        ++i;
    }
    return -1;
}

bool ReadValueToArg(nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg, const char* char_val, bool& code) {
    namespace argum = nargparse::argument;
    
    if (std::strcmp(char_val, "") == 0) {
        return false;
    }
    if (!arg_operations::status::IsManyValues(arg) && arg.written) {
        code = false;
        return false;
    }
    if (arg.type == argum::ArgumentType::kInt) {
        if (!check_types::IsInt(char_val)) {
            return false;
        }
        int val = atoi(char_val);
        if (arg.validate_int && !arg.validate_int(val)) {
            code = false;
            return false;
        }
        if (arg.values.size == 0) {
            *arg.value_int = val;
        }
        arg_operations::values::Add(parser, arg, &val);
    }
    else if (arg.type == argum::ArgumentType::kFloat) {
        if (!check_types::IsFloat(char_val)) {
            return false;
        }
        float val = atof(char_val);
        if (arg.validate_float && !arg.validate_float(val)) {
            code = false;
            return false;
        }
        if (arg.values.size == 0) {
            *arg.value_float = val;
        }
        arg_operations::values::Add(parser, arg, &val);
    }
    else {
        if (!check_types::IsString(char_val, parser.GetMaxArgLength(), arg)) {
            return false;
        }
        const char* val = char_val;
        if (arg.validate_char && !arg.validate_char(val)) {
            code = false;
            return false;
        }
        
        if (arg.values.size == 0) {
            std::strcpy(*arg.value_chars, val);
        }
        arg_operations::values::Add(parser, arg, val);
    }
    
    if (!arg_operations::status::IsManyValues(arg)) {
        return false;
    }
    return true;
}
} // namespace parsing
