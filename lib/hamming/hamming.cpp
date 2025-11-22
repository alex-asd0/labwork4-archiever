#include <cinttypes>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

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
    if (std::filesystem::exists(name)) {
        file_.open(name, std::ios::binary);
        ReadMeta();
    } else {
        file_.open(name, std::ios::binary);
    }
}

Archieve::~Archieve() {
    file_.close();
}

void Archieve::AddFile(const File& file) {
    // files_.push_back(file);
    // files_.push_back(File("abc"));
    files_number_++;
}

int ReadInt(std::fstream& file) {
    int res = 0;
    int buf_size = sizeof(res);
    char buff[buf_size];
    file.readsome(buff, sizeof(buff));

    for (int i = 0; i < buf_size; ++i) {
        res <<= 8;
        res |= buff[i];
    }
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
    int buff_size = sizeof(val);
    char buff[buff_size];
    for (int i = 0; i < buff_size; ++i) {
        buff[i] = val;
        val >>= 8;
    }
    file.write(buff, buff_size);
}

void Archieve::WriteMetaData() {
    WriteInt(file_, code_);
    WriteInt(file_, files_number_);
}

long long GetFileSize(const std::string& name) {
    std::fstream stream(name, std::ios::ate);
    long long res = stream.tellg();
    stream.close();
    return res;
}

void Archieve::Encode(const std::string& name) {
    WriteMetaData();

    for (int file_index = 0; file_index < files_number_; ++file_index) {
        // meta data: filename, filesize - 260 + 8 bytes
        const std::string name = files_[file_index].GetName();
        std::ifstream file(name, std::ios::binary);

        file_.write(name.c_str(), name.size());
        std::vector<char> padding(max_filename_length - name.size(), 0);
        file_.write(padding.data(), padding.size());

        const size_t data_bits = (1 << code_) - 1 - code_;

        // TODO: computing file size
        long long file_size = GetFileSize(name) * 8 / data_bits;
        file_.write(reinterpret_cast<char*>(file_size), sizeof(file_size));

        bits::Bits carry(0);
        char buff[bits::BitToByteSize(data_bits)];
        size_t read = 0;

        while ((read = file.readsome(buff, sizeof(buff)))) {
            bits::Bits read_block(buff, read);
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
}

long long ReadLl(std::fstream& stream) {
    long long res = 0;
    char buff[sizeof(res)];
    stream.readsome(buff, sizeof(buff));
    
    res = reinterpret_cast<long long>(buff);
    return res;
}


int ComputeControlsNum(size_t data_bits) {
    int controls = 1;
    while ((1 << controls) < data_bits + controls + 1) {
        controls++;
    }
    return controls;
}

// все записано блоками 2^code => buff всегда будет заполнен
// цель - найти кол-во нужных битов при кодировании с "остатком"
void Archieve::Decode() {
    const size_t data_bits = (1 << code_) - code_ - 1;

    for (int i = 0; i < files_number_; ++i) {
        char filename[max_filename_length];
        file_.readsome(filename, max_filename_length);
        std::ofstream out(filename);

        size_t file_size = ReadLl(file_);
        char buff[1 << (code_ - 3)];  // TODO: заифать для code_ < 3
        
        bits::Bits carry(0);
        // читаем по блочку 2^code_
        while (file_.readsome(buff, sizeof(buff))) {

            bits::Bits block(buff, sizeof(buff), code_);
            if ((file_size - data_bits) < 0) {
                int code = ComputeControlsNum(file_size);
                block.SetBitSize(file_size + code + 1, code);
            }

            bits::Bits syndrome = block.ComputeSyndrome();

            if (syndrome.ToLl()) {
                block.ChangeBit(syndrome.ToLl());
                if (block.ComputeSyndrome().ToLl()) {
                    throw "error: 2 broken bits\n";
                }
            }

            block = block.RemoveControls();
            block.Concatenate(carry);
            std::vector<char> ready_block = block.GetAllFilled();
            carry = block;

            out.write(ready_block.data(), ready_block.size());
            file_size -= ready_block.size() * 8;
        }
        // if (carry.GetSizeBit()) {
        //     char byte = carry.TakeByte();
        //     out.write(&byte, sizeof(byte));
        // }
        out.close();
    }
}

int Archieve::GetFilesNumber() {
    return files_number_;
}

}