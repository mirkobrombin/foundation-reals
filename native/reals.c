#define _GNU_SOURCE
#include <errno.h>
#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "foundation/library.h"

static int finite_value(double value) {
    return value == value && value - value == 0.0;
}

int64_t reals_whole(double value) {
    if (value != value) {
        return 0;
    }
    if (value >= 9223372036854775807.0) {
        return INT64_MAX;
    }
    if (value <= -9223372036854775808.0) {
        return INT64_MIN;
    }
    return (int64_t)value;
}

double reals_of(int64_t value) {
    return (double)value;
}

double reals_of_unsigned(uint64_t value) {
    return (double)value;
}

double reals_floor(double value) {
    if (!finite_value(value) || value >= 9007199254740992.0 ||
        value <= -9007199254740992.0) {
        return value;
    }
    double whole = (double)(int64_t)value;
    return whole > value ? whole - 1.0 : whole;
}

double reals_rounded(double value) {
    if (!finite_value(value) || value >= 9007199254740992.0 ||
        value <= -9007199254740992.0) {
        return value;
    }
    double whole = (double)(int64_t)value;
    double rest = value - whole;
    if (rest >= 0.5) {
        return whole + 1.0;
    }
    if (rest <= -0.5) {
        return whole - 1.0;
    }
    return whole;
}

static fdn_string owned_text(const char *source, int length) {
    fdn_string value;
    char *copy = fdn_alloc((size_t)length + 1);
    memcpy(copy, source, (size_t)length);
    copy[length] = '\0';
    value.data = copy;
    value.length = (size_t)length;
    value.owned = 1;
    return value;
}

static int32_t fixed_text(double value, uint32_t decimals, char *out, uint64_t size) {
    if (decimals > 17) {
        decimals = 17;
    }
    int length = snprintf(out, (size_t)size, "%.*f", (int)decimals, value);
    if (length < 0 || (uint64_t)length >= size) {
        return -1;
    }
    for (int index = 0; index < length; index++) {
        if (out[index] == ',') {
            out[index] = '.';
        }
    }
    return length;
}

fdn_string reals_fixed(double value, uint32_t decimals) {
    char out[400];
    int32_t length = finite_value(value) ? fixed_text(value, decimals, out, sizeof out) : -1;
    if (length < 0) {
        return fdn_string_static("", 0);
    }
    return owned_text(out, length);
}

static int put(char *out, uint64_t size, int at, char value) {
    if ((uint64_t)at + 1 >= size) {
        return -1;
    }
    out[at] = value;
    return at + 1;
}

static int32_t shortest_text(double value, char *out, uint64_t size) {
    if (!finite_value(value)) {
        return -1;
    }
    char digits[40];
    int precision = 1;
    for (; precision <= 17; precision++) {
        snprintf(digits, sizeof digits, "%.*e", precision - 1, value);
        for (char *cursor = digits; *cursor; cursor++) {
            if (*cursor == ',') {
                *cursor = '.';
            }
        }
        if (strtod(digits, NULL) == value) {
            break;
        }
    }
    char *mark = strchr(digits, 'e');
    if (mark == NULL) {
        return -1;
    }
    int exponent = atoi(mark + 1);
    *mark = '\0';
    char mantissa[24];
    int count = 0;
    int negative = 0;
    for (char *cursor = digits; *cursor; cursor++) {
        if (*cursor == '-') {
            negative = 1;
        } else if (*cursor >= '0' && *cursor <= '9') {
            mantissa[count++] = *cursor;
        }
    }
    while (count > 1 && mantissa[count - 1] == '0') {
        count--;
    }
    int at = 0;
    if (negative && (at = put(out, size, at, '-')) < 0) {
        return -1;
    }
    if (exponent < -6 || exponent >= 21) {
        if ((at = put(out, size, at, mantissa[0])) < 0) {
            return -1;
        }
        if (count > 1 && (at = put(out, size, at, '.')) < 0) {
            return -1;
        }
        for (int index = 1; index < count; index++) {
            if ((at = put(out, size, at, mantissa[index])) < 0) {
                return -1;
            }
        }
        int written = snprintf(out + at, (size_t)(size - (uint64_t)at), "e%s%02d",
                               exponent < 0 ? "-" : "+", abs(exponent));
        if (written < 0 || (uint64_t)(at + written) >= size) {
            return -1;
        }
        return at + written;
    }
    if (exponent < 0) {
        if ((at = put(out, size, at, '0')) < 0 || (at = put(out, size, at, '.')) < 0) {
            return -1;
        }
        for (int zero = -1; zero > exponent; zero--) {
            if ((at = put(out, size, at, '0')) < 0) {
                return -1;
            }
        }
        for (int index = 0; index < count; index++) {
            if ((at = put(out, size, at, mantissa[index])) < 0) {
                return -1;
            }
        }
        return at;
    }
    for (int index = 0; index <= exponent || index < count; index++) {
        if (index == exponent + 1 && (at = put(out, size, at, '.')) < 0) {
            return -1;
        }
        if ((at = put(out, size, at, index < count ? mantissa[index] : '0')) < 0) {
            return -1;
        }
    }
    return at;
}

fdn_string reals_shortest(double value) {
    char out[64];
    int32_t length = shortest_text(value, out, sizeof out);
    if (length < 0) {
        return fdn_string_static("", 0);
    }
    return owned_text(out, length);
}

double reals_exp(double value) {
    return exp(value);
}

double reals_log(double value) {
    return log(value);
}

double reals_sqrt(double value) {
    return sqrt(value);
}

uint64_t reals_bits(double value) {
    uint64_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

double reals_from_bits(uint64_t bits) {
    double value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

fdn_string reals_general(double value, uint32_t digits) {
    char out[64];
    if (digits > 17) {
        digits = 17;
    }
    int length = snprintf(out, sizeof out, "%.*g", (int)digits, value);
    if (length < 0 || (size_t)length >= sizeof out) {
        return fdn_string_static("", 0);
    }
    const char *point = localeconv()->decimal_point;
    size_t width = strlen(point);
    if (width == 1 && point[0] != '.') {
        for (int at = 0; at < length; at++) {
            if (out[at] == point[0]) {
                out[at] = '.';
            }
        }
    }
    if (width > 1) {
        char *found = strstr(out, point);
        if (found != NULL) {
            *found = '.';
            memmove(found + 1, found + width, (size_t)length - (size_t)(found - out) - width + 1);
            length -= (int)width - 1;
        }
    }
    return owned_text(out, length);
}

double reals_scan(const fdn_string *value, uint64_t *used, uint32_t *overflow) {
    static locale_t plain = (locale_t)0;
    char *copy = malloc(value->length + 1);
    *used = 0;
    *overflow = 0;
    if (copy == NULL) {
        return 0.0;
    }
    memcpy(copy, value->data, value->length);
    copy[value->length] = 0;
    if (plain == (locale_t)0) {
        plain = newlocale(LC_ALL_MASK, "C", (locale_t)0);
    }
    char *end = copy;
    errno = 0;
    double result = plain != (locale_t)0 ? strtod_l(copy, &end, plain) : strtod(copy, &end);
    *overflow = errno == ERANGE && result != 0.0;
    *used = (uint64_t)(end - copy);
    free(copy);
    return result;
}
