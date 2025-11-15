#pragma once

#include "argparser.h"

namespace check_types {
int Abs(int n);

bool IsInt(const char* s);

bool IsFloat(const char* s);

bool IsEqualSignSyntax(const char* s);

bool IsArgument(const char* s);

bool IsString(const char* s, int max_length, nargparse::argument::Argument& arg);
} // namespace check_types

namespace parsing {
int FindArgByName(nargparse::ArgumentParser& parser, const char* const name);

int FindNextPositionalArg(nargparse::ArgumentParser& parser, int current_pos_arg);

int FindArgByNameEqualSyntax(nargparse::ArgumentParser& parser, const char* s);

int FindEqualInArgv(const char* s);

bool ReadValueToArg(nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg, const char* char_val, bool& code);
} // namespace parsing
