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
		if (extension[i - len + 4] != file[i]) {
			return false;
		}
	}

	return true;
}

int main(int argc, char* argv[]) {
	nargparse::ArgumentParser parser("parser", 500);
	
	bool create = 0;
	bool list = 0;
	bool extract = 0;
	bool append = 0;
	bool deleting = 0;
	bool concatenate = 0;
	char archieve[253];
	char file[253];

	parser.AddFlag("-c", "--create", &create);
	parser.AddArgument("-f", "--file", &archieve, "file", 
		nargparse::kNargsRequired, &CheckFileExtension);

	parser.AddFlag("-l", "--list", &list);
	parser.AddFlag("-x", "--extract", &extract);
	parser.AddFlag("-a", "--apend", &append);
	parser.AddFlag("-d", "--delete", &deleting);
	parser.AddFlag("-A", "--concatenate", &concatenate);

	parser.AddArgument(&file, "files", nargparse::kNargsZeroOrMore);

	if (!parser.Parse(argc, argv)) {
		std::cerr << "incorrect parameters\n";
		return 1;
	}
	
	if (!parser.GetRepeatedCount("files")) {
		if (create || append || deleting) {
			return 1;
		}
	}
	if (concatenate && parser.GetRepeatedCount("files") < 2) {
		return 1;
	}

	hamming::Archieve arch(archieve);
	if (list) {
		std::cout << arch.GetFilesNumber();
	}
	return 0;
}
