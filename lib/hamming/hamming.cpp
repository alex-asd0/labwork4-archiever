#include <algorithm>
#include <cinttypes>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <iostream>

#include "hamming.h"
#include "../bits/bits.h"

namespace hamming {

File::File(const std::string& name)
:name_(name)
{
    file_.open(name);
}

File::~File() {
    file_.close();
}

const std::string& File::GetName() const {
    return name_;
}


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
}

Archieve::~Archieve() {
    file_.close();
}

void Archieve::AddFile(const std::string& file) {
    files_.push_back(file);
    files_number_++;
}

int ReadInt(std::fstream& file) {
    int res = 0;
    file.read(reinterpret_cast<char*>(&res), sizeof(res));
    return res;
}

void Archieve::ReadMeta() {
    FindCode();
    FindFilesNumber();
}

void Archieve::FindCode() {
    code_ = ReadInt(file_);
}

void Archieve::FindFilesNumber() {
    files_number_ = ReadInt(file_);
}


void WriteInt(std::fstream& file, int val) {
    file.write(reinterpret_cast<char*>(&val), sizeof(val));
}

void Archieve::WriteMetaData() {
    file_.seekg(kArchieveMetaPos);
    WriteInt(file_, code_);
    WriteInt(file_, files_number_);
}

long long GetFileSize(const std::string& name) {
    std::ifstream stream(name, std::ios::binary | std::ios::ate);

    long long res = stream.tellg();
    stream.close();
    return res;
}

void Archieve::EncodeFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);

    const std::string name = std::filesystem::path(filename).filename().string();
    file_.write(name.c_str(), name.size());
    std::vector<char> padding(kMaxFilenameLength - name.size(), 0);
    file_.write(padding.data(), padding.size());

    const size_t data_bits = (1 << code_) - 1 - code_;

    // computing file size - not encoded file size in bits
    long long file_size = GetFileSize(filename) * 8;
    file_.write(reinterpret_cast<char*>(&file_size), sizeof(file_size));

    bits::Bits carry(0);
    char buff[bits::BitToByteSize(data_bits)];
    size_t read = 0;

    while ((read = file.readsome(buff, sizeof(buff)))) {
        bits::Bits read_block(buff, read);
        // std::cout << "reading: " << read_block << '\n';
        read_block.Concatenate(carry);
        // PrintBits(read_block);
        // std::cout << '\n';

        // std::cout << "computing\n";
        while (read_block.GetSizeBit() >= data_bits) {
            bits::Bits data_block = read_block.ExtractFirstBits(data_bits);
            // std::cout << "extracted " << data_block << '\n';
            bits::Bits encoded_block = data_block.SetDataBits(code_);
            // std::cout << "seted    ";PrintBits(encoded_block);
            
            encoded_block.ComputeControls(code_);
            // std::cout << "controls " << encoded_block << '\n';
            const std::vector<char> ready_block = encoded_block.GetData();
            file_.write(ready_block.data(), ready_block.size());
        }
        carry = read_block;
        // std::cout << "carry: \n";
        // PrintBits(carry);
        // std::cout << '\n';
        
    }
    if (carry.GetSizeBit()) {
        carry = carry.SetDataBits(code_);
        carry.ComputeControls(code_);
        // PrintBits(carry);
        const std::vector<char> ready_block = carry.GetData();
        file_.write(ready_block.data(), ready_block.size());
    }
}

void Archieve::Encode() {
    WriteMetaData();
    file_.seekp(0, std::ios::end);
    std::cout << "encoding pos " << file_.tellp() << '\n';

    for (int file_index = 0; file_index < files_.size(); ++file_index) {
        // meta data: filename, filesize - 264 + 8 bytes
        EncodeFile(files_[file_index]);
    }
}

long long ReadLl(std::fstream& stream) {
    long long res = 0;
    stream.read(reinterpret_cast<char*>(&res), sizeof(res));
    return res;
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

    std::ofstream out(std::string("extracted-") + filename);
    std::cout << file_.tellg() << ' ' << filename << '\n';

    std::cout << "file size: " << file_size << '\n';
    char buff[1 << (code_ - 3)];  // TODO: заифать для code_ < 3
    
    bits::Bits carry(0);
    // читаем по блочку 2^code_
    while (file_size > 0 && file_.read(buff, sizeof(buff))) {
        bits::Bits block(buff, sizeof(buff), code_);
        // std::cout << file_size << ' ' << block << '\n';

        if ((file_size - data_bits) < 0) {
            // std::cout << "size < data bits\n";
            int code = ComputeControlsNum(file_size);
            // std::cout << "new code " << code << '\n';
            block.SetBitSize(file_size + code + 1, code);
            // std::cout << "new size: " << block << '\n';
        }

        bits::Bits syndrome = block.ComputeSyndrome();
        // std::cout << syndrome << '\n';

        if (syndrome.ToLl()) {
            block.ChangeBit(syndrome.ToLl());
            if (block.ComputeSyndrome().ToLl()) {
                std::cerr << "error: 2 broken bits\n";
                throw;
            }
        }

        block = block.RemoveControls();
        file_size -= block.GetSizeBit();

        // std::cout << "removed controls: " << block << '\n';
        block.Concatenate(carry);
        // std::cout << "concatenate " << block << '\n';
        std::vector<char> ready_block = block.GetAllFilled();
        carry = block;
        // std::cout << "\ncarry " << carry << '\n';
        // std::cout << "ready block\n";
        // for (int i = 0; i < ready_block.size(); ++i) {
        //     std::cout << (int)ready_block[i] << ' ';
        // }
        // std::cout << "\n\n";
        out.write(ready_block.data(), ready_block.size());
    }
    out.close();
}

size_t Archieve::GetEncodedFileSize(size_t file_size) const{
    size_t data_bits = (1 << code_) - code_ - 1;
    size_t res = file_size / data_bits + ((file_size % data_bits) > 0);
    return res * (1 << code_) >> 3;
}

// все записано блоками 2^code => buff всегда будет заполнен
void Archieve::Decode() {
    const size_t data_bits = (1 << code_) - code_ - 1;

    for (int i = 0; i < files_number_; ++i) {
        std::string filename(kMaxFilenameLength, '\0');
        file_.readsome(filename.data(), kMaxFilenameLength);
        filename.resize(strnlen(filename.c_str(), kMaxFilenameLength));

        std::cout << i << ' ' << filename << '\n';
        size_t file_size = ReadLl(file_);
        if (std::find(files_.begin(), files_.end(), filename) != files_.end() || files_.size() == 0) {
            DecodeFile(filename, file_size);
        } 
        else {
            std::cout << "not found\n";
            size_t pos = file_.tellg();
            pos += GetEncodedFileSize(file_size);
            file_.seekg(pos);
        }
    }
}

std::vector<std::string> Archieve::GetFilesList() {
    const size_t data_bits = (1 << code_) - code_ - 1;

    std::vector<std::string> files(files_number_);
    for (int i = 0; i < files_number_; ++i) {
        std::string filename(kMaxFilenameLength, '\0');
        file_.read(filename.data(), kMaxFilenameLength);
        filename.resize(strnlen(filename.c_str(), kMaxFilenameLength));
        files[i] = filename;

        long long size = ReadLl(file_);
        long long pos = file_.tellg();
        file_.seekg(pos + GetEncodedFileSize(size));
    }
    return files;
}

}