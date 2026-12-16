#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class BigInt {
public:
    BigInt() : digits_{0}, negative_(false) {}

    explicit BigInt(const std::string& value) : digits_{0}, negative_(false) {
        if (value.empty()) {
            throw std::invalid_argument("So khong duoc de trong.");
        }

        std::size_t firstDigit = 0;
        if (value[0] == '-' || value[0] == '+') {
            negative_ = value[0] == '-';
            firstDigit = 1;
        }
        if (firstDigit == value.size()) {
            throw std::invalid_argument("So khong hop le.");
        }
        for (std::size_t i = firstDigit; i < value.size(); ++i) {
            if (value[i] < '0' || value[i] > '9') {
                throw std::invalid_argument(
                    "So chi duoc chua chu so va dau + hoac -.");
            }
        }

        digits_.clear();
        for (std::size_t end = value.size(); end > firstDigit;) {
            const std::size_t begin =
                end - firstDigit > 9 ? end - 9 : firstDigit;
            digits_.push_back(std::stoi(value.substr(begin, end - begin)));
            end = begin;
        }
        normalize();
    }

    friend BigInt operator+(const BigInt& left, const BigInt& right) {
        if (left.negative_ == right.negative_) {
            BigInt result = addAbsolute(left, right);
            result.negative_ = left.negative_;
            result.normalize();
            return result;
        }

        const int comparison = compareAbsolute(left, right);
        if (comparison == 0) {
            return BigInt();
        }
        if (comparison > 0) {
            BigInt result = subtractAbsolute(left, right);
            result.negative_ = left.negative_;
            result.normalize();
            return result;
        }

        BigInt result = subtractAbsolute(right, left);
        result.negative_ = right.negative_;
        result.normalize();
        return result;
    }

    friend BigInt operator-(const BigInt& left, const BigInt& right) {
        BigInt opposite = right;
        if (!opposite.isZero()) {
            opposite.negative_ = !opposite.negative_;
        }
        return left + opposite;
    }

    friend BigInt operator*(const BigInt& left, const BigInt& right) {
        BigInt result = multiplyAbsoluteKaratsuba(left, right);
        result.negative_ = left.negative_ != right.negative_;
        result.normalize();
        return result;
    }

    friend BigInt operator/(const BigInt& left, const BigInt& right) {
        return divmod(left, right).first;
    }

    friend BigInt operator%(const BigInt& left, const BigInt& right) {
        return divmod(left, right).second;
    }

    friend bool operator==(const BigInt& left, const BigInt& right) {
        return left.negative_ == right.negative_ &&
               left.digits_ == right.digits_;
    }

    friend bool operator!=(const BigInt& left, const BigInt& right) {
        return !(left == right);
    }

    friend bool operator<(const BigInt& left, const BigInt& right) {
        if (left.negative_ != right.negative_) {
            return left.negative_;
        }
        const int comparison = compareAbsolute(left, right);
        return left.negative_ ? comparison > 0 : comparison < 0;
    }

    friend bool operator>(const BigInt& left, const BigInt& right) {
        return right < left;
    }

    friend bool operator<=(const BigInt& left, const BigInt& right) {
        return !(right < left);
    }

    friend bool operator>=(const BigInt& left, const BigInt& right) {
        return !(left < right);
    }

    friend std::ostream& operator<<(std::ostream& output, const BigInt& value) {
        if (value.negative_) {
            output << '-';
        }
        output << value.digits_.back();
        for (std::size_t i = value.digits_.size() - 1; i > 0; --i) {
            const std::string part = std::to_string(value.digits_[i - 1]);
            output << std::string(9 - part.size(), '0') << part;
        }
        return output;
    }

    static BigInt power(BigInt base, BigInt exponent) {
        if (exponent.negative_) {
            throw std::invalid_argument("So mu phai khong am.");
        }

        BigInt result("1");
        while (!exponent.isZero()) {
            if (exponent.isOdd()) {
                result = result * base;
            }
            exponent.divideBySmall(2);
            if (!exponent.isZero()) {
                base = base * base;
            }
        }
        return result;
    }

    static BigInt modularPower(BigInt base, BigInt exponent,
                               const BigInt& modulus) {
        if (exponent.negative_) {
            throw std::invalid_argument("So mu phai khong am.");
        }
        if (modulus.negative_ || modulus.isZero()) {
            throw std::invalid_argument("So modulo phai la so nguyen duong.");
        }

        base = base % modulus;
        if (base.negative_) {
            base = base + modulus;
        }
        BigInt result = BigInt("1") % modulus;
        while (!exponent.isZero()) {
            if (exponent.isOdd()) {
                result = (result * base) % modulus;
            }
            exponent.divideBySmall(2);
            if (!exponent.isZero()) {
                base = (base * base) % modulus;
            }
        }
        return result;
    }

    static std::pair<double, double> benchmarkMultiplication(
        const BigInt& left, const BigInt& right) {
        const auto schoolStart = std::chrono::steady_clock::now();
        const BigInt schoolResult = multiplyAbsoluteSchoolbook(left, right);
        const auto schoolEnd = std::chrono::steady_clock::now();

        const auto karatsubaStart = std::chrono::steady_clock::now();
        const BigInt karatsubaResult = multiplyAbsoluteKaratsuba(left, right);
        const auto karatsubaEnd = std::chrono::steady_clock::now();

        if (schoolResult != karatsubaResult) {
            throw std::runtime_error(
                "Hai thuat toan nhan cho ket qua khong khop.");
        }

        const double schoolMilliseconds =
            std::chrono::duration<double, std::milli>(schoolEnd - schoolStart)
                .count();
        const double karatsubaMilliseconds =
            std::chrono::duration<double, std::milli>(
                karatsubaEnd - karatsubaStart)
                .count();
        return {schoolMilliseconds, karatsubaMilliseconds};
    }

private:
    static constexpr int BASE = 1000000000;
    static constexpr std::size_t KARATSUBA_THRESHOLD = 32;

    std::vector<int> digits_;
    bool negative_;

    bool isZero() const {
        return digits_.size() == 1 && digits_[0] == 0;
    }

    bool isOdd() const {
        return digits_[0] % 2 != 0;
    }

    void normalize() {
        while (digits_.size() > 1 && digits_.back() == 0) {
            digits_.pop_back();
        }
        if (isZero()) {
            negative_ = false;
        }
    }

    void divideBySmall(int divisor) {
        long long remainder = 0;
        for (std::size_t i = digits_.size(); i > 0; --i) {
            const long long current = remainder * BASE + digits_[i - 1];
            digits_[i - 1] = static_cast<int>(current / divisor);
            remainder = current % divisor;
        }
        normalize();
    }

    void shiftBaseAndAdd(int digit) {
        if (isZero()) {
            digits_[0] = digit;
        } else {
            digits_.insert(digits_.begin(), digit);
        }
        normalize();
    }

    static int compareAbsolute(const BigInt& left, const BigInt& right) {
        if (left.digits_.size() != right.digits_.size()) {
            return left.digits_.size() < right.digits_.size() ? -1 : 1;
        }
        for (std::size_t i = left.digits_.size(); i > 0; --i) {
            if (left.digits_[i - 1] != right.digits_[i - 1]) {
                return left.digits_[i - 1] < right.digits_[i - 1] ? -1 : 1;
            }
        }
        return 0;
    }

    static BigInt addAbsolute(const BigInt& left, const BigInt& right) {
        BigInt result;
        result.digits_.clear();
        const std::size_t count =
            std::max(left.digits_.size(), right.digits_.size());
        long long carry = 0;

        for (std::size_t i = 0; i < count; ++i) {
            long long sum = carry;
            if (i < left.digits_.size()) {
                sum += left.digits_[i];
            }
            if (i < right.digits_.size()) {
                sum += right.digits_[i];
            }
            result.digits_.push_back(static_cast<int>(sum % BASE));
            carry = sum / BASE;
        }
        if (carry != 0) {
            result.digits_.push_back(static_cast<int>(carry));
        }
        return result;
    }

    static BigInt subtractAbsolute(const BigInt& larger,
                                   const BigInt& smaller) {
        BigInt result;
        result.digits_.clear();
        long long borrow = 0;

        for (std::size_t i = 0; i < larger.digits_.size(); ++i) {
            long long difference =
                static_cast<long long>(larger.digits_[i]) - borrow;
            if (i < smaller.digits_.size()) {
                difference -= smaller.digits_[i];
            }
            if (difference < 0) {
                difference += BASE;
                borrow = 1;
            } else {
                borrow = 0;
            }
            result.digits_.push_back(static_cast<int>(difference));
        }
        result.normalize();
        return result;
    }

    static BigInt multiplyBySmall(const BigInt& value, long long multiplier) {
        BigInt result;
        result.digits_.clear();
        long long carry = 0;
        for (int digit : value.digits_) {
            const long long current =
                static_cast<long long>(digit) * multiplier + carry;
            result.digits_.push_back(static_cast<int>(current % BASE));
            carry = current / BASE;
        }
        while (carry > 0) {
            result.digits_.push_back(static_cast<int>(carry % BASE));
            carry /= BASE;
        }
        result.normalize();
        return result;
    }

    static std::pair<BigInt, BigInt> divmod(const BigInt& dividend,
                                            const BigInt& divisor) {
        if (divisor.isZero()) {
            throw std::invalid_argument("Khong the chia cho 0.");
        }

        BigInt left = dividend;
        BigInt right = divisor;
        left.negative_ = false;
        right.negative_ = false;

        BigInt quotient;
        quotient.digits_.assign(left.digits_.size(), 0);
        BigInt remainder;
        for (std::size_t i = left.digits_.size(); i > 0; --i) {
            remainder.shiftBaseAndAdd(left.digits_[i - 1]);

            int low = 0;
            int high = BASE - 1;
            int best = 0;
            while (low <= high) {
                const int middle = low + (high - low) / 2;
                const BigInt product =
                    multiplyBySmall(right, static_cast<long long>(middle));
                if (compareAbsolute(product, remainder) <= 0) {
                    best = middle;
                    low = middle + 1;
                } else {
                    high = middle - 1;
                }
            }
            quotient.digits_[i - 1] = best;
            if (best != 0) {
                remainder = subtractAbsolute(
                    remainder,
                    multiplyBySmall(right, static_cast<long long>(best)));
            }
        }

        quotient.negative_ =
            dividend.negative_ != divisor.negative_;
        remainder.negative_ = dividend.negative_;
        quotient.normalize();
        remainder.normalize();
        return {quotient, remainder};
    }

    static BigInt slice(const BigInt& value, std::size_t begin,
                        std::size_t end) {
        BigInt result;
        result.digits_.clear();
        if (begin < value.digits_.size()) {
            end = std::min(end, value.digits_.size());
            result.digits_.assign(value.digits_.begin() + begin,
                                  value.digits_.begin() + end);
        }
        if (result.digits_.empty()) {
            result.digits_.push_back(0);
        }
        result.normalize();
        return result;
    }

    static BigInt shifted(const BigInt& value, std::size_t places) {
        if (value.isZero()) {
            return value;
        }
        BigInt result = value;
        result.digits_.insert(result.digits_.begin(), places, 0);
        return result;
    }

    static BigInt multiplyAbsoluteSchoolbook(const BigInt& left,
                                            const BigInt& right) {
        BigInt result;
        result.digits_.assign(left.digits_.size() + right.digits_.size(), 0);

        for (std::size_t i = 0; i < left.digits_.size(); ++i) {
            long long carry = 0;
            std::size_t j = 0;
            for (; j < right.digits_.size(); ++j) {
                const long long current =
                    result.digits_[i + j] +
                    static_cast<long long>(left.digits_[i]) *
                        right.digits_[j] +
                    carry;
                result.digits_[i + j] =
                    static_cast<int>(current % BASE);
                carry = current / BASE;
            }

            std::size_t position = i + j;
            while (carry > 0) {
                if (position == result.digits_.size()) {
                    result.digits_.push_back(0);
                }
                const long long current = result.digits_[position] + carry;
                result.digits_[position] =
                    static_cast<int>(current % BASE);
                carry = current / BASE;
                ++position;
            }
        }
        result.normalize();
        return result;
    }

    static BigInt multiplyAbsoluteKaratsuba(const BigInt& left,
                                            const BigInt& right) {
        if (std::min(left.digits_.size(), right.digits_.size()) <
            KARATSUBA_THRESHOLD) {
            return multiplyAbsoluteSchoolbook(left, right);
        }

        const std::size_t middle =
            std::max(left.digits_.size(), right.digits_.size()) / 2;
        const BigInt leftLow = slice(left, 0, middle);
        const BigInt leftHigh = slice(left, middle, left.digits_.size());
        const BigInt rightLow = slice(right, 0, middle);
        const BigInt rightHigh = slice(right, middle, right.digits_.size());

        const BigInt lowProduct =
            multiplyAbsoluteKaratsuba(leftLow, rightLow);
        const BigInt highProduct =
            multiplyAbsoluteKaratsuba(leftHigh, rightHigh);
        const BigInt middleProduct = multiplyAbsoluteKaratsuba(
            leftLow + leftHigh, rightLow + rightHigh);
        const BigInt crossProduct =
            middleProduct - lowProduct - highProduct;

        return lowProduct + shifted(crossProduct, middle) +
               shifted(highProduct, middle * 2);
    }
};

static std::string makeBenchmarkNumber(std::size_t digitCount, int seed) {
    std::string value(digitCount, '0');
    value[0] = static_cast<char>('1' + seed % 9);
    for (std::size_t i = 1; i < digitCount; ++i) {
        value[i] = static_cast<char>('0' + (i * 7 + seed * 3) % 10);
    }
    return value;
}

int main() {
    std::cout << "Chuong trinh xu ly so nguyen lon\n";

    while (true) {
        std::cout << "\n1. Cong\n2. Tru\n3. Nhan\n4. Chia\n5. Chia lay du"
                     "\n6. Luy thua\n7. Luy thua modulo\n8. So sanh"
                     "\n9. So sanh toc do nhan\n0. Thoat\nChon: ";
        int choice;
        if (!(std::cin >> choice)) {
            std::cerr << "Lua chon khong hop le.\n";
            return 1;
        }
        if (choice == 0) {
            break;
        }
        if (choice < 1 || choice > 9) {
            std::cout << "Vui long chon tu 0 den 9.\n";
            continue;
        }

        try {
            if (choice == 9) {
                int digitCount;
                std::cout << "Nhap so chu so can kiem thu (1-20000): ";
                if (!(std::cin >> digitCount)) {
                    std::cerr << "Khong doc duoc so chu so.\n";
                    return 1;
                }
                if (digitCount < 1 || digitCount > 20000) {
                    throw std::invalid_argument(
                        "So chu so kiem thu phai tu 1 den 20000.");
                }
                const BigInt a(makeBenchmarkNumber(digitCount, 1));
                const BigInt b(makeBenchmarkNumber(digitCount, 2));
                const std::pair<double, double> times =
                    BigInt::benchmarkMultiplication(a, b);
                std::cout << "Nhan thong thuong: " << times.first << " ms\n"
                          << "Karatsuba: " << times.second << " ms\n";
                continue;
            }

            std::string first, second;
            std::cout << "Nhap so thu nhat: ";
            if (!(std::cin >> first)) {
                std::cerr << "Khong doc duoc so thu nhat.\n";
                return 1;
            }
            std::cout << "Nhap so thu hai: ";
            if (!(std::cin >> second)) {
                std::cerr << "Khong doc duoc so thu hai.\n";
                return 1;
            }

            const BigInt a(first);
            const BigInt b(second);
            if (choice == 1) {
                std::cout << "Ket qua: " << a + b << '\n';
            } else if (choice == 2) {
                std::cout << "Ket qua: " << a - b << '\n';
            } else if (choice == 3) {
                std::cout << "Ket qua: " << a * b << '\n';
            } else if (choice == 4) {
                std::cout << "Ket qua: " << a / b << '\n';
            } else if (choice == 5) {
                std::cout << "Ket qua: " << a % b << '\n';
            } else if (choice == 6) {
                std::cout << "Ket qua: " << BigInt::power(a, b) << '\n';
            } else if (choice == 7) {
                std::string modulus;
                std::cout << "Nhap so modulo: ";
                if (!(std::cin >> modulus)) {
                    std::cerr << "Khong doc duoc so modulo.\n";
                    return 1;
                }
                std::cout << "Ket qua: "
                          << BigInt::modularPower(a, b, BigInt(modulus))
                          << '\n';
            } else {
                std::cout << "Hai so "
                          << (a == b ? "bang nhau" : "khac nhau")
                          << ".\n"
                          << "a < b: " << (a < b ? "dung" : "sai") << '\n'
                          << "a > b: " << (a > b ? "dung" : "sai") << '\n';
            }
        } catch (const std::invalid_argument& error) {
            std::cout << "Loi: " << error.what() << '\n';
        } catch (const std::runtime_error& error) {
            std::cout << "Loi: " << error.what() << '\n';
        }
    }

    return 0;
}
