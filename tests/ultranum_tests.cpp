#include <ultranum/ultranum.hpp>

#include <cassert>
#include <stdexcept>
#include <string>

using ultranum::BigInt;
using ultranum::Numbar;

int main() {
    BigInt huge_a("123456789012345678901234567890");
    BigInt huge_b("987654321098765432109876543210");
    assert((huge_a + huge_b).to_string() == "1111111110111111111011111111100");
    assert((huge_b - huge_a).to_string() == "864197532086419753208641975320");
    assert((BigInt("123456789") * BigInt("987654321")).to_string() == "121932631112635269");
    assert((BigInt("100000000000000000000") / BigInt("3")).to_string() == "33333333333333333333");
    assert((BigInt("100000000000000000000") % BigInt("3")).to_string() == "1");

    Numbar one_tenth("0.1");
    Numbar two_tenths("0.2");
    Numbar three_tenths("0.3");
    assert(one_tenth + two_tenths == three_tenths);
    assert((Numbar("1.50") * Numbar("2")).to_string() == "3");
    assert((Numbar("1") / Numbar("8")).to_string() == "0.125");
    assert((Numbar("1") / Numbar("3")).to_string(12, false) == "0.333333333333");
    assert(Numbar("1.23e4").to_string() == "12300");
    assert(Numbar("1.23e-4").to_string(10) == "0.000123");
    assert((Numbar("10") / Numbar("4")).to_fraction_string() == "5/2");
    assert(Numbar("-2.5") < Numbar("-2.25"));

    Numbar positive_infinity = Numbar("Infinity");
    Numbar negative_infinity = Numbar("-inf");
    assert(positive_infinity.is_infinite());
    assert(negative_infinity.is_infinite());
    assert((Numbar("1") / Numbar("0")).to_string() == "Infinity");
    assert((Numbar("-1") / Numbar("0")).to_string() == "-Infinity");
    assert((Numbar("0") / Numbar("0")).is_nan());
    assert((positive_infinity + Numbar("999999999999999999999")).to_string() == "Infinity");
    assert((positive_infinity + negative_infinity).is_nan());
    assert((positive_infinity * Numbar("-2")).to_string() == "-Infinity");
    assert((positive_infinity * Numbar("0")).is_nan());
    assert(negative_infinity < Numbar("-999999999999999999999999999"));
    assert(positive_infinity > Numbar("999999999999999999999999999"));

    bool threw = false;
    try {
        (void)positive_infinity.numerator();
    } catch (const std::domain_error&) {
        threw = true;
    }
    assert(threw);
}
