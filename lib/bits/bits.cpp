#include <iostream>

#include <cinttypes>
#include <cstring>
#include <vector>

#include "bits.h"

namespace bits{
long long Bits::GetByteIndex(long long ind) const {
    if (ind >= size_bits_) {
        return -1;
    }
    return ind / 8;
}

int Bits::GetBitIndexInByte(long long ind) const {
    if (ind >= size_bits_) {
        return -1;
    }
    return ind % 8;
}

size_t BitToByteSize(long long bits) {
    return bits / 8 + ((bits % 8) > 0);
}

Bits::Bits(char* buff, size_t size_bytes, int code) 
:size_bytes_(size_bytes),
code_(code)
{
    buff_ = std::vector<char>(size_bytes, 0);
    size_bits_ = size_bytes_ * 8;
    std::strcpy(buff_.data(), buff);
}

Bits::Bits(size_t size_bits)
:size_bits_(size_bits) {
    size_bytes_ = BitToByteSize(size_bits);
    buff_ = std::vector<char>(size_bytes_, 0);
}

int Bits::GetBit(long long index) const {
    return (buff_[GetByteIndex(index)] >> GetBitIndexInByte(index)) & 1;
}

void Bits::SetBit(long long index, bool val) {
    int byte_ind = GetByteIndex(index);
    int bit_ind = GetBitIndexInByte(index);

    // обнуленный байт по позиции bit_ind
    char byte = (buff_[byte_ind] >> (bit_ind + 1) << (bit_ind + 1))
    | (buff_[byte_ind] << (8 - bit_ind) >> (8 - bit_ind));
    
    if (val) {
        byte |= 1 << bit_ind;
    }
    buff_[byte_ind] = byte;
}

void Bits::ChangeBit(long long index) {
    SetBit(index, ~GetBit(index));
}

void Bits::Add(bool val) {
    SetBit(filled_++, val);
}

size_t Bits::GetFilled() const {
    return filled_;
}

char Bits::TakeByte(int ind) {
    char byte = buff_[ind];

    buff_[size_bytes_ - 1] = 0;
    for (int i = ind; i < size_bytes_ - 1; ++i) {
        buff_[i] = buff_[i + 1];
    }
    filled_ = filled_ < 8 ? 0: filled_ - 8;
    return byte;
}

std::vector<char> Bits::GetAllFilled() {
    std::vector<char> bytes(size_bits_ / 8);
    for (int i = 0; i < bytes.size(); ++i) {
        bytes[i] = buff_[i];
        buff_[i] = 0;
    }
    // последний байт с возможным остатком
    buff_[0] = buff_[GetByteIndex(size_bits_- 1)];
    
    size_bits_ %= 8;
    filled_ = size_bits_;
    return bytes;
}

Bits Bits::RemoveControls(int code) const {
    if (code == 0) {
        code = code_;
    }
    long long control_index = 1;

    Bits bytes((1 << code) - code - 1);

    for (long long ind = 1; ind < size_bits_; ++ind) {
        if (ind == control_index) {
            control_index <<= 1;
            continue;
        }
        bytes.Add(GetBit(ind));
        // if (bytes.GetFilled() >= 8) {
            // buff.push_back(bytes.TakeByte());
        // }
    }
    return bytes;
}

void Bits::Concatenate(const Bits& bits) {
    size_t old_size_bits = size_bits_;
    if (size_bits_ + bits.GetSizeBit() > size_bytes_ * 8) {
        buff_.push_back(0); // либо всегда создавать рзамером на 1 больше
        size_bytes_++;
    }
    size_bits_ += bits.GetSizeBit();
    
    for (long long i = old_size_bits; i >= 0; --i) {
        SetBit(i + bits.GetSizeBit(), GetBit(i));
    }
    for (int j = 0; j < bits.GetSizeBit(); ++j) {
        SetBit(j, bits.GetBit(j));
    }
    filled_ += bits.GetSizeBit();
}

long long Bits::ToLl() const {
    long long res = 0;
    int size = std::min(sizeof(res), size_bytes_);

     for (int i = 0; i < size; ++i) {
        unsigned char byte = static_cast<unsigned char>(buff_[size - i - 1]);
        res = (res << 8) | byte;
    }
    return res;
}

const std::vector<char>& Bits::GetData() const {
    return buff_;
}

Bits Bits::GetCarry() const {
    size_t size = size_bits_ % 8;
    Bits carry(size);
    for (long long i = size_bits_ - size; i < size_bits_; ++i) {
        carry.SetBit(i - size_bits_ + size, GetBit(i));
    }
    return carry;
}

size_t Bits::GetSizeBit() const {
    return size_bits_;
}

Bits Bits::ExtractFirstBits(size_t bits) {
    Bits res(bits);
    for (size_t i = 0; i < bits / 8; ++i) {
        res.AddByte(buff_[i]);
    }
    for (size_t i = 1; i <= bits % 8; ++i) {
        res.Add(GetBit(bits / 8 * 8 + i));
    }

    for (size_t i = 0; i < size_bits_ - bits; ++i) {
        SetBit(i, GetBit(i + bits));
    }
    for (size_t i = bits; i < size_bits_; ++i) {
        SetBit(i, 0);
    }
    size_bits_ -= bits;
    size_bytes_ = BitToByteSize(size_bits_);
    return res;
}

void Bits::AddByte(char byte) {
    for (int i = 0; i < 8; ++i) {
        Add((byte >> i) & 1);
    }
}

void Bits::ComputeControls(size_t code) {
    size_t new_bit_ind = 1 << code;
    int current_pow = code;
    while (new_bit_ind >>= 1) {
        --current_pow;
        int bit = 0;

        for (int j = new_bit_ind + 1; j < GetSizeBit(); ++j) {
            if ((j >> current_pow) & 1) {
                bit ^= GetBit(j);
            }
        }
        SetBit(new_bit_ind, bit);
    }
}

Bits Bits::SetDataBits(size_t code) {
    Bits encoded(1 << code);

    long long new_bit_ind = 1;
    long long control_ind = 1;

    // для carry, когда на целый блок данных не хватает
    size_t data_bits = std::min((1 << code) - 1 - code, size_bits_);

    for (int j = 0; j < data_bits; ++j, ++new_bit_ind) {
        while (new_bit_ind == control_ind) {
            ++new_bit_ind;
            control_ind <<= 1;
        }
        encoded.SetBit(new_bit_ind, GetBit(j));
    }
    return encoded;
}

Bits Bits::ComputeSyndrome(size_t code) {
    if (code == 0) {
        code = code_;
    }
    bits::Bits syndrome(sizeof(long long) * 8);

    int power = code - 1;
    for (
        long long control_ind = (1 << power); control_ind > 0; 
        control_ind >>= 1, --power
    ) {
        bool bit = 0;
        for (
            size_t bit_ind = control_ind; bit_ind < GetSizeBit() * 8; 
            bit_ind += (1 << (power + 1))
        ) {
            for (long long bitbit = bit_ind; bitbit < bit_ind + (1 << power); ++bitbit) {
                bit ^= GetBit(bitbit);
            }
        }
        syndrome.SetBit(power, GetBit(control_ind) ^ bit);
    }
    return syndrome;
}

void Bits::SetBitSize(size_t size, int code) {
    code_ = code;
    size_bits_ = size;
    size_bytes_ = BitToByteSize(size);
}
} // namespace bits