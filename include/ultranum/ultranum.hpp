#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ultranum {

class BigInt {
public:
    BigInt() = default;
    BigInt(long long value) { *this = value; }
    explicit BigInt(std::string_view text) { read(text); }

    BigInt& operator=(long long value) {
        negative_ = value < 0;
        digits_.clear();
        unsigned long long magnitude = negative_
            ? static_cast<unsigned long long>(-(value + 1)) + 1ULL
            : static_cast<unsigned long long>(value);
        while (magnitude != 0) {
            digits_.push_back(static_cast<std::uint32_t>(magnitude % base));
            magnitude /= base;
        }
        return *this;
    }

    [[nodiscard]] bool is_zero() const { return digits_.empty(); }
    [[nodiscard]] bool is_negative() const { return negative_ && !is_zero(); }

    [[nodiscard]] std::string to_string() const {
        if (is_zero()) {
            return "0";
        }
        std::ostringstream out;
        if (is_negative()) {
            out << '-';
        }
        out << digits_.back();
        for (std::size_t i = digits_.size() - 1; i-- > 0;) {
            out << std::setw(base_digits) << std::setfill('0') << digits_[i];
        }
        return out.str();
    }

    void read(std::string_view text) {
        digits_.clear();
        negative_ = false;
        std::size_t pos = 0;
        while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) {
            ++pos;
        }
        if (pos < text.size() && (text[pos] == '-' || text[pos] == '+')) {
            negative_ = text[pos] == '-';
            ++pos;
        }
        std::size_t end = text.size();
        while (end > pos && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
            --end;
        }
        if (pos == end) {
            throw std::invalid_argument("BigInt: empty integer literal");
        }
        for (std::size_t i = end; i > pos;) {
            std::size_t start = (i >= pos + base_digits) ? i - base_digits : pos;
            std::uint32_t block = 0;
            for (std::size_t j = start; j < i; ++j) {
                if (!std::isdigit(static_cast<unsigned char>(text[j]))) {
                    throw std::invalid_argument("BigInt: invalid integer literal");
                }
                block = block * 10U + static_cast<std::uint32_t>(text[j] - '0');
            }
            digits_.push_back(block);
            i = start;
        }
        trim();
    }

    friend int compare_abs(const BigInt& lhs, const BigInt& rhs) {
        if (lhs.digits_.size() != rhs.digits_.size()) {
            return lhs.digits_.size() < rhs.digits_.size() ? -1 : 1;
        }
        for (std::size_t i = lhs.digits_.size(); i-- > 0;) {
            if (lhs.digits_[i] != rhs.digits_[i]) {
                return lhs.digits_[i] < rhs.digits_[i] ? -1 : 1;
            }
        }
        return 0;
    }

    friend bool operator<(const BigInt& lhs, const BigInt& rhs) {
        if (lhs.is_negative() != rhs.is_negative()) {
            return lhs.is_negative();
        }
        int cmp = compare_abs(lhs, rhs);
        return lhs.is_negative() ? cmp > 0 : cmp < 0;
    }
    friend bool operator==(const BigInt& lhs, const BigInt& rhs) {
        return lhs.negative_ == rhs.negative_ && lhs.digits_ == rhs.digits_;
    }
    friend bool operator!=(const BigInt& lhs, const BigInt& rhs) { return !(lhs == rhs); }
    friend bool operator>(const BigInt& lhs, const BigInt& rhs) { return rhs < lhs; }
    friend bool operator<=(const BigInt& lhs, const BigInt& rhs) { return !(rhs < lhs); }
    friend bool operator>=(const BigInt& lhs, const BigInt& rhs) { return !(lhs < rhs); }

    BigInt operator-() const {
        BigInt result(*this);
        if (!result.is_zero()) {
            result.negative_ = !result.negative_;
        }
        return result;
    }

    BigInt& operator+=(const BigInt& other) {
        if (is_negative() == other.is_negative()) {
            add_abs(other);
        } else if (compare_abs(*this, other) >= 0) {
            sub_abs(other);
        } else {
            BigInt tmp(other);
            tmp.sub_abs(*this);
            *this = std::move(tmp);
        }
        trim();
        return *this;
    }

    BigInt& operator-=(const BigInt& other) {
        return *this += -other;
    }

    BigInt& operator*=(const BigInt& other) {
        if (is_zero() || other.is_zero()) {
            *this = 0;
            return *this;
        }
        std::vector<std::uint32_t> product(digits_.size() + other.digits_.size(), 0);
        for (std::size_t i = 0; i < digits_.size(); ++i) {
            std::uint64_t carry = 0;
            for (std::size_t j = 0; j < other.digits_.size() || carry != 0; ++j) {
                std::uint64_t current = product[i + j] + carry;
                if (j < other.digits_.size()) {
                    current += static_cast<std::uint64_t>(digits_[i]) * other.digits_[j];
                }
                product[i + j] = static_cast<std::uint32_t>(current % base);
                carry = current / base;
            }
        }
        digits_ = std::move(product);
        negative_ = is_negative() != other.is_negative();
        trim();
        return *this;
    }

    BigInt& operator*=(std::uint32_t value) {
        if (is_zero() || value == 0) {
            *this = 0;
            return *this;
        }
        std::uint64_t carry = 0;
        for (auto& digit : digits_) {
            std::uint64_t current = static_cast<std::uint64_t>(digit) * value + carry;
            digit = static_cast<std::uint32_t>(current % base);
            carry = current / base;
        }
        while (carry != 0) {
            digits_.push_back(static_cast<std::uint32_t>(carry % base));
            carry /= base;
        }
        return *this;
    }

    BigInt& operator/=(std::uint32_t value) {
        if (value == 0) {
            throw std::domain_error("BigInt: division by zero");
        }
        std::uint64_t carry = 0;
        for (std::size_t i = digits_.size(); i-- > 0;) {
            std::uint64_t current = digits_[i] + carry * base;
            digits_[i] = static_cast<std::uint32_t>(current / value);
            carry = current % value;
        }
        trim();
        return *this;
    }

    friend BigInt operator+(BigInt lhs, const BigInt& rhs) { return lhs += rhs; }
    friend BigInt operator-(BigInt lhs, const BigInt& rhs) { return lhs -= rhs; }
    friend BigInt operator*(BigInt lhs, const BigInt& rhs) { return lhs *= rhs; }
    friend BigInt operator*(BigInt lhs, std::uint32_t rhs) { return lhs *= rhs; }
    friend BigInt operator*(std::uint32_t lhs, BigInt rhs) { return rhs *= lhs; }
    friend BigInt operator/(BigInt lhs, std::uint32_t rhs) { return lhs /= rhs; }

    friend std::pair<BigInt, BigInt> divmod(const BigInt& numerator, const BigInt& denominator) {
        if (denominator.is_zero()) {
            throw std::domain_error("BigInt: division by zero");
        }
        BigInt a = abs(numerator);
        BigInt b = abs(denominator);
        if (compare_abs(a, b) < 0) {
            BigInt remainder = numerator;
            return {BigInt(0), remainder};
        }
        std::uint32_t norm = static_cast<std::uint32_t>(base / (static_cast<std::uint64_t>(b.digits_.back()) + 1ULL));
        a *= norm;
        b *= norm;
        BigInt quotient;
        BigInt remainder;
        quotient.digits_.assign(a.digits_.size(), 0);
        for (std::size_t i = a.digits_.size(); i-- > 0;) {
            remainder.shift_base_left();
            remainder.digits_[0] = a.digits_[i];
            remainder.trim();
            std::uint64_t s1 = remainder.digits_.size() <= b.digits_.size() ? 0 : remainder.digits_[b.digits_.size()];
            std::uint64_t s2 = remainder.digits_.size() < b.digits_.size() ? 0 : remainder.digits_[b.digits_.size() - 1];
            std::uint64_t guess = (base * s1 + s2) / b.digits_.back();
            if (guess >= base) {
                guess = base - 1;
            }
            BigInt candidate = b * static_cast<std::uint32_t>(guess);
            while (remainder < candidate) {
                --guess;
                candidate -= b;
            }
            remainder -= candidate;
            quotient.digits_[i] = static_cast<std::uint32_t>(guess);
        }
        quotient.negative_ = numerator.is_negative() != denominator.is_negative();
        remainder.negative_ = numerator.is_negative();
        quotient.trim();
        remainder /= norm;
        remainder.trim();
        return {quotient, remainder};
    }

    friend BigInt operator/(const BigInt& lhs, const BigInt& rhs) { return divmod(lhs, rhs).first; }
    friend BigInt operator%(const BigInt& lhs, const BigInt& rhs) { return divmod(lhs, rhs).second; }

    static BigInt abs(BigInt value) {
        value.negative_ = false;
        return value;
    }

private:
    static constexpr std::uint32_t base = 1000000000U;
    static constexpr int base_digits = 9;

    std::vector<std::uint32_t> digits_;
    bool negative_ = false;

    void trim() {
        while (!digits_.empty() && digits_.back() == 0) {
            digits_.pop_back();
        }
        if (digits_.empty()) {
            negative_ = false;
        }
    }

    void add_abs(const BigInt& other) {
        std::uint64_t carry = 0;
        if (digits_.size() < other.digits_.size()) {
            digits_.resize(other.digits_.size(), 0);
        }
        for (std::size_t i = 0; i < digits_.size(); ++i) {
            std::uint64_t current = carry + digits_[i] + (i < other.digits_.size() ? other.digits_[i] : 0ULL);
            digits_[i] = static_cast<std::uint32_t>(current % base);
            carry = current / base;
        }
        if (carry != 0) {
            digits_.push_back(static_cast<std::uint32_t>(carry));
        }
    }

    void sub_abs(const BigInt& other) {
        std::int64_t carry = 0;
        for (std::size_t i = 0; i < other.digits_.size() || carry != 0; ++i) {
            std::int64_t current = static_cast<std::int64_t>(digits_[i]) - carry -
                (i < other.digits_.size() ? other.digits_[i] : 0);
            carry = 0;
            if (current < 0) {
                current += base;
                carry = 1;
            }
            digits_[i] = static_cast<std::uint32_t>(current);
        }
    }

    void shift_base_left() {
        if (digits_.empty()) {
            digits_.push_back(0);
        } else {
            digits_.insert(digits_.begin(), 0);
        }
    }
};

inline BigInt abs(BigInt value) {
    return BigInt::abs(std::move(value));
}

inline BigInt gcd(BigInt a, BigInt b) {
    a = abs(std::move(a));
    b = abs(std::move(b));
    while (!b.is_zero()) {
        BigInt r = a % b;
        a = std::move(b);
        b = std::move(r);
    }
    return a;
}

inline BigInt pow10(std::size_t exponent) {
    BigInt result(1);
    while (exponent >= 9) {
        result *= 1000000000U;
        exponent -= 9;
    }
    static constexpr std::uint32_t powers[] = {1U, 10U, 100U, 1000U, 10000U, 100000U, 1000000U, 10000000U, 100000000U};
    result *= powers[exponent];
    return result;
}

class Numbar {
public:
    enum class Kind {
        finite,
        positive_infinity,
        negative_infinity,
        nan
    };

    Numbar() : numerator_(0), denominator_(1) {}
    Numbar(long long value) : numerator_(value), denominator_(1) {}
    Numbar(BigInt numerator, BigInt denominator = BigInt(1))
        : numerator_(std::move(numerator)), denominator_(std::move(denominator)) {
        normalize();
    }
    explicit Numbar(std::string_view text) { parse(text); }

    [[nodiscard]] static Numbar infinity(int sign = 1) {
        Numbar value;
        value.kind_ = sign < 0 ? Kind::negative_infinity : Kind::positive_infinity;
        return value;
    }

    [[nodiscard]] static Numbar nan() {
        Numbar value;
        value.kind_ = Kind::nan;
        return value;
    }

    [[nodiscard]] bool is_finite() const { return kind_ == Kind::finite; }
    [[nodiscard]] bool is_infinite() const { return kind_ == Kind::positive_infinity || kind_ == Kind::negative_infinity; }
    [[nodiscard]] bool is_nan() const { return kind_ == Kind::nan; }
    [[nodiscard]] bool is_zero() const { return is_finite() && numerator_.is_zero(); }
    [[nodiscard]] bool is_negative() const {
        return kind_ == Kind::negative_infinity || (is_finite() && numerator_.is_negative());
    }

    [[nodiscard]] const BigInt& numerator() const {
        ensure_finite("Numbar::numerator");
        return numerator_;
    }

    [[nodiscard]] const BigInt& denominator() const {
        ensure_finite("Numbar::denominator");
        return denominator_;
    }

    [[nodiscard]] std::string to_string(std::size_t max_fraction_digits = 50, bool trim_trailing_zeros = true) const {
        if (kind_ == Kind::positive_infinity) {
            return "Infinity";
        }
        if (kind_ == Kind::negative_infinity) {
            return "-Infinity";
        }
        if (kind_ == Kind::nan) {
            return "NaN";
        }

        BigInt integer = abs(numerator_) / denominator_;
        BigInt remainder = abs(numerator_) % denominator_;
        std::string result = numerator_.is_negative() && (!integer.is_zero() || !remainder.is_zero()) ? "-" : "";
        result += integer.to_string();
        if (!remainder.is_zero() && max_fraction_digits > 0) {
            result += '.';
            for (std::size_t i = 0; i < max_fraction_digits && !remainder.is_zero(); ++i) {
                remainder *= 10U;
                auto [digit, next_remainder] = divmod(remainder, denominator_);
                result += digit.to_string();
                remainder = std::move(next_remainder);
            }
            if (trim_trailing_zeros) {
                while (!result.empty() && result.back() == '0') {
                    result.pop_back();
                }
                if (!result.empty() && result.back() == '.') {
                    result.pop_back();
                }
            }
        }
        return result;
    }

    [[nodiscard]] std::string to_fraction_string() const {
        if (!is_finite()) {
            return to_string();
        }
        if (denominator_ == BigInt(1)) {
            return numerator_.to_string();
        }
        return numerator_.to_string() + "/" + denominator_.to_string();
    }

    friend Numbar operator+(const Numbar& lhs, const Numbar& rhs) {
        if (lhs.is_nan() || rhs.is_nan()) {
            return nan();
        }
        if (lhs.is_infinite() || rhs.is_infinite()) {
            if (lhs.is_infinite() && rhs.is_infinite() && lhs.kind_ != rhs.kind_) {
                return nan();
            }
            return lhs.is_infinite() ? lhs : rhs;
        }
        return Numbar(lhs.numerator_ * rhs.denominator_ + rhs.numerator_ * lhs.denominator_,
                      lhs.denominator_ * rhs.denominator_);
    }

    friend Numbar operator-(const Numbar& lhs, const Numbar& rhs) {
        return lhs + -rhs;
    }

    friend Numbar operator*(const Numbar& lhs, const Numbar& rhs) {
        if (lhs.is_nan() || rhs.is_nan()) {
            return nan();
        }
        if ((lhs.is_infinite() && rhs.is_zero()) || (rhs.is_infinite() && lhs.is_zero())) {
            return nan();
        }
        if (lhs.is_infinite() || rhs.is_infinite()) {
            return infinity(lhs.sign() * rhs.sign());
        }
        return Numbar(lhs.numerator_ * rhs.numerator_, lhs.denominator_ * rhs.denominator_);
    }

    friend Numbar operator/(const Numbar& lhs, const Numbar& rhs) {
        if (lhs.is_nan() || rhs.is_nan()) {
            return nan();
        }
        if (lhs.is_infinite() && rhs.is_infinite()) {
            return nan();
        }
        if (rhs.is_zero()) {
            return lhs.is_zero() ? nan() : infinity(lhs.sign());
        }
        if (lhs.is_infinite()) {
            return infinity(lhs.sign() * rhs.sign());
        }
        if (rhs.is_infinite()) {
            return Numbar(0);
        }
        return Numbar(lhs.numerator_ * rhs.denominator_, lhs.denominator_ * rhs.numerator_);
    }

    Numbar& operator+=(const Numbar& other) { return *this = *this + other; }
    Numbar& operator-=(const Numbar& other) { return *this = *this - other; }
    Numbar& operator*=(const Numbar& other) { return *this = *this * other; }
    Numbar& operator/=(const Numbar& other) { return *this = *this / other; }

    friend Numbar operator-(const Numbar& value) {
        if (value.kind_ == Kind::positive_infinity) {
            return infinity(-1);
        }
        if (value.kind_ == Kind::negative_infinity) {
            return infinity(1);
        }
        if (value.kind_ == Kind::nan) {
            return nan();
        }
        return Numbar(-value.numerator_, value.denominator_);
    }

    friend bool operator==(const Numbar& lhs, const Numbar& rhs) {
        if (lhs.is_nan() || rhs.is_nan()) {
            return false;
        }
        if (lhs.kind_ != rhs.kind_) {
            return false;
        }
        if (!lhs.is_finite()) {
            return true;
        }
        return lhs.numerator_ == rhs.numerator_ && lhs.denominator_ == rhs.denominator_;
    }

    friend bool operator!=(const Numbar& lhs, const Numbar& rhs) { return !(lhs == rhs); }

    friend bool operator<(const Numbar& lhs, const Numbar& rhs) {
        if (lhs.is_nan() || rhs.is_nan()) {
            return false;
        }
        if (lhs.kind_ == rhs.kind_) {
            if (!lhs.is_finite()) {
                return false;
            }
            return lhs.numerator_ * rhs.denominator_ < rhs.numerator_ * lhs.denominator_;
        }
        if (lhs.kind_ == Kind::negative_infinity || rhs.kind_ == Kind::positive_infinity) {
            return true;
        }
        if (lhs.kind_ == Kind::positive_infinity || rhs.kind_ == Kind::negative_infinity) {
            return false;
        }
        return lhs.is_finite() && lhs.numerator_.is_negative();
    }

    friend bool operator>(const Numbar& lhs, const Numbar& rhs) { return rhs < lhs; }
    friend bool operator<=(const Numbar& lhs, const Numbar& rhs) {
        return !(lhs.is_nan() || rhs.is_nan()) && !(rhs < lhs);
    }
    friend bool operator>=(const Numbar& lhs, const Numbar& rhs) {
        return !(lhs.is_nan() || rhs.is_nan()) && !(lhs < rhs);
    }

private:
    Kind kind_ = Kind::finite;
    BigInt numerator_;
    BigInt denominator_;

    [[nodiscard]] int sign() const {
        if (kind_ == Kind::negative_infinity) {
            return -1;
        }
        if (kind_ == Kind::positive_infinity) {
            return 1;
        }
        if (numerator_.is_zero()) {
            return 0;
        }
        return numerator_.is_negative() ? -1 : 1;
    }

    void ensure_finite(const char* function_name) const {
        if (!is_finite()) {
            throw std::domain_error(std::string(function_name) + ": special value has no finite numerator/denominator");
        }
    }

    void normalize() {
        kind_ = Kind::finite;
        if (denominator_.is_zero()) {
            if (numerator_.is_zero()) {
                kind_ = Kind::nan;
            } else {
                kind_ = numerator_.is_negative() ? Kind::negative_infinity : Kind::positive_infinity;
            }
            numerator_ = 0;
            denominator_ = 1;
            return;
        }
        if (denominator_.is_negative()) {
            numerator_ = -numerator_;
            denominator_ = -denominator_;
        }
        if (numerator_.is_zero()) {
            denominator_ = 1;
            return;
        }
        BigInt divisor = gcd(numerator_, denominator_);
        numerator_ = numerator_ / divisor;
        denominator_ = denominator_ / divisor;
    }

    static std::string lowercase_ascii(std::string_view text) {
        std::string out;
        out.reserve(text.size());
        for (char ch : text) {
            out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        }
        return out;
    }

    static std::string compact_digits(std::string_view text, std::size_t begin, std::size_t end) {
        std::string out;
        out.reserve(end - begin);
        for (std::size_t i = begin; i < end; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
                throw std::invalid_argument("Numbar: invalid decimal literal");
            }
            out.push_back(text[i]);
        }
        return out;
    }

    void parse(std::string_view source) {
        kind_ = Kind::finite;
        std::size_t begin = 0;
        while (begin < source.size() && std::isspace(static_cast<unsigned char>(source[begin]))) {
            ++begin;
        }
        std::size_t end = source.size();
        while (end > begin && std::isspace(static_cast<unsigned char>(source[end - 1]))) {
            --end;
        }
        if (begin == end) {
            throw std::invalid_argument("Numbar: empty numeric literal");
        }

        std::string token = lowercase_ascii(source.substr(begin, end - begin));
        if (token == "inf" || token == "+inf" || token == "infinity" || token == "+infinity") {
            *this = infinity(1);
            return;
        }
        if (token == "-inf" || token == "-infinity") {
            *this = infinity(-1);
            return;
        }
        if (token == "nan" || token == "+nan" || token == "-nan") {
            *this = nan();
            return;
        }

        bool negative = false;
        if (source[begin] == '-' || source[begin] == '+') {
            negative = source[begin] == '-';
            ++begin;
        }
        std::size_t exp_pos = end;
        for (std::size_t i = begin; i < end; ++i) {
            if (source[i] == 'e' || source[i] == 'E') {
                exp_pos = i;
                break;
            }
        }
        long long exponent = 0;
        if (exp_pos != end) {
            std::string exp_text(source.substr(exp_pos + 1, end - exp_pos - 1));
            if (exp_text.empty()) {
                throw std::invalid_argument("Numbar: invalid exponent");
            }
            std::size_t parsed = 0;
            exponent = std::stoll(exp_text, &parsed);
            if (parsed != exp_text.size()) {
                throw std::invalid_argument("Numbar: invalid exponent");
            }
            end = exp_pos;
        }
        std::size_t dot = end;
        for (std::size_t i = begin; i < end; ++i) {
            if (source[i] == '.') {
                if (dot != end) {
                    throw std::invalid_argument("Numbar: multiple decimal points");
                }
                dot = i;
            }
        }
        std::string integer = compact_digits(source, begin, dot == end ? end : dot);
        std::string fraction = dot == end ? std::string() : compact_digits(source, dot + 1, end);
        if (integer.empty() && fraction.empty()) {
            throw std::invalid_argument("Numbar: missing digits");
        }
        std::string digits = integer + fraction;
        std::size_t first_non_zero = digits.find_first_not_of('0');
        if (first_non_zero == std::string::npos) {
            numerator_ = 0;
            denominator_ = 1;
            return;
        }
        digits.erase(0, first_non_zero);
        long long scale = static_cast<long long>(fraction.size()) - exponent;
        numerator_ = BigInt(digits);
        if (negative) {
            numerator_ = -numerator_;
        }
        if (scale <= 0) {
            numerator_ *= pow10(static_cast<std::size_t>(-scale));
            denominator_ = 1;
        } else {
            denominator_ = pow10(static_cast<std::size_t>(scale));
        }
        normalize();
    }
};

using Number = Numbar;

inline std::ostream& operator<<(std::ostream& os, const BigInt& value) {
    return os << value.to_string();
}

inline std::ostream& operator<<(std::ostream& os, const Numbar& value) {
    return os << value.to_string();
}

using Integer = BigInt;

} // namespace ultranum
