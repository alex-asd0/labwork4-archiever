#pragma once

#include <cinttypes>
#include <fstream>
#include <cstddef>
#include <vector>

namespace bits{
size_t BitToByteSize(long long bits);
class Bits{
private:
    std::vector<char> buff_;
    size_t size_bytes_;
    size_t size_bits_;
    size_t filled_ = 0;
    int code_;

    long long GetByteIndex(long long ind) const;

    int GetBitIndexInByte(long long ind) const;

public:
    Bits(char* buff, size_t size_bytes, int code=0);

    Bits(size_t size_bits);

    int GetBit(long long index) const;

    void SetBit(long long index, bool val);

    void ChangeBit(long long index);

    void Add(bool val);

    size_t GetFilled() const;

    char TakeByte(int ind = 0);

    std::vector<char> GetAllFilled();

    Bits RemoveControls(int code=0) const;

    void Concatenate(const Bits& bits);

    long long ToLl() const;

    const std::vector<char>& GetData() const;

    Bits GetCarry() const;

    size_t GetSizeBit() const;

    Bits ExtractFirstBits(size_t bits);

    void ComputeControls(size_t code);

    Bits SetDataBits(size_t code);

    Bits ComputeSyndrome(size_t code=0);

    void SetBitSize(size_t size, int code);
};

std::ostream& operator<<(std::ostream& stream, const Bits& bits);
} // namespace bits