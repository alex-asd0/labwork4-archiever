#pragma once

#include <string>
#include <fstream>
#include <vector>

namespace hamming {
const size_t kMaxFilenameLength = 264;
const size_t kArchieveMetaPos = 0;
const size_t kArchiveMetaSize = 8;
const size_t kFileMetaSize = kMaxFilenameLength + sizeof(long long);

class Archieve {
/*
структура хранения архива:
[тип кодирования (4 bytes)][кол-во файлов (4 bytes)]...
[имя файла (264 bytes)][размер в битах (8 bytes)][блочки размером 2^code]
*/
private:
    std::string name_;
    std::fstream file_;
    std::vector<std::string> files_;

    int code_ = 0;
    int files_number_ = 0;

    void FindCode();

    void FindFilesNumber();

    void ReadMeta();

    void WriteMetaData();

    void WriteFileMeta(const std::string& filename);

    size_t GetEncodedFileSize(size_t file_size) const;

    void DecodeFile(const std::string& file, long long file_size);

    void EncodeFile(const std::string& filename);

    void DeleteFile(const std::string& file);
public:
    explicit Archieve(const std::string& name, int code=0);

    ~Archieve();

    void AddFile(const std::string& file);

    void Delete();

    void Encode();

    void Decode();

    void Concatenate(const Archieve& arch);

    std::vector<std::string> GetFilesList();
};

} // namespace hamming