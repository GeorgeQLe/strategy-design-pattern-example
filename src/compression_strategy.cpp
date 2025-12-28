/**
 * @file compression_strategy.cpp
 * @brief Implementation of Compression Strategies
 *
 * Contains the actual compression/decompression algorithms.
 * Each algorithm demonstrates different trade-offs and use cases.
 */

#include "compression_strategy.hpp"
#include <queue>
#include <functional>
#include <algorithm>
#include <bitset>
#include <sstream>

// ============================================================================
// NO COMPRESSION IMPLEMENTATION
// ============================================================================

std::vector<uint8_t> NoCompression::compress(const std::vector<uint8_t>& data) {
    /**
     * PASSTHROUGH COMPRESSION:
     * Simply returns a copy of the input data.
     *
     * Why have a "do nothing" strategy?
     * 1. Uniform interface - all data paths use same API
     * 2. Baseline for benchmarking other algorithms
     * 3. Some data shouldn't be compressed (already compressed, encrypted)
     * 4. Null Object pattern - avoids null checks
     */
    std::cout << "[NoCompression] Passthrough - no compression applied\n";
    return data;  // Copy of the input
}

std::vector<uint8_t> NoCompression::decompress(const std::vector<uint8_t>& data) {
    std::cout << "[NoCompression] Passthrough - no decompression needed\n";
    return data;
}

std::string NoCompression::get_name() const {
    return "No Compression (Passthrough)";
}

// ============================================================================
// RUN-LENGTH ENCODING IMPLEMENTATION
// ============================================================================

std::vector<uint8_t> RLECompression::compress(const std::vector<uint8_t>& data) {
    /**
     * RUN-LENGTH ENCODING ALGORITHM:
     * ------------------------------
     * Input:  [A, A, A, A, B, B, C, C, C, C, C]
     * Output: [4, A, 2, B, 5, C]
     *
     * Each run is stored as (count, byte) pairs.
     *
     * EDGE CASES HANDLED:
     * 1. Empty input -> empty output
     * 2. Runs longer than 255 -> split into multiple pairs
     * 3. No repetition -> each byte becomes (1, byte) - doubles size!
     *
     * TIME COMPLEXITY: O(n) - single pass through data
     * SPACE COMPLEXITY: O(n) - output can be up to 2x input size
     */

    if (data.empty()) {
        std::cout << "[RLE] Empty input, nothing to compress\n";
        return {};
    }

    std::cout << std::format("[RLE] Compressing {} bytes...\n", data.size());

    std::vector<uint8_t> compressed;
    compressed.reserve(data.size());  // Reserve space (may need less or more)

    uint8_t current_byte = data[0];
    uint8_t run_length = 1;

    for (size_t i = 1; i < data.size(); ++i) {
        if (data[i] == current_byte && run_length < 255) {
            // Continue the current run
            ++run_length;
        } else {
            // End the current run, start a new one
            compressed.push_back(run_length);
            compressed.push_back(current_byte);

            current_byte = data[i];
            run_length = 1;
        }
    }

    // Don't forget the last run!
    compressed.push_back(run_length);
    compressed.push_back(current_byte);

    std::cout << std::format("[RLE] Compressed to {} bytes (ratio: {:.1f}%)\n",
                             compressed.size(),
                             (compressed.size() * 100.0) / data.size());

    return compressed;
}

std::vector<uint8_t> RLECompression::decompress(const std::vector<uint8_t>& data) {
    /**
     * RLE DECOMPRESSION:
     * ------------------
     * Input:  [4, A, 2, B, 5, C]
     * Output: [A, A, A, A, B, B, C, C, C, C, C]
     *
     * Read pairs and expand each run.
     *
     * ERROR HANDLING:
     * - Odd number of bytes is invalid (pairs required)
     * - Could add checksum validation in production
     */

    if (data.empty()) {
        std::cout << "[RLE] Empty input, nothing to decompress\n";
        return {};
    }

    // Input must have even length (count, byte pairs)
    if (data.size() % 2 != 0) {
        std::cerr << "[RLE] Error: Invalid RLE data (odd length)\n";
        return {};
    }

    std::cout << std::format("[RLE] Decompressing {} bytes...\n", data.size());

    std::vector<uint8_t> decompressed;

    // Calculate total output size first for efficient allocation
    size_t total_size = 0;
    for (size_t i = 0; i < data.size(); i += 2) {
        total_size += data[i];
    }
    decompressed.reserve(total_size);

    // Expand each run
    for (size_t i = 0; i < data.size(); i += 2) {
        uint8_t count = data[i];
        uint8_t byte = data[i + 1];

        // Add 'count' copies of 'byte'
        for (uint8_t j = 0; j < count; ++j) {
            decompressed.push_back(byte);
        }
    }

    std::cout << std::format("[RLE] Decompressed to {} bytes\n", decompressed.size());

    return decompressed;
}

std::string RLECompression::get_name() const {
    return "Run-Length Encoding (RLE)";
}

// ============================================================================
// HUFFMAN CODING IMPLEMENTATION
// ============================================================================

HuffmanCompression::HuffmanNode* HuffmanCompression::build_tree(
    const std::array<size_t, 256>& frequencies)
{
    /**
     * HUFFMAN TREE CONSTRUCTION:
     * --------------------------
     * 1. Create a min-heap (priority queue) of nodes
     * 2. Each unique byte becomes a leaf node
     * 3. Repeatedly extract two smallest nodes
     * 4. Create internal node with these as children
     * 5. Insert internal node back into heap
     * 6. Stop when one node remains (the root)
     *
     * Example tree for "ABRACADABRA":
     *           (11)
     *          /    \
     *       (5)      A(5)
     *      /   \
     *   (2)     R(2)
     *  /   \
     * B(2)  (2)
     *      /   \
     *    C(1)  D(1)
     *
     * Codes: A=0, B=100, R=11, C=1010, D=1011
     */

    // Custom comparator for min-heap (lowest frequency first)
    auto compare = [](HuffmanNode* a, HuffmanNode* b) {
        return a->frequency > b->frequency;  // Greater-than for min-heap
    };

    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, decltype(compare)>
        min_heap(compare);

    // Create leaf nodes for each byte that appears in the data
    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            min_heap.push(new HuffmanNode(static_cast<uint8_t>(i), frequencies[i]));
        }
    }

    // Handle edge case: only one unique byte
    if (min_heap.size() == 1) {
        HuffmanNode* only = min_heap.top();
        min_heap.pop();
        // Create a parent so we have at least one code bit
        // Use explicit cast to avoid ambiguity with the pointer constructor
        return new HuffmanNode(only, new HuffmanNode(static_cast<uint8_t>(0), static_cast<size_t>(0)));
    }

    // Build tree by combining nodes
    while (min_heap.size() > 1) {
        // Extract two smallest
        HuffmanNode* left = min_heap.top();
        min_heap.pop();
        HuffmanNode* right = min_heap.top();
        min_heap.pop();

        // Create parent and insert back
        HuffmanNode* parent = new HuffmanNode(left, right);
        min_heap.push(parent);
    }

    return min_heap.top();  // Root of the tree
}

void HuffmanCompression::generate_codes(HuffmanNode* node, const std::string& code,
                                         std::array<std::string, 256>& codes)
{
    /**
     * CODE GENERATION VIA TREE TRAVERSAL:
     * -----------------------------------
     * Traverse from root to each leaf:
     * - Left edge: append '0' to code
     * - Right edge: append '1' to code
     * - At leaf: store the accumulated code
     *
     * This creates prefix-free codes (no code is prefix of another).
     * This property is crucial for unambiguous decoding.
     */

    if (node == nullptr) return;

    if (node->is_leaf) {
        // Leaf node - store the code for this byte
        codes[node->byte] = code.empty() ? "0" : code;
        return;
    }

    // Internal node - recurse to children
    generate_codes(node->left, code + "0", codes);
    generate_codes(node->right, code + "1", codes);
}

void HuffmanCompression::delete_tree(HuffmanNode* node) {
    /**
     * MEMORY CLEANUP:
     * Post-order traversal to delete all nodes.
     * Delete children before parent.
     */
    if (node == nullptr) return;

    delete_tree(node->left);
    delete_tree(node->right);
    delete node;
}

std::vector<uint8_t> HuffmanCompression::compress(const std::vector<uint8_t>& data) {
    /**
     * HUFFMAN COMPRESSION ALGORITHM:
     * ------------------------------
     * 1. Count frequency of each byte
     * 2. Build Huffman tree from frequencies
     * 3. Generate variable-length codes
     * 4. Encode header (for decompression)
     * 5. Encode data using the codes
     * 6. Pack bits into bytes
     *
     * HEADER FORMAT (simplified):
     * - 4 bytes: original data size
     * - 4 bytes: number of unique bytes
     * - For each unique byte:
     *   - 1 byte: the byte value
     *   - 4 bytes: frequency
     *
     * This header allows reconstruction of the Huffman tree
     * during decompression.
     */

    if (data.empty()) {
        std::cout << "[Huffman] Empty input, nothing to compress\n";
        return {};
    }

    std::cout << std::format("[Huffman] Compressing {} bytes...\n", data.size());

    // Step 1: Count byte frequencies
    std::array<size_t, 256> frequencies{};
    for (uint8_t byte : data) {
        frequencies[byte]++;
    }

    // Count unique bytes
    size_t unique_bytes = 0;
    for (size_t freq : frequencies) {
        if (freq > 0) unique_bytes++;
    }
    std::cout << std::format("[Huffman] Found {} unique byte values\n", unique_bytes);

    // Step 2: Build Huffman tree
    HuffmanNode* root = build_tree(frequencies);

    // Step 3: Generate codes
    std::array<std::string, 256> codes{};
    generate_codes(root, "", codes);

    // Debug: Show some codes
    std::cout << "[Huffman] Sample codes generated:\n";
    int shown = 0;
    for (int i = 0; i < 256 && shown < 5; ++i) {
        if (!codes[i].empty()) {
            char c = (i >= 32 && i < 127) ? static_cast<char>(i) : '?';
            std::cout << std::format("  '{}' (0x{:02X}): {}\n", c, i, codes[i]);
            ++shown;
        }
    }

    // Step 4: Build header
    std::vector<uint8_t> compressed;

    // Original size (4 bytes, little-endian)
    uint32_t original_size = static_cast<uint32_t>(data.size());
    compressed.push_back(original_size & 0xFF);
    compressed.push_back((original_size >> 8) & 0xFF);
    compressed.push_back((original_size >> 16) & 0xFF);
    compressed.push_back((original_size >> 24) & 0xFF);

    // Number of unique bytes (4 bytes)
    uint32_t num_unique = static_cast<uint32_t>(unique_bytes);
    compressed.push_back(num_unique & 0xFF);
    compressed.push_back((num_unique >> 8) & 0xFF);
    compressed.push_back((num_unique >> 16) & 0xFF);
    compressed.push_back((num_unique >> 24) & 0xFF);

    // Frequency table (for tree reconstruction)
    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            compressed.push_back(static_cast<uint8_t>(i));
            uint32_t freq = static_cast<uint32_t>(frequencies[i]);
            compressed.push_back(freq & 0xFF);
            compressed.push_back((freq >> 8) & 0xFF);
            compressed.push_back((freq >> 16) & 0xFF);
            compressed.push_back((freq >> 24) & 0xFF);
        }
    }

    // Step 5 & 6: Encode data and pack bits
    std::string bit_string;
    for (uint8_t byte : data) {
        bit_string += codes[byte];
    }

    // Pad to multiple of 8 bits
    size_t padding = (8 - (bit_string.length() % 8)) % 8;
    compressed.push_back(static_cast<uint8_t>(padding));  // Store padding count

    for (size_t i = 0; i < padding; ++i) {
        bit_string += '0';
    }

    // Convert bit string to bytes
    for (size_t i = 0; i < bit_string.length(); i += 8) {
        uint8_t byte = 0;
        for (size_t j = 0; j < 8; ++j) {
            if (bit_string[i + j] == '1') {
                byte |= (1 << (7 - j));
            }
        }
        compressed.push_back(byte);
    }

    // Cleanup
    delete_tree(root);

    std::cout << std::format("[Huffman] Compressed to {} bytes (ratio: {:.1f}%)\n",
                             compressed.size(),
                             (compressed.size() * 100.0) / data.size());

    return compressed;
}

std::vector<uint8_t> HuffmanCompression::decompress(const std::vector<uint8_t>& data) {
    /**
     * HUFFMAN DECOMPRESSION:
     * ----------------------
     * 1. Parse header to get original size and frequency table
     * 2. Rebuild Huffman tree from frequencies
     * 3. Read bit stream and traverse tree
     * 4. Output byte when reaching a leaf node
     *
     * The prefix-free property ensures unambiguous decoding:
     * each bit sequence maps to exactly one byte.
     */

    if (data.size() < 9) {  // Minimum header size
        std::cerr << "[Huffman] Error: Data too small to contain valid header\n";
        return {};
    }

    std::cout << std::format("[Huffman] Decompressing {} bytes...\n", data.size());

    size_t pos = 0;

    // Read original size
    uint32_t original_size = data[pos] | (data[pos+1] << 8) |
                             (data[pos+2] << 16) | (data[pos+3] << 24);
    pos += 4;

    // Read number of unique bytes
    uint32_t num_unique = data[pos] | (data[pos+1] << 8) |
                          (data[pos+2] << 16) | (data[pos+3] << 24);
    pos += 4;

    std::cout << std::format("[Huffman] Original size: {}, unique bytes: {}\n",
                             original_size, num_unique);

    // Read frequency table and rebuild tree
    std::array<size_t, 256> frequencies{};
    for (uint32_t i = 0; i < num_unique; ++i) {
        uint8_t byte = data[pos++];
        uint32_t freq = data[pos] | (data[pos+1] << 8) |
                        (data[pos+2] << 16) | (data[pos+3] << 24);
        pos += 4;
        frequencies[byte] = freq;
    }

    // Rebuild tree
    HuffmanNode* root = build_tree(frequencies);

    // Read padding count
    uint8_t padding = data[pos++];

    // Decode bit stream
    std::vector<uint8_t> decompressed;
    decompressed.reserve(original_size);

    HuffmanNode* current = root;

    // Note: We track bits_remaining to handle padding correctly
    // The last 'padding' bits of the last byte should be ignored
    for (size_t byte_idx = pos; byte_idx < data.size() && decompressed.size() < original_size; ++byte_idx) {
        // Determine how many bits to process in this byte
        int bits_to_process = 8;
        if (byte_idx == data.size() - 1) {
            bits_to_process = 8 - static_cast<int>(padding);  // Skip padding bits on last byte
        }
        uint8_t byte = data[byte_idx];

        for (int bit = 7; bit >= (8 - bits_to_process) && decompressed.size() < original_size; --bit) {
            // Traverse based on bit value
            bool bit_val = (byte >> bit) & 1;
            current = bit_val ? current->right : current->left;

            // Check if we've reached a leaf
            if (current->is_leaf) {
                decompressed.push_back(current->byte);
                current = root;  // Reset to root for next code
            }
        }
    }

    delete_tree(root);

    std::cout << std::format("[Huffman] Decompressed to {} bytes\n", decompressed.size());

    return decompressed;
}

std::string HuffmanCompression::get_name() const {
    return "Huffman Coding";
}

// ============================================================================
// DATA COMPRESSOR (CONTEXT) IMPLEMENTATION
// ============================================================================

DataCompressor::DataCompressor(std::unique_ptr<ICompressionStrategy> strategy)
    : strategy_(std::move(strategy))
    , last_stats_{0, 0}
{
    /**
     * The Context is initialized with a strategy.
     * It owns the strategy exclusively via unique_ptr.
     */
}

void DataCompressor::set_strategy(std::unique_ptr<ICompressionStrategy> strategy) {
    /**
     * STRATEGY SWITCHING:
     * The Context can switch strategies at runtime.
     *
     * Use case examples:
     * - User selects compression level (none/fast/best)
     * - Automatic selection based on data type
     * - Fallback if one algorithm fails
     */
    strategy_ = std::move(strategy);
}

std::vector<uint8_t> DataCompressor::compress(const std::vector<uint8_t>& data) {
    if (!strategy_) {
        std::cerr << "No compression strategy set!\n";
        return data;
    }

    std::cout << "================================\n";
    std::cout << std::format("Compressing with: {}\n", strategy_->get_name());
    std::cout << std::format("Input size: {} bytes\n", data.size());
    std::cout << "================================\n";

    auto result = strategy_->compress(data);

    // Update stats
    last_stats_.original_size = data.size();
    last_stats_.compressed_size = result.size();

    std::cout << std::format("Final ratio: {:.1f}% (saved {} bytes)\n",
                             last_stats_.ratio(), last_stats_.bytes_saved());

    return result;
}

std::vector<uint8_t> DataCompressor::decompress(const std::vector<uint8_t>& data) {
    if (!strategy_) {
        std::cerr << "No compression strategy set!\n";
        return data;
    }

    return strategy_->decompress(data);
}

std::vector<uint8_t> DataCompressor::compress_string(const std::string& text) {
    /**
     * Convenience method for compressing text.
     * Converts string to byte vector and compresses.
     */
    std::vector<uint8_t> data(text.begin(), text.end());
    return compress(data);
}

std::string DataCompressor::decompress_to_string(const std::vector<uint8_t>& data) {
    /**
     * Convenience method for decompressing to text.
     * Decompresses and converts byte vector to string.
     */
    auto decompressed = decompress(data);
    return std::string(decompressed.begin(), decompressed.end());
}

CompressionStats DataCompressor::get_last_stats() const {
    return last_stats_;
}

std::string DataCompressor::current_algorithm() const {
    return strategy_ ? strategy_->get_name() : "None";
}
