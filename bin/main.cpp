#include <cstring>
#include <filesystem>
#include <iostream>

#include "../lib/argparser/argparser.h"
#include "../lib/hamming/hamming.h"


const std::string extension = ".haf";

bool CheckFileExtension(const char* const& file) {
	int len = std::strlen(file);
	if (len <= extension.size()) {
		return false;
	}

	for (int i = len - 4; i < len; ++i) {
		if (extension[i] != file[i]) {
			return false;
		}
	}

	if (!std::filesystem::exists(file)) {
		return false;
	}
	return true;
}

int main(int argc, char* argv[]) {
	nargparse::ArgumentParser parser = nargparse::CreateParser("parser", 500);
	bool create = 0;
	bool list = 0;
	bool extract = 0;
	bool append = 0;
	bool deleting = 0;
	bool concatenate = 0;
	char archieve[253];
	char file[253];

	nargparse::AddFlag(parser, "-c", "--create", &create);
	nargparse::AddArgument(parser, "-f", "--file", &archieve, "file", 
		nargparse::kNargsRequired, &CheckFileExtension);
	nargparse::AddFlag(parser, "-l", "--list", &list);
	nargparse::AddFlag(parser, "-x", "--extract", &extract);
	nargparse::AddFlag(parser, "-a", "--apend", &append);
	nargparse::AddFlag(parser, "-d", "--delete", &deleting);
	nargparse::AddFlag(parser, "-A", "--concatenate", &concatenate);

	nargparse::AddArgument(parser, &file, "files", nargparse::kNargsZeroOrMore);

	if (!nargparse::Parse(parser, argc, argv)) {
		std::cerr << "incorrect parameters\n";
		return 1;
	}
	
	if (!nargparse::GetRepeatedCount(parser, "files")) {
		if (create || append || deleting) {
			return 1;
		}
	}
	if (concatenate && nargparse::GetRepeatedCount(parser, "files") < 2) {
		return 1;
	}
	return 0;
}
