#pragma once

#include <string>
#include <fstream>
#include <vector>

namespace hamming {
class File {
private:
    std::string name_;  
    std::fstream file_;
public:
    explicit File(const std::string& name);

    ~File();

    const std::string& GetName() const;
};

const size_t max_filename_length = 260;

class Archieve {
/*
структура хранения архива:
[тип кодирования (4 bytes)][кол-во файлов (4 bytes)]...
[имя файла (260 bytes)][размер (8 bytes)][блочки размером 2^code]
*/
private:
    std::string name_;
    std::fstream file_;
    std::vector<File> files_;

    int code_ = 0;
    int files_number_ = 0;

    void FindCode();

    void FindFilesNumber();

    void ReadMeta();

    void WriteMetaData();

public:
    explicit Archieve(const std::string& name, int code=0);

    ~Archieve();

    void AddFile(const File& file);

    void Encode(const std::string& name);

    void Decode();

    int GetFilesNumber();
};

}