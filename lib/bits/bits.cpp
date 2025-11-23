#include <iostream>

#include <cinttypes>
#include <cstring>
#include <vector>

#include "bits.h"

namespace bits{
long long Bits::GetByteIndex(long long ind) const {
    if (ind >= size_bits_) {
        std::cerr << "get byte index " << "try " << ind << ", ind >= size_bits " << size_bits_ << "\n";
        throw;
        return -1;
    }
    return size_bytes_ - ind / 8 - 1;
}

int Bits::GetBitIndexInByte(long long ind) const {
    if (ind >= size_bits_) {
        std::cerr << "get bit index in byte, ind >= size_bits\n";
        throw;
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
    std::memcpy(buff_.data(), buff, size_bytes);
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
    long long byte_ind = GetByteIndex(index);
    int bit_ind = GetBitIndexInByte(index);

    if (val) {
        buff_[byte_ind] |= (1 << bit_ind);
    } else {
        buff_[byte_ind] &= ~(1 << bit_ind);
    }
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
    Bits filled(size_bits_ / 8 * 8);
    // for (int i = 0; i < bytes.size(); ++i) {
    //     bytes[i] = buff_[i];
    //     buff_[i] = 0;
    // }
    for (int i = size_bits_ % 8; i < size_bits_; ++i) {
        filled.SetBit(i - size_bits_ % 8, GetBit(i));
    }
    for (int i = 0; i < filled.GetSizeBit(); ++i) {
        std::cout << filled.GetBit(filled.GetSizeBit() - i - 1);
    }

    // последний байт с возможным остатком
    // buff_[size_bytes_ - 1] = buff_[GetByteIndex(0)];
    
    size_bits_ %= 8;
    filled_ = size_bits_;
    return filled.GetData();
}

Bits Bits::RemoveControls(int code) const {
    if (code == 0) {
        code = code_;
    }
    long long control_index = 1;

    Bits bytes(size_bits_ - code - 1);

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
    size_t added_bytes = 0;
    while (size_bits_ + bits.GetSizeBit() > size_bytes_ * 8) {
        buff_.push_back(0);
        size_bytes_++;
        added_bytes++;
    }
    size_bits_ += std::max(added_bytes * 8, bits.GetSizeBit());

    for (size_t i = 0; i < old_size_bits; ++i) {
        SetBit(i, GetBit(i + added_bytes * 8));
    }

    for (int j = 0; j < bits.GetSizeBit(); ++j) {
        SetBit(old_size_bits + j, bits.GetBit(j));
    }
    size_bits_ = old_size_bits + bits.GetSizeBit();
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
    std::cout << "extracting\n";
    if (size_bits_ < bits) {
        bits = size_bits_;
    }
    Bits res(bits);

    for (size_t i = size_bits_ - bits; i < size_bits_; ++i) {
        res.Add(GetBit(i));
    }
    size_bits_ -= bits;    
    return res;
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
    std::cout << "setting data bits: " << data_bits << '\n';

    for (int j = 0; j < data_bits; ++j, ++new_bit_ind) {
        while (new_bit_ind == control_ind) {
            ++new_bit_ind;
            control_ind <<= 1;
        }
        // std::cout << new_bit_ind << ' ' << GetBit(size_bits_ - j - 1) << '\n';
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
            size_t bit_ind = control_ind; bit_ind < GetSizeBit(); 
            bit_ind += (1 << (power + 1))
        ) {
            for (long long bitbit = bit_ind; bitbit < std::min(bit_ind + (1 << power), GetSizeBit()); ++bitbit) {
                if (bitbit == control_ind) {
                    continue;
                }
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

std::ostream& operator<<(std::ostream& stream, const Bits& bits) {
    for (long long i = bits.GetSizeBit() - 1; i >= 0; --i) {
        stream << bits.GetBit(i);
    }
    return stream;
}
} // namespace bits