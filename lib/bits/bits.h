#pragma once

#include <cinttypes>
#include <cstddef>
#include <vector>


class Bits{
private:
    std::vector<char> buff_;
    size_t size_bytes_;
    size_t size_bits_;
    size_t filled_ = 0;

    long long GetByteIndex(long long ind) const;

    int GetBitIndexInByte(long long ind) const;

    size_t BitToByteSize(long long bits) const;

public:
    Bits(char* buff, size_t size_bytes);

    Bits(size_t size);

    int GetBit(long long index) const;

    void SetBit(long long index, bool val);

    void ChangeBit(long long index);

    void Add(bool val);

    size_t GetFilled() const;

    char TakeByte(int ind = 0);

    std::vector<char> GetAllFilled();

    Bits RemoveControls(int code) const;

    void Concatenate(const Bits& bits);

    long long ToLl() const;
};
