/**
 * @file compat.hpp
 * @brief Compatibility header for C++20 features
 *
 * This header provides compatibility for C++20 features that may not
 * be fully implemented in all compilers. Specifically:
 *
 * - std::format: Not available in GCC < 13
 *   We provide a simplified replacement using ostringstream
 *
 * This allows the code to compile on older compilers while still
 * demonstrating modern C++ concepts.
 */

#ifndef COMPAT_HPP
#define COMPAT_HPP

#include <string>
#include <sstream>
#include <iomanip>

// Check if std::format is available
// GCC 13+ and Clang 14+ have full support
// MSVC 19.29+ has support
#if __has_include(<format>) && (__cplusplus >= 202002L)
    #if defined(__GNUC__) && !defined(__clang__) && __GNUC__ < 13
        // GCC < 13 has the header but incomplete implementation
        #define USE_CUSTOM_FORMAT 1
    #else
        #include <format>
        #define USE_CUSTOM_FORMAT 0
    #endif
#else
    #define USE_CUSTOM_FORMAT 1
#endif

#if USE_CUSTOM_FORMAT

/**
 * @brief Simple format function replacement
 *
 * This is a simplified replacement for std::format that handles
 * basic formatting cases used in this demo. It uses variadic templates
 * and ostringstream for formatting.
 *
 * Supported format specifiers (simplified):
 * - {} - General substitution
 * - {:.Nf} - Floating point with N decimal places (approximated)
 *
 * Note: This is NOT a full std::format replacement, just enough
 * for this demonstration to compile.
 */
namespace compat {

// Helper to convert value to string
template<typename T>
std::string to_string_helper(const T& val) {
    std::ostringstream oss;
    oss << val;
    return oss.str();
}

// Specialization for double with default precision
inline std::string to_string_helper(double val) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

// Specialization for bool
inline std::string to_string_helper(bool val) {
    return val ? "true" : "false";
}

// Base case: no more arguments
inline std::string format_impl(const std::string& fmt) {
    return fmt;
}

// Recursive case: replace first {} with argument
template<typename T, typename... Args>
std::string format_impl(const std::string& fmt, const T& first, const Args&... rest) {
    std::string result;
    size_t pos = 0;
    bool found = false;

    while (pos < fmt.size()) {
        if (pos + 1 < fmt.size() && fmt[pos] == '{') {
            size_t end = fmt.find('}', pos);
            if (end != std::string::npos) {
                // Found a format specifier
                result += to_string_helper(first);
                pos = end + 1;
                found = true;
                break;
            }
        }
        result += fmt[pos++];
    }

    if (found) {
        result += format_impl(fmt.substr(pos), rest...);
    }

    return result;
}

template<typename... Args>
std::string format(const std::string& fmt, const Args&... args) {
    return format_impl(fmt, args...);
}

} // namespace compat

// Use our custom format
namespace std {
    using compat::format;
}

#endif // USE_CUSTOM_FORMAT

#endif // COMPAT_HPP
