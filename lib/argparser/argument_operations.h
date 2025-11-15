#pragma once

#include "argparser.h"

namespace arg_operations {
constexpr const char kUnnamedArgumentError[] = "no name for argument";
constexpr const char kUnuniqueArgumentNameError[] = "not unique name for argument\n";

char* CopyChar(const char* name);

bool IsNamed(const nargparse::argument::Argument& arg);

bool IsUnique(const nargparse::ArgumentParser& parser,
const nargparse::argument::Argument& arg);

void Free(nargparse::argument::Argument& arg);

namespace status{
bool IsRequired(const nargparse::argument::Argument& arg);

bool IsMissed(const nargparse::argument::Argument& arg);

bool IsManyValues(const nargparse::argument::Argument& arg);
} // namespace status


namespace values {
void Free(nargparse::argument::Argument& arg);

void AllocateMemory(const nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg, void* values
);

void Add(const nargparse::ArgumentParser& parser,
    nargparse::argument::Argument& arg, const void* value);

int GetArgIndexByName(const nargparse::ArgumentParser& parser, const char* name);

int GetRepeatedArgumentIndex(
    const nargparse::ArgumentParser& parser, const char* name, int index
);
} // namespace values
} // namespace arg_operations