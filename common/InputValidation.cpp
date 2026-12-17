#include "InputValidation.h"

#include <cmath>
#include <stdexcept>

using namespace std;

namespace sms {
namespace {

bool endedAt(const string& text, size_t position) {
    return text.find_first_not_of(" \t\r\n", position) == string::npos;
}

}  // namespace

bool parseIntInRange(const string& text, int minimum, int maximum, int& value) {
    try {
        size_t end = 0;
        const int number = stoi(text, &end);
        if (!endedAt(text, end) || number < minimum || number > maximum) return false;
        value = number;
        return true;
    } catch (const invalid_argument&) {
        return false;
    } catch (const out_of_range&) {
        return false;
    }
}

bool parseNonNegativeNumber(const string& text, double& value) {
    try {
        size_t end = 0;
        const double number = stod(text, &end);
        if (!endedAt(text, end) || !isfinite(number) || number < 0) return false;
        value = number;
        return true;
    } catch (const invalid_argument&) {
        return false;
    } catch (const out_of_range&) {
        return false;
    }
}

}  // namespace sms
