/**
 * @file compression_strategy.hpp
 * @brief Data Compression Strategy Pattern Implementation
 *
 * This file demonstrates the Strategy Design Pattern applied to
 * data compression - a common requirement in file handling, network
 * communication, and storage optimization.
 *
 * STRATEGY PATTERN IN COMPRESSION:
 * --------------------------------
 * Different compression algorithms have different trade-offs:
 * - Compression ratio vs speed
 * - Memory usage
 * - CPU intensity
 * - Suitability for different data types
 *
 * The Strategy pattern allows us to:
 * - Swap compression algorithms without changing client code
 * - Select algorithm based on data characteristics or constraints
 * - Add new algorithms without modifying existing code
 *
 * USE CASE: File Compression / Network Data Transfer
 * ---------------------------------------------------
 * Scenarios where you might switch strategies:
 * - Text files: Use algorithms optimized for text (high repetition)
 * - Images: Use lossless vs lossy based on requirements
 * - Real-time streaming: Use fast algorithms even if less efficient
 * - Archival: Use best compression regardless of time
 */

#ifndef COMPRESSION_STRATEGY_HPP
#define COMPRESSION_STRATEGY_HPP

#include <string>
#include <vector>
#include <memory>
#include <span>
#include <cstdint>
#include <iostream>
#include "compat.hpp"  // C++20 std::format compatibility

/**
 * @brief Statistics about a compression operation
 *
 * Provides metrics to evaluate compression effectiveness:
 * - Original and compressed sizes
 * - Compression ratio
 * - Time taken (if measured)
 */
struct CompressionStats {
    size_t original_size;
    size_t compressed_size;

    /**
     * @brief Calculate compression ratio
     * @return Ratio as a percentage (lower is better compression)
     *
     * A ratio of 50% means the compressed data is half the original size.
     * A ratio of 100% means no compression (or data grew).
     */
    double ratio() const {
        if (original_size == 0) return 100.0;
        return (static_cast<double>(compressed_size) / original_size) * 100.0;
    }

    /**
     * @brief Calculate space saved
     * @return Bytes saved by compression
     */
    size_t bytes_saved() const {
        return (compressed_size < original_size)
            ? original_size - compressed_size
            : 0;
    }
};

/**
 * @brief C++20 Concept for compression strategies
 *
 * Defines the compile-time requirements for any compression strategy:
 * - Must be able to compress a vector of bytes
 * - Must be able to decompress back to original
 * - Must provide a name for identification
 *
 * Using concepts provides:
 * - Clear documentation of requirements
 * - Compile-time checking
 * - Better error messages than SFINAE
 */
template<typename T>
concept CompressionStrategy = requires(T strategy,
                                        const std::vector<uint8_t>& data,
                                        std::span<const uint8_t> span) {
    { strategy.compress(data) } -> std::same_as<std::vector<uint8_t>>;
    { strategy.decompress(data) } -> std::same_as<std::vector<uint8_t>>;
    { strategy.get_name() } -> std::convertible_to<std::string>;
};

/**
 * @brief Abstract base class for compression strategies
 *
 * The Strategy interface for compression algorithms.
 * All concrete compression strategies must implement:
 * - compress(): Transform data into compressed form
 * - decompress(): Restore original data from compressed form
 * - get_name(): Return algorithm identifier
 *
 * IMPORTANT: Compression must be lossless - decompress(compress(data)) == data
 */
class ICompressionStrategy {
public:
    virtual ~ICompressionStrategy() = default;

    /**
     * @brief Compress the input data
     * @param data Raw data to compress
     * @return Compressed data
     *
     * Note: Compressed data may be larger than input for some data types!
     * Random data or already-compressed data often doesn't compress well.
     */
    virtual std::vector<uint8_t> compress(const std::vector<uint8_t>& data) = 0;

    /**
     * @brief Decompress previously compressed data
     * @param data Compressed data
     * @return Original uncompressed data
     *
     * Must perfectly restore the original data (lossless).
     * May throw if data is corrupted or wasn't compressed by this algorithm.
     */
    virtual std::vector<uint8_t> decompress(const std::vector<uint8_t>& data) = 0;

    /**
     * @brief Get the algorithm name
     * @return Human-readable name of the compression algorithm
     */
    virtual std::string get_name() const = 0;
};

/**
 * @brief No Compression Strategy (Passthrough)
 *
 * A "null object" pattern implementation that performs no compression.
 *
 * USE CASES:
 * - Baseline for comparison with other algorithms
 * - When speed is critical and compression overhead isn't acceptable
 * - For data types that don't compress well (already compressed, encrypted, random)
 * - Testing and debugging compression infrastructure
 *
 * This demonstrates that strategies can include "do nothing" implementations,
 * which is useful for creating uniform interfaces.
 */
class NoCompression : public ICompressionStrategy {
public:
    /**
     * @brief Returns data unchanged
     *
     * Simply copies the input data. In production, this might just
     * return a reference or use move semantics to avoid copying.
     */
    std::vector<uint8_t> compress(const std::vector<uint8_t>& data) override;

    /**
     * @brief Returns data unchanged (inverse of compress)
     */
    std::vector<uint8_t> decompress(const std::vector<uint8_t>& data) override;

    std::string get_name() const override;
};

/**
 * @brief Run-Length Encoding (RLE) Compression Strategy
 *
 * RLE is one of the simplest compression algorithms:
 * - Replace sequences of identical bytes with (count, byte) pairs
 * - Very effective for data with long runs of repeated values
 * - Very fast to compress and decompress
 *
 * HOW RLE WORKS:
 * --------------
 * Original: AAAAAABBBCCDDDDDDD
 * Encoded:  6A3B2C7D
 *
 * Stored as: [count][byte][count][byte]...
 *
 * TRADE-OFFS:
 * - Excellent for images with solid colors, simple graphics
 * - Poor for natural photos, text (few long runs)
 * - Can actually increase size if no repetition!
 *
 * Real-world uses:
 * - BMP image compression
 * - Fax machine transmission
 * - Simple game graphics
 */
class RLECompression : public ICompressionStrategy {
public:
    /**
     * @brief Compress using Run-Length Encoding
     *
     * Algorithm:
     * 1. Scan through data
     * 2. Count consecutive identical bytes
     * 3. Output (count, byte) pairs
     * 4. Handle counts > 255 by splitting into multiple pairs
     */
    std::vector<uint8_t> compress(const std::vector<uint8_t>& data) override;

    /**
     * @brief Decompress RLE data
     *
     * Algorithm:
     * 1. Read (count, byte) pairs
     * 2. Output 'count' copies of 'byte'
     * 3. Repeat until input exhausted
     */
    std::vector<uint8_t> decompress(const std::vector<uint8_t>& data) override;

    std::string get_name() const override;
};

/**
 * @brief Huffman Coding Compression Strategy
 *
 * Huffman coding is a foundational compression algorithm that assigns
 * variable-length codes based on byte frequency.
 *
 * HOW HUFFMAN CODING WORKS:
 * -------------------------
 * 1. Count frequency of each byte in input
 * 2. Build a binary tree with less frequent bytes deeper
 * 3. Assign codes: left = 0, right = 1
 * 4. Encode data using these variable-length codes
 *
 * Example:
 *   Byte  Frequency  Code
 *   'e'   100        0      (most common = shortest code)
 *   't'   50         10
 *   'a'   25         110
 *   'z'   1          1111111 (rare = long code)
 *
 * KEY INSIGHT:
 * Common bytes get short codes, rare bytes get long codes.
 * This is optimal for known symbol frequencies (Shannon entropy).
 *
 * Real-world uses:
 * - ZIP file compression (combined with LZ77)
 * - JPEG image compression
 * - MP3 audio compression
 *
 * NOTE: This is a simplified educational implementation.
 * Production code would use canonical Huffman codes and
 * more efficient bit manipulation.
 */
class HuffmanCompression : public ICompressionStrategy {
private:
    /**
     * @brief Node in the Huffman tree
     *
     * Huffman trees are binary trees where:
     * - Leaf nodes contain actual bytes
     * - Internal nodes are used for traversal
     * - Path from root to leaf defines the code
     */
    struct HuffmanNode {
        uint8_t byte;           // The byte value (only valid for leaf nodes)
        size_t frequency;       // How often this byte appears
        HuffmanNode* left;      // Left child (represents '0' in code)
        HuffmanNode* right;     // Right child (represents '1' in code)
        bool is_leaf;           // True if this is a leaf node

        HuffmanNode(uint8_t b, size_t freq)
            : byte(b), frequency(freq), left(nullptr), right(nullptr), is_leaf(true) {}

        HuffmanNode(HuffmanNode* l, HuffmanNode* r)
            : byte(0), frequency(l->frequency + r->frequency),
              left(l), right(r), is_leaf(false) {}
    };

    /**
     * @brief Build the Huffman tree from frequency table
     *
     * Algorithm:
     * 1. Create leaf node for each unique byte
     * 2. Repeatedly combine two lowest-frequency nodes
     * 3. Stop when only one node remains (the root)
     *
     * @param frequencies Array of 256 frequencies (one per byte value)
     * @return Root of the Huffman tree
     */
    HuffmanNode* build_tree(const std::array<size_t, 256>& frequencies);

    /**
     * @brief Generate codes by traversing the tree
     *
     * Traverse from root to each leaf, building the code string:
     * - Left edge = append '0'
     * - Right edge = append '1'
     *
     * @param node Current node in traversal
     * @param code Current code being built
     * @param codes Output map of byte -> code string
     */
    void generate_codes(HuffmanNode* node, const std::string& code,
                        std::array<std::string, 256>& codes);

    /**
     * @brief Free memory used by tree nodes
     */
    void delete_tree(HuffmanNode* node);

public:
    std::vector<uint8_t> compress(const std::vector<uint8_t>& data) override;
    std::vector<uint8_t> decompress(const std::vector<uint8_t>& data) override;
    std::string get_name() const override;
};

/**
 * @brief The Context class that uses compression strategies
 *
 * DataCompressor is the "Context" in the Strategy pattern.
 * It provides a clean interface for compressing/decompressing data
 * while delegating the actual algorithm to the current strategy.
 *
 * RESPONSIBILITIES:
 * - Maintain the current compression strategy
 * - Provide convenience methods for common operations
 * - Track compression statistics
 * - Allow runtime strategy switching
 */
class DataCompressor {
private:
    std::unique_ptr<ICompressionStrategy> strategy_;
    CompressionStats last_stats_;  // Stats from most recent operation

public:
    /**
     * @brief Construct with a compression strategy
     * @param strategy The compression algorithm to use
     */
    explicit DataCompressor(std::unique_ptr<ICompressionStrategy> strategy);

    /**
     * @brief Change the compression strategy
     * @param strategy New algorithm to use
     *
     * Useful for:
     * - Trying different algorithms to find best compression
     * - Switching based on data characteristics
     * - User preferences
     */
    void set_strategy(std::unique_ptr<ICompressionStrategy> strategy);

    /**
     * @brief Compress data using current strategy
     * @param data Raw data to compress
     * @return Compressed data
     */
    std::vector<uint8_t> compress(const std::vector<uint8_t>& data);

    /**
     * @brief Decompress data using current strategy
     * @param data Previously compressed data
     * @return Original uncompressed data
     */
    std::vector<uint8_t> decompress(const std::vector<uint8_t>& data);

    /**
     * @brief Convenience method to compress a string
     * @param text Text to compress
     * @return Compressed bytes
     */
    std::vector<uint8_t> compress_string(const std::string& text);

    /**
     * @brief Convenience method to decompress to string
     * @param data Compressed data
     * @return Original text
     */
    std::string decompress_to_string(const std::vector<uint8_t>& data);

    /**
     * @brief Get statistics from last compression
     * @return CompressionStats structure
     */
    CompressionStats get_last_stats() const;

    /**
     * @brief Get name of current compression algorithm
     */
    std::string current_algorithm() const;
};

#endif // COMPRESSION_STRATEGY_HPP
