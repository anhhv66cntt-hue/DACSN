#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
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
                throw std::invalid_argument("So chi duoc chua chu so va dau + hoac -.");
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
        BigInt result;
        result.digits_.assign(left.digits_.size() + right.digits_.size(), 0);

        for (std::size_t i = 0; i < left.digits_.size(); ++i) {
            long long carry = 0;
            std::size_t j = 0;
            for (; j < right.digits_.size(); ++j) {
                const long long current =
                    result.digits_[i + j] +
                    static_cast<long long>(left.digits_[i]) * right.digits_[j] +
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

        result.negative_ = left.negative_ != right.negative_;
        result.normalize();
        return result;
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

private:
    static constexpr int BASE = 1000000000;

    std::vector<int> digits_;
    bool negative_;

    bool isZero() const {
        return digits_.size() == 1 && digits_[0] == 0;
    }

    void normalize() {
        while (digits_.size() > 1 && digits_.back() == 0) {
            digits_.pop_back();
        }
        if (isZero()) {
            negative_ = false;
        }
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

    static BigInt subtractAbsolute(const BigInt& larger, const BigInt& smaller) {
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
};

int main() {
    std::cout << "Xu ly so nguyen lon (chi gom cong, tru, nhan)\n";

    while (true) {
        std::cout << "\n1. Cong\n2. Tru\n3. Nhan\n0. Thoat\nChon: ";
        int choice;
        if (!(std::cin >> choice)) {
            std::cerr << "Lua chon khong hop le.\n";
            return 1;
        }
        if (choice == 0) {
            break;
        }
        if (choice < 1 || choice > 3) {
            std::cout << "Vui long chon tu 0 den 3.\n";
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

        try {
            const BigInt a(first);
            const BigInt b(second);
            if (choice == 1) {
                std::cout << "Ket qua: " << a + b << '\n';
            } else if (choice == 2) {
                std::cout << "Ket qua: " << a - b << '\n';
            } else {
                std::cout << "Ket qua: " << a * b << '\n';
            }
        } catch (const std::invalid_argument& error) {
            std::cout << "Loi: " << error.what() << '\n';
        }
    }

    return 0;
}
