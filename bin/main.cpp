#include <cstring>
#include <filesystem>
#include <iostream>

#include "../lib/argparser/argparser.h"
#include "../lib/hamming/hamming.h"


const std::string extension(".haf");

bool CheckFileExtension(const char* const& file) {
	// int len = std::strlen(file);
	// if (len <= extension.size()) {
	// 	return false;
	// }

	// for (int i = len - 4; i < len; ++i) {
	// 	if (extension[i - len + 4] != file[i]) {
	// 		return false;
	// 	}
	// }

	return true;
}
struct Action{
	bool create = 0;
	bool list = 0;
	bool extract = 0;
	bool append = 0;
	bool deleting = 0;
	bool concatenate = 0;
};

bool IsFilesRequired(Action& act) {
	return act.create || act.append || act.deleting;
}

bool ValidateCode(const int& code) {
	return code >= 3 && code < 33;
}

int main(int argc, char* argv[]) {
	nargparse::ArgumentParser parser("parser", 500);
	Action action;
	int code = 3;
	
	char archieve[253];
	char file[253];

	parser.AddFlag("-c", "--create", &action.create);
	parser.AddArgument("-f", "--file", &archieve, "file", 
		nargparse::kNargsRequired, &CheckFileExtension);
	parser.AddArgument(
		"-r", "--code", &code, "code", 
		nargparse::kNargsOptional, &ValidateCode, 
		"code for haffman encoding (base 3) - probability of file recovery"
	);

	parser.AddFlag("-l", "--list", &action.list);
	parser.AddFlag("-x", "--extract", &action.extract);
	parser.AddFlag("-a", "--append", &action.append);
	parser.AddFlag("-d", "--delete", &action.deleting);
	parser.AddFlag("-A", "--concatenate", &action.concatenate);

	parser.AddArgument(&file, "files", nargparse::kNargsZeroOrMore);

	if (!parser.Parse(argc, argv)) {
		std::cerr << "incorrect parameters\n";
		return 1;
	}
	std::vector<std::string> files;
	for (int i = 0; i < parser.GetRepeatedCount("files"); ++i) {
		char filename[501];
		parser.GetRepeated("files", i, &filename);
		files.push_back(std::string(filename));
	}

	if (!files.size()) {
		if (IsFilesRequired(action)) {
			std::cerr << "for this option files are required\n";
			return 1;
		}
	}
	if (action.concatenate && files.size() < 2) {
		std::cerr << "less than 2 archieves to concatanate\n";
		return 1;
	}


	if (action.create) {
		hamming::Archieve arch(std::string(archieve) + extension, code);

		for (int i = 0; i < files.size(); ++i) {
			arch.AddFile(files[i]);
		}
		arch.Encode();
		return 0;
	}
	hamming::Archieve arch(std::string(archieve) + extension);

	if (action.extract) {
		for (int i = 0; i < files.size(); ++i) {
			arch.AddFile(files[i]);
		}
		arch.Decode();
	}
	else if (action.list) {
		std::vector<std::string> arch_files = arch.GetFilesList();
		for (int i = 0; i < arch_files.size(); ++i) {
			std::cout << arch_files[i] << ' ';
		}
		std::cout << std::endl;
	}
	else if (action.append) {
		for (int i = 0; i < files.size(); ++i) {
			arch.AddFile(files[i]);
		}
		arch.Encode();
	}
	return 0;
}
