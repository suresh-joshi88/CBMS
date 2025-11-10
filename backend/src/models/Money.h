#pragma once
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cmath>

class Money {
private:
    long long paise; // store smallest unit (paise/cents)
public:
    Money(long long paise_ = 0) : paise(paise_) {}
    static Money fromRupees(long long rupees, int paisePart = 0) {
        long long p = rupees * 100 + (paisePart >=0 ? paisePart : 0);
        return Money(p);
    }
    long long toPaise() const { return paise; }
    long long rupees() const { return paise / 100; }
    int fraction() const { return static_cast<int>(std::llabs(paise % 100)); }

    Money operator+(const Money& o) const { return Money(paise + o.paise); }
    Money operator-(const Money& o) const { return Money(paise - o.paise); }
    Money& operator+=(const Money& o) { paise += o.paise; return *this; }
    Money& operator-=(const Money& o) { paise -= o.paise; return *this; }

    bool operator==(const Money& o) const { return paise == o.paise; }
    bool operator<(const Money& o) const { return paise < o.paise; }
    bool operator>(const Money& o) const { return paise > o.paise; }

    std::string toString() const {
        std::ostringstream oss;
        long long absPaise = std::llabs(paise);
        oss << (paise < 0 ? "-" : "") << (absPaise / 100) << "." << std::setw(2) << std::setfill('0') << (absPaise % 100);
        return oss.str();
    }
    friend std::ostream& operator<<(std::ostream& os, const Money& m) { os << m.toString(); return os; }
};
