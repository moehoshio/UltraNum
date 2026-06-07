# UltraNum

UltraNum is a small, self-contained C++17 arbitrary-precision numeric library.
It provides:

- `ultranum::BigInt` / `ultranum::Integer` for signed integers with no fixed bit-width limit.
- `ultranum::Numbar` as the universal numeric type: arbitrary-size integers, exact rational/decimal values, scientific notation, `Infinity`, `-Infinity`, and `NaN`.
- Header-only integration through `include/ultranum/ultranum.hpp`.

Unlike `double`, decimal inputs are parsed exactly:

```cpp
#include <ultranum/ultranum.hpp>
#include <iostream>

int main() {
    ultranum::Numbar x("0.1");
    ultranum::Numbar y("0.2");

    std::cout << (x + y).to_string() << '\n'; // 0.3
    std::cout << (ultranum::Numbar("1") / ultranum::Numbar("7")).to_string(30, false) << '\n';
}
```

## Build and test

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## API overview

### `ultranum::BigInt`

```cpp
ultranum::BigInt a("123456789012345678901234567890");
ultranum::BigInt b("987654321098765432109876543210");
std::cout << (a + b) << '\n';
```

Supported operations include `+`, `-`, `*`, `/`, `%`, comparisons, and conversion with `to_string()`.

### `ultranum::Numbar`

```cpp
ultranum::Numbar a("1.50");
ultranum::Numbar b("2");
std::cout << (a * b).to_string() << '\n';          // 3
std::cout << (a / b).to_fraction_string() << '\n'; // 3/4
```

`Numbar` stores finite values as a normalized rational number (`numerator / denominator`), so addition, subtraction, multiplication, and division are exact. It also handles special values such as `Infinity`, `-Infinity`, and `NaN`, so one general class can be used across integer, decimal, rational, and infinite calculations. Decimal output is controlled with:

```cpp
value.to_string(max_fraction_digits, trim_trailing_zeros);
```

If a fraction has a repeating decimal expansion, output stops after `max_fraction_digits` digits.

Special values are supported by parsing or construction:

```cpp
ultranum::Numbar inf("Infinity");
ultranum::Numbar also_inf = ultranum::Numbar("1") / ultranum::Numbar("0");
ultranum::Numbar not_a_number = ultranum::Numbar("0") / ultranum::Numbar("0");
```

`ultranum::Number` remains available as a compatibility alias for `ultranum::Numbar`.

## Type interoperability

UltraNum accepts the standard C++ numeric families directly:

- every built-in integral type (signed and unsigned) for exact construction;
- floating-point types for `Numbar` construction, including `NaN` and infinities;
- floating-point input for `BigInt` when an explicitly truncated integer import is desired.

```cpp
ultranum::BigInt max_u64(std::numeric_limits<unsigned long long>::max());
ultranum::Numbar exact_decimal(1.25); // 5/4
```

All common C++ string containers can be used for parsing or export as long as the numeric text itself is ASCII: `std::string`, `std::string_view`, C strings, `std::wstring`, `std::u16string`, `std::u32string`, and their string-view/C-string equivalents.

```cpp
ultranum::Numbar value(std::u16string(u"123.456"));
std::wstring display = value.to_wstring();
```

### Truncating and non-truncating exports

Conversions to native C++ numeric types return `ultranum::ConversionResult<T>`. Check `was_truncated()`/`exact()` before trusting the value; out-of-range integral exports saturate to the target limits, and fractional `Numbar` exports truncate toward zero.

```cpp
auto small = ultranum::BigInt("42").to_integral<int>();
auto clipped = ultranum::BigInt("999999999999999999999999").to_integral<int>();
if (clipped.was_truncated()) {
    // warn the caller or choose a wider/exact representation
}
```

For lossless movement of very large integers through standard containers, use decimal digit vectors. A leading `-1` marker can preserve a negative sign.

```cpp
std::vector<int> digits = {-1, 9, 8, 7, 6, 5};
ultranum::BigInt huge(digits);
std::vector<int> round_trip = huge.to_decimal_digits(true);
```

### Optional third-party integration

Third-party numeric types are supported without adding a required dependency. Use `from_third_party()` for types that expose `to_string()` or `str()`, and `to_third_party<T>()` for targets constructible from `std::string`.

```cpp
// boost::multiprecision::cpp_int and similar types can be bridged this way
// when their string conversion APIs are available.
auto n = ultranum::Numbar::from_third_party(custom_number);
auto exported = n.to_third_party<CustomNumber>();
```

### Operators

`BigInt` and `Numbar` support the common arithmetic operator family: `+`, `-`, `*`, `/`, `%`, compound assignments, unary plus/minus, pre/post increment and decrement, and comparisons. `Numbar` modulo follows truncation-toward-zero quotient semantics (`lhs - rhs * trunc(lhs / rhs)`) and returns `NaN` for undefined special-value cases.
