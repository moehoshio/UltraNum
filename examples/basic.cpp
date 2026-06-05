#include <ultranum/ultranum.hpp>

#include <iostream>

int main() {
    ultranum::Numbar a("0.1");
    ultranum::Numbar b("0.2");
    ultranum::Numbar exact = a + b;

    std::cout << "0.1 + 0.2 = " << exact << '\n';
    std::cout << "1 / 7 (40 digits) = " << (ultranum::Numbar("1") / ultranum::Numbar("7")).to_string(40, false) << '\n';
}
