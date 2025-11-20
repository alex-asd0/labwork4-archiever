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
    file.readsome(buff, buf_size);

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

        long long file_size = GetFileSize(name);
        file_.write(reinterpret_cast<char*>(file_size), sizeof(file_size));

        const size_t data_bits = (1 << code_) - 1 - code_;

        bits::Bits carry(0);
        char buff[bits::BitToByteSize(data_bits)];
        size_t read = 0;
        while ((read = file.readsome(buff, sizeof(buff)))) {
            bits::Bits read_block(buff, read);
            read_block.Concatenate(carry);
            while (read_block.GetSizeBit() >= data_bits) {
                bits::Bits data_block = read_block.ExtractFirstBits(data_bits);
                bits::Bits encoded_block(1 << code_);

                long long new_bit_ind = 1;
                long long control_ind = 1;

                // биты на места, которые не являются степенью 2
                for (int j = 0; j < data_bits; ++j, ++new_bit_ind) {
                    while (new_bit_ind == control_ind) {
                        ++new_bit_ind;
                        control_ind <<= 1;
                    }
                    encoded_block.SetBit(new_bit_ind, data_block.GetBit(j));
                    // new_byte |= ((buff[0] & (1 << j)) >> j) << new_bit_ind;
                }

                // new_bit_ind = 1 << code_;
                // int current_pow = code_;
                // while (new_bit_ind >>= 1) {
                //     --current_pow;
                //     int bit = 0;

                //     for (int j = new_bit_ind + 1; j < encoded_block.GetSizeBit(); ++j) {
                //         if ((j >> current_pow) & 1) {
                //             bit ^= encoded_block.GetBit(j);
                //         }
                //     }
                //     encoded_block.SetBit(new_bit_ind, bit);
                // }
                encoded_block.ComputeControls(code_);

                const std::vector<char> ready_block = encoded_block.GetData();
                file_.write(ready_block.data(), ready_block.size());
            }
            carry = read_block;
        }
        if (carry.GetSizeBit()) {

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


void Archieve::Decode() {
    for (int i = 0; i < files_number_; ++i) {
        char filename[max_filename_length];
        file_.readsome(filename, max_filename_length);
        std::ofstream out(filename);

        unsigned long long file_size = ReadLl(file_);
        char buff[1 << (code_ - 3)];  // TODO: заифать для code_ < 3
        
        bits::Bits carry(0);
        // читаем по блочку 2^r
        while (file_size > 0) {
            int read = file_.readsome(buff, sizeof(buff));
            file_size -= read;
            bits::Bits block(buff, read);
            
            bits::Bits syndrome(sizeof(long long) * 8);

            int power = code_ - 1;
            for (
                long long control_bit_ind = (1 << power); 
                control_bit_ind > 0; 
                control_bit_ind >>= 1, --power
            ) {
                bool bit = 0;
                for (
                    long long bit_ind = control_bit_ind; 
                    bit_ind < read * 8; 
                    bit_ind += (1 << (power + 1))
                ) {
                    for (long long bitbit = bit_ind; bitbit < bit_ind + (1 << power); ++bitbit) {
                        bit ^= block.GetBit(bitbit);
                    }
                }
                syndrome.SetBit(power + 1, block.GetBit(control_bit_ind) ^ bit);
                // syndrome |= (block.GetBit(j) ^ bit) << (power + 1);
            }
            if (syndrome.ToLl()) {
                block.ChangeBit(syndrome.ToLl());
            }
            block = block.RemoveControls(code_);
            block.Concatenate(carry);
            std::vector<char> ready_block = block.GetAllFilled();
            carry = block;
            
            out.write(ready_block.data(), ready_block.size());
        }
        if (carry.GetFilled()) {
            char byte = carry.TakeByte();
            out.write(&byte, 1);
        }
        out.close();
    }
}

int Archieve::GetFilesNumber() {
    return files_number_;
}

}