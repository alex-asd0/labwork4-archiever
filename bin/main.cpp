#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "../lib/argparser/argparser.h"
#include "../lib/hamming/hamming.h"


const std::string kExtension(".haf");
const size_t kMaxFilenameLength = 2000;

bool CheckFileExtension(const char* const& file) {
	int len = std::strlen(file);
	if (len <= kExtension.size()) {
		return false;
	}

	for (int i = len - kExtension.size(); i < len; ++i) {
		if (kExtension[i - len + kExtension.size()] != file[i]) {
			return false;
		}
	}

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
	nargparse::ArgumentParser parser("parser", kMaxFilenameLength);
	Action action;
	int code = 3;
	
	char archieve[kMaxFilenameLength];
	char file[kMaxFilenameLength];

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

	parser.AddHelp();
	if (!parser.Parse(argc, argv)) {
		std::cerr << "incorrect parameters\n";
		return 1;
	}
	std::vector<std::string> files;
	for (int i = 0; i < parser.GetRepeatedCount("files"); ++i) {
		char filename[kMaxFilenameLength];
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
		hamming::Archieve arch(archieve, code);

		for (int i = 0; i < files.size(); ++i) {
			arch.AddFile(files[i]);
		}
		arch.Encode();
		return 0;
	}
	hamming::Archieve arch(archieve);

	for (int i = 0; i < files.size(); ++i) {
		arch.AddFile(files[i]);
	}

	if (action.extract) {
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
		arch.Encode();
	}
	else if (action.deleting) {
		arch.Delete();
	}
	else if (action.concatenate) {
		hamming::Archieve arch(archieve, 1);
		for (int i = 0; i < files.size(); ++i) {
			if (!CheckFileExtension(file)) {
				std::cerr << "incorrect file to concatenate\n";
				return 1;
			}
			hamming::Archieve archi(files[i]);
			arch.Concatenate(archi);
		}

	}
	return 0;
}
