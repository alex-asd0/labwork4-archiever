#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <iostream>

#include "hamming.h"
#include "../bits/bits.h"

namespace hamming {

Archieve::Archieve(const std::string& name, int code) 
:name_(name),
code_(code)
{
    if (code) {
        file_.open(name, std::ios::binary | std::ios::trunc | std::ios::out);
    }
    else {
        file_.open(name, std::ios::binary | std::ios::in | std::ios::out);
        ReadMeta();
    }
    if (!file_.is_open()) {
        throw std::runtime_error("can't open file\n");
    }
}

Archieve::~Archieve() {
    file_.close();
}

void Archieve::AddFile(const std::string& file) {
    files_.push_back(file);
}

template<typename T>
void ReadNumber(std::fstream &file, T &val) {

    using UnsignedT = std::make_unsigned_t<T>;

    unsigned char buf[sizeof(UnsignedT)];
    file.read(reinterpret_cast<char*>(buf), sizeof(buf));

    UnsignedT res = 0;
    for (std::size_t i = 0; i < sizeof(buf); ++i) {
        res |= static_cast<UnsignedT>(buf[i]) << ((sizeof(buf) - 1 - i) * 8);
    }
    val = static_cast<T>(res);
}

template<typename T>
void WriteNumber(std::fstream &file, T value) {

    using UnsignedT = std::make_unsigned_t<T>;

    UnsignedT u = static_cast<UnsignedT>(value);
    unsigned char buf[sizeof(UnsignedT)];
    for (std::size_t i = 0; i < sizeof(buf); ++i) {
        buf[i] = static_cast<unsigned char>((u >> ((sizeof(buf) - 1 - i) * 8)) & 0xFF);
    }

    file.write(reinterpret_cast<char*>(buf), sizeof(buf));
}

void Archieve::ReadMeta() {
    FindCode();
    FindFilesNumber();
}

void Archieve::FindCode() {
    ReadNumber(file_, code_);
}

void Archieve::FindFilesNumber() {
    ReadNumber(file_, files_number_);
}

void Archieve::WriteMetaData() {
    file_.close();
    file_.open(name_, std::ios::binary | std::ios::out | std::ios::in);

    WriteNumber(file_, code_);
    WriteNumber(file_, files_number_);
}

long long GetFileSize(const std::string& name) {
    std::ifstream stream(name, std::ios::binary | std::ios::ate);

    long long res = stream.tellg();
    stream.close();
    return res;
}

void Archieve::WriteFileMeta(const std::string& filename) {
    const std::string name = std::filesystem::path(filename).filename().string();
    file_.write(name.c_str(), name.size());

    std::vector<char> padding(kMaxFilenameLength - name.size(), 0);
    file_.write(padding.data(), padding.size());
    
    long long file_size = GetFileSize(filename) * 8;
    WriteNumber(file_, file_size);
}

void Archieve::EncodeFile(const std::string& filename) {
    WriteFileMeta(filename);

    std::ifstream file(filename, std::ios::binary);

    const size_t data_bits = (1 << code_) - 1 - code_;
    bits::Bits carry(0);
    std::vector<char> buff(bits::BitToByteSize(data_bits));
    size_t read = 0;

    while ((read = file.readsome(buff.data(), buff.size()))) {
        bits::Bits read_block(buff.data(), read);

        read_block.Concatenate(carry);

        while (read_block.GetSizeBit() >= data_bits) {
            bits::Bits data_block = read_block.ExtractFirstBits(data_bits);
            bits::Bits encoded_block = data_block.SetDataBits(code_);
            
            encoded_block.ComputeControls(code_);
            const std::vector<char> ready_block = encoded_block.GetData();
            file_.write(ready_block.data(), ready_block.size());
        }
        carry = read_block;
    }
    if (carry.GetSizeBit()) {
        carry = carry.SetDataBits(code_);
        carry.ComputeControls(code_);
        const std::vector<char> ready_block = carry.GetData();
        file_.write(ready_block.data(), ready_block.size());
    }
}

void Archieve::Encode() {
    files_number_ += files_.size();
    WriteMetaData();
    file_.seekp(0, std::ios::end);

    for (int file_index = 0; file_index < files_.size(); ++file_index) {
        EncodeFile(files_[file_index]);
    }
}


int ComputeControlsNum(size_t data_bits) {
    int controls = 1;
    while ((1 << controls) < data_bits + controls + 1) {
        controls++;
    }
    return controls;
}

void Archieve::DecodeFile(const std::string& filename, long long file_size) {
    const long long data_bits = (1 << code_) - code_ - 1;
    std::ofstream out(filename);

    std::vector<char> buff(1 << (code_ - 3));

    bits::Bits carry(0);
    // читаем по блочку 2^code_
    while (file_size > 0 && file_.read(buff.data(), buff.size())) {
        bits::Bits block(buff.data(), buff.size(), code_);

        if ((file_size - data_bits) < 0) {
            int code = ComputeControlsNum(file_size);
            block.SetBitSize(file_size + code + 1, code);
        }

        bits::Bits syndrome = block.ComputeSyndrome();

        if (syndrome.ToLl()) {
            block.ChangeBit(syndrome.ToLl());
            if (block.ComputeSyndrome().ToLl()) {
                std::cerr << "error: 2 broken bits\n";
                throw;
            }
        }

        block = block.RemoveControls();
        file_size -= block.GetSizeBit();

        block.Concatenate(carry);
        std::vector<char> ready_block = block.GetAllFilled();
        carry = block;
        out.write(ready_block.data(), ready_block.size());
    }
    out.close();
}

size_t Archieve::GetEncodedFileSize(size_t file_size) const{
    size_t data_bits = (1 << code_) - code_ - 1;
    size_t res = file_size / data_bits + ((file_size % data_bits) > 0);
    return res * (1 << code_) >> 3;
}

void Archieve::Decode() {
    const size_t data_bits = (1 << code_) - code_ - 1;

    for (int i = 0; i < files_number_; ++i) {
        std::string filename(kMaxFilenameLength, '\0');
        file_.read(filename.data(), kMaxFilenameLength);
        filename.resize(strnlen(filename.c_str(), kMaxFilenameLength));

        long long file_size = 0;
        ReadNumber(file_, file_size);

        if (
            std::find(files_.begin(), files_.end(), filename) != files_.end()
            || files_.size() == 0
        ) {
            DecodeFile(filename, file_size);
        }
        else {
            size_t pos = file_.tellg();
            pos += GetEncodedFileSize(file_size);
            file_.seekg(pos);
        }
    }
}

std::vector<std::string> Archieve::GetFilesList() {
    std::vector<std::string> files(files_number_);
    for (int i = 0; i < files_number_; ++i) {
        std::string filename(kMaxFilenameLength, '\0');
        file_.read(filename.data(), kMaxFilenameLength);

        files[i] = filename;

        long long size = 0;
        ReadNumber(file_, size);
        long long pos = file_.tellg();
        file_.seekg(pos + GetEncodedFileSize(size));
    }
    return files;
}

void Archieve::Delete() {
    std::fstream temp("temp", std::ios::binary | std::ios::out);
    WriteNumber(temp, code_);
    temp.seekp(kArchiveMetaSize);
    int new_files_number = files_number_;

    for (int i = 0; i < files_number_; ++i) {
        std::string filename(kMaxFilenameLength, '\0');
        file_.read(filename.data(), kMaxFilenameLength);
        filename.resize(strnlen(filename.c_str(), kMaxFilenameLength));

        long long size = 0;
        ReadNumber(file_, size);
        long long pos = file_.tellg();
        long long shift = GetEncodedFileSize(size);

        if (std::find(files_.begin(), files_.end(), filename) != files_.end()) {
            file_.seekg(pos + shift);
            --new_files_number;
        }
        else {
            temp.write(filename.data(), filename.size());
            std::string padding((kMaxFilenameLength - filename.size()), '\0');
            temp.write(padding.data(), padding.size());

            WriteNumber(file_, size);

            std::vector<char> buff(1 << 20, 0);
            while (shift > 0) {
                long long buff_size = std::min(
                    static_cast<long long>(buff.size()), shift
                );
                file_.read(buff.data(), buff_size);
                temp.write(buff.data(), file_.gcount());
                shift -= buff_size;
            }
        }
    }
    temp.seekp(4);
    WriteNumber(temp, new_files_number);

    temp.close();
    file_.close();
    std::filesystem::rename("temp", name_);
}

void Archieve::Concatenate(const Archieve& other) {
    if (code_ != 1 && code_ != other.code_) {
        throw std::runtime_error("archives with different codes\n");
    }

    files_number_ += other.files_number_;
    code_ = other.code_;
    WriteMetaData();
    file_.close();
    file_.open(name_, std::ios::binary | std::ios::app);

    std::vector<char> buff(1 << 20);
    std::fstream other_file(other.name_, std::ios::in | std::ios::binary);
    other_file.seekg(kArchiveMetaSize);

    long long size = GetFileSize(other.name_) - kArchiveMetaSize;
    while (size > 0) {
        long long to_read = std::min(size, static_cast<long long>(buff.size()));
        other_file.read(buff.data(), to_read);
        
        file_.write(buff.data(), to_read);
        size -= to_read;
    }
    other_file.close();
}
} // namespace hamming