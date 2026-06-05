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
