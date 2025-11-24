#include "bits.h"

#include <vector>
#include <iostream>

int main() {
    Bits bits(12);
	bits.SetBit(3, 1);
	std::cout << bits.ToLl() << '\n';
	std::cout << bits.GetBit(3) << '\n';
	std::cout << (int)bits.TakeByte() << '\n';
	bits.Add(1);
	bits.Add(1);
	bits.Add(0);
	bits.Add(1);
	bits.Add(1);
	bits.Add(0);
	bits.Add(1);
	bits.Add(0);
	bits.Add(1);
	std::vector<char> data = bits.GetAllFilled();
	for (int i = 0; i < data.size(); ++i) {
		std::cout << (int)data[i] << ' ';
	}
	std::cout << '\n';
	std::cout << ' ' << bits.ToLl() << ' ' << (int)bits.TakeByte() << ' ' << bits.ToLl() << ' ' << bits.GetFilled() << '\n';

	int bits_val[] = {0, 1, 0, 1, 0, 1, 0, 1};
	for (int i = 0; i < 8; ++i) {
		bits.Add(bits_val[i]);
	}
	std::cout << bits.GetFilled() << ' ' << bits.ToLl() << '\n';
	bits = bits.RemoveControls(3);
	std::cout << bits.GetFilled() << ' ' << bits.ToLl() << '\n';
	return 0;
}