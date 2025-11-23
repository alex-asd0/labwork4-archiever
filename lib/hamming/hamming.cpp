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
    WriteInt(file_, code_);
    WriteInt(file_, files_number_);
}

long long GetFileSize(const std::string& name) {
    std::ifstream stream(name, std::ios::binary | std::ios::ate);

    long long res = stream.tellg();
    stream.close();
    return res;
}

void PrintBits(bits::Bits& bits) {
    std::cout << "bits state: ";
   
    for (long long i = bits.GetSizeBit() - 1; i >= 0; --i) {
        std::cout << bits.GetBit(i);
    }
    std::cout << '\n';
}

void Archieve::Encode() {
    WriteMetaData();

    for (int file_index = 0; file_index < files_number_; ++file_index) {
        // meta data: filename, filesize - 264 + 8 bytes
        const std::string name = files_[file_index];
        std::ifstream file(name, std::ios::binary);

        file_.write(name.c_str(), name.size());
        std::vector<char> padding(max_filename_length - name.size(), 0);
        file_.write(padding.data(), padding.size());

        const size_t data_bits = (1 << code_) - 1 - code_;

        // computing file size - not encoded file size in bits
        long long file_size = GetFileSize(name) * 8;
        file_.write(reinterpret_cast<char*>(&file_size), sizeof(file_size));

        bits::Bits carry(0);
        char buff[bits::BitToByteSize(data_bits)];
        size_t read = 0;

        while ((read = file.readsome(buff, sizeof(buff)))) {
            bits::Bits read_block(buff, read);
            std::cout << "reading\n";
            PrintBits(read_block);
            read_block.Concatenate(carry);
            PrintBits(read_block);
            std::cout << '\n';

            std::cout << "computing\n";
            while (read_block.GetSizeBit() >= data_bits) {
                bits::Bits data_block = read_block.ExtractFirstBits(data_bits);
                bits::Bits encoded_block = data_block.SetDataBits(code_);
                PrintBits(encoded_block);
                
                encoded_block.ComputeControls(code_);
                PrintBits(encoded_block);
                const std::vector<char> ready_block = encoded_block.GetData();
                file_.write(ready_block.data(), ready_block.size());
                std::cout << '\n';
            }
            carry = read_block;
            std::cout << "carry: \n";
            PrintBits(carry);
            std::cout << '\n';
        }
        if (carry.GetSizeBit()) {
            carry = carry.SetDataBits(code_);
            carry.ComputeControls(code_);
            PrintBits(carry);
            const std::vector<char> ready_block = carry.GetData();
            file_.write(ready_block.data(), ready_block.size());
        }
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

// все записано блоками 2^code => buff всегда будет заполнен
// цель - найти кол-во нужных битов при кодировании с "остатком"
void Archieve::Decode() {
    const long long data_bits = (1 << code_) - code_ - 1;

    for (int i = 0; i < files_number_; ++i) {
        char filename[max_filename_length];
        file_.readsome(filename, max_filename_length);
        std::ofstream out(std::string("extracted-") + filename);
        std::cout << filename << '\n';

        long long file_size = ReadLl(file_);
        std::cout << "file size: " << file_size << '\n';
        char buff[1 << (code_ - 3)];  // TODO: заифать для code_ < 3
        
        bits::Bits carry(0);
        // читаем по блочку 2^code_
        while (file_.read(buff, sizeof(buff))) {
            // std::cout << '\n';
            // for (int j = 0; j < sizeof(buff); ++j) {
            //     std::cout << (int)buff[j] << '\n';
            // }
            // std::cout << '\n';
            bits::Bits block(buff, sizeof(buff), code_);
            PrintBits(block);

            if ((file_size - data_bits) < 0) {
                std::cout << "size < data bits\n";
                int code = ComputeControlsNum(file_size);
                std::cout << "new code " << code << '\n';
                block.SetBitSize(file_size + code + 1, code);
                std::cout << "new size: ";
                PrintBits(block);
            }

            bits::Bits syndrome = block.ComputeSyndrome();
            PrintBits(syndrome);

            if (syndrome.ToLl()) {
                block.ChangeBit(syndrome.ToLl());
                if (block.ComputeSyndrome().ToLl()) {
                    std::cerr << "error: 2 broken bits\n";
                    throw;
                }
            }

            block = block.RemoveControls();
            file_size -= block.GetSizeBit();

            std::cout << "removed controls\n"; PrintBits(block);
            block.Concatenate(carry);
            PrintBits(block);
            std::vector<char> ready_block = block.GetAllFilled();
            carry = block;
            std::cout << "\ncarry\n"; PrintBits(carry);
            std::cout << "ready block\n";
            for (int i = 0; i < ready_block.size(); ++i) {
                std::cout << (int)ready_block[i] << ' ';
            }
            std::cout << "\n\n";
            out.write(ready_block.data(), ready_block.size());
            // std::cout << file_size << '\n';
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