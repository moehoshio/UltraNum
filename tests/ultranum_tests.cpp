#include <ultranum/ultranum.hpp>

#include <cassert>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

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
    BigInt from_unsigned(std::numeric_limits<unsigned long long>::max());
    assert(from_unsigned.to_string() == "18446744073709551615");
    BigInt from_wide(std::wstring(L"-12345678901234567890"));
    assert(from_wide.to_string() == "-12345678901234567890");
    assert(from_wide.to_wstring() == L"-12345678901234567890");
    BigInt from_utf16(std::u16string(u"9876543210"));
    assert(from_utf16.to_u16string() == std::u16string(u"9876543210"));
    std::vector<int> digits = {-1, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    BigInt from_digits(digits);
    assert(from_digits.to_string() == "-9876543210");
    assert(from_digits.to_decimal_digits(true) == digits);
    auto small_int = BigInt("42").to_integral<int>();
    assert(small_int.value == 42 && small_int.exact());
    auto clipped_int = BigInt("999999999999999999999999999999").to_integral<int>();
    assert(clipped_int.value == std::numeric_limits<int>::max() && clipped_int.was_truncated());
    BigInt stepper(5);
    assert((++stepper).to_string() == "6");
    assert((stepper--).to_string() == "6");
    assert(stepper.to_string() == "5");
    stepper %= BigInt(2);
    assert(stepper.to_string() == "1");

    Numbar native_decimal(1.25);
    assert(native_decimal.to_fraction_string() == "5/4");
    Numbar from_u32(std::u32string(U"2.5"));
    assert(from_u32.to_u32string() == std::u32string(U"2.5"));
    auto truncated_numbar = Numbar("7.9").to_integral<int>();
    assert(truncated_numbar.value == 7 && truncated_numbar.was_truncated());
    assert((Numbar("7.5") % Numbar("2")).to_string() == "1.5");
    Numbar counter("9");
    assert((counter++).to_string() == "9");
    assert(counter.to_string() == "10");
    assert((--counter).to_string() == "9");
    Numbar vector_num(std::vector<int>{1, 2, 3, 4, 5});
    assert(vector_num.to_decimal_digits() == std::vector<int>({1, 2, 3, 4, 5}));

    struct ThirdPartyNumber {
        std::string text;
        explicit ThirdPartyNumber(std::string input) : text(std::move(input)) {}
        std::string to_string() const { return text; }
    };
    BigInt third_party_int = BigInt::from_third_party(ThirdPartyNumber("123456"));
    assert(third_party_int.to_string() == "123456");
    assert(third_party_int.to_third_party<ThirdPartyNumber>().text == "123456");
    Numbar third_party_num = Numbar::from_third_party(ThirdPartyNumber("3.75"));
    assert(third_party_num.to_fraction_string() == "15/4");

}
