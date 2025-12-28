/**
 * @file main.cpp
 * @brief Strategy Design Pattern Demonstration
 *
 * This program demonstrates the Strategy Design Pattern from the Gang of Four
 * (GoF) book using four practical, modern use cases:
 *
 * 1. PAYMENT PROCESSING - E-commerce checkout with multiple payment methods
 * 2. DATA COMPRESSION  - File/network data compression with algorithm selection
 * 3. SORTING ALGORITHMS - Algorithm selection based on data characteristics
 * 4. TEXT FORMATTING   - Content export to different formats
 *
 * ============================================================================
 * STRATEGY PATTERN OVERVIEW (from GoF)
 * ============================================================================
 *
 * INTENT:
 *   Define a family of algorithms, encapsulate each one, and make them
 *   interchangeable. Strategy lets the algorithm vary independently from
 *   clients that use it.
 *
 * MOTIVATION:
 *   Many algorithms exist for breaking text into lines, sorting data,
 *   compressing files, etc. Hard-wiring all such algorithms into the
 *   classes that require them isn't desirable because:
 *   - Clients get complex if they include the algorithm code
 *   - Different algorithms may be appropriate at different times
 *   - Adding new algorithms or varying existing ones is difficult
 *
 * APPLICABILITY - Use the Strategy pattern when:
 *   - Many related classes differ only in their behavior
 *   - You need different variants of an algorithm
 *   - An algorithm uses data that clients shouldn't know about
 *   - A class defines many behaviors via conditional statements
 *
 * PARTICIPANTS:
 *   - Strategy (interface) - Declares common interface for all algorithms
 *   - ConcreteStrategy     - Implements the algorithm using the interface
 *   - Context              - Maintains a reference to a Strategy object
 *                           and delegates algorithm execution to it
 *
 * ============================================================================
 * C++20 FEATURES DEMONSTRATED
 * ============================================================================
 *
 * - Concepts: Compile-time interface checking (PaymentStrategy, etc.)
 * - std::format: Modern string formatting
 * - std::unique_ptr: Ownership management
 * - std::span: Non-owning views (in compression)
 * - std::ranges: Modern algorithm syntax (in sorting)
 *
 * ============================================================================
 * BUILD INSTRUCTIONS
 * ============================================================================
 *
 * Using CMake:
 *   mkdir build && cd build
 *   cmake ..
 *   cmake --build .
 *   ./strategy_demo
 *
 * Or directly with g++/clang++:
 *   g++ -std=c++20 -I include src/*.cpp main.cpp -o strategy_demo
 */

#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <random>
#include <algorithm>

// Include all strategy headers (compat.hpp is included via these)
#include "payment_strategy.hpp"
#include "compression_strategy.hpp"
#include "sorting_strategy.hpp"
#include "formatting_strategy.hpp"

/**
 * @brief Print a section divider for clear output separation
 */
void print_section(const std::string& title) {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════════════╗\n";
    std::cout << std::format("║  {:^64}║\n", title);
    std::cout << "╚══════════════════════════════════════════════════════════════════╝\n\n";
}

/**
 * @brief Print a subsection header
 */
void print_subsection(const std::string& title) {
    std::cout << "\n┌─────────────────────────────────────────────────────────────────┐\n";
    std::cout << std::format("│  {:<63}│\n", title);
    std::cout << "└─────────────────────────────────────────────────────────────────┘\n\n";
}

// ============================================================================
// DEMONSTRATION 1: PAYMENT PROCESSING STRATEGIES
// ============================================================================

/**
 * @brief Demonstrate payment processing strategies
 *
 * Shows how different payment methods can be swapped at runtime
 * without changing the checkout code. This is a common real-world
 * use case in e-commerce applications.
 *
 * KEY LEARNINGS:
 * - Strategies encapsulate different payment algorithms
 * - Context (PaymentProcessor) delegates to the current strategy
 * - New payment methods can be added without modifying existing code
 * - Strategy selection can happen at runtime (user choice)
 */
void demonstrate_payment_strategies() {
    print_section("PAYMENT PROCESSING STRATEGIES");

    std::cout << "Scenario: E-commerce checkout with multiple payment options\n\n";
    std::cout << "The Strategy pattern allows us to:\n";
    std::cout << "  - Support multiple payment methods through a common interface\n";
    std::cout << "  - Add new payment methods without changing checkout code\n";
    std::cout << "  - Switch payment methods at runtime based on user selection\n";
    std::cout << "  - Test each payment method in isolation\n";

    // -------------------------------------------------------------------------
    // Example 1: Credit Card Payment
    // -------------------------------------------------------------------------
    print_subsection("Example 1: Credit Card Payment");

    std::cout << "Creating a credit card payment with Luhn validation...\n\n";

    // Create processor with credit card strategy
    // Note: This is a valid test card number (passes Luhn check)
    auto credit_card = std::make_unique<CreditCardPayment>(
        "4532015112830366",  // Valid test card number
        "12/25",             // Expiry date
        "123",               // CVV
        "John Doe"           // Cardholder name
    );

    PaymentProcessor processor(std::move(credit_card));

    // Process a payment
    PaymentResult result = processor.checkout(99.99);

    std::cout << "\nResult:\n";
    std::cout << std::format("  Success: {}\n", result.success ? "Yes" : "No");
    std::cout << std::format("  Transaction ID: {}\n", result.transaction_id);
    std::cout << std::format("  Message: {}\n", result.message);

    // -------------------------------------------------------------------------
    // Example 2: Switch to PayPal at runtime
    // -------------------------------------------------------------------------
    print_subsection("Example 2: Runtime Strategy Switch to PayPal");

    std::cout << "User selects PayPal instead - switching strategy at runtime...\n\n";

    // Switch to PayPal strategy (demonstrates runtime switching)
    processor.set_strategy(std::make_unique<PayPalPayment>("user@example.com"));

    std::cout << std::format("Current payment method: {}\n\n", processor.current_method());

    result = processor.checkout(149.99);

    std::cout << "\nResult:\n";
    std::cout << std::format("  Success: {}\n", result.success ? "Yes" : "No");
    std::cout << std::format("  Transaction ID: {}\n", result.transaction_id);
    std::cout << std::format("  Message: {}\n", result.message);

    // -------------------------------------------------------------------------
    // Example 3: Cryptocurrency Payment
    // -------------------------------------------------------------------------
    print_subsection("Example 3: Cryptocurrency Payment");

    std::cout << "User chooses to pay with Bitcoin...\n\n";

    // Switch to crypto strategy
    processor.set_strategy(std::make_unique<CryptoPayment>(
        "bc1qxy2kgdygjrsqtzq2n0yrf2493p83kkfjhx0wlh",  // Bitcoin address
        "BTC"
    ));

    result = processor.checkout(0.005);  // Amount in BTC

    std::cout << "\nResult:\n";
    std::cout << std::format("  Success: {}\n", result.success ? "Yes" : "No");
    std::cout << std::format("  Transaction ID: {}\n",
                             result.transaction_id.length() > 20
                                 ? result.transaction_id.substr(0, 20) + "..."
                                 : result.transaction_id);
    std::cout << std::format("  Message: {}\n", result.message);
}

// ============================================================================
// DEMONSTRATION 2: DATA COMPRESSION STRATEGIES
// ============================================================================

/**
 * @brief Demonstrate compression strategies
 *
 * Shows how different compression algorithms can be applied to the same
 * data. This demonstrates algorithm selection based on data characteristics.
 *
 * KEY LEARNINGS:
 * - Same interface for different compression algorithms
 * - Different algorithms have different trade-offs (speed vs ratio)
 * - Strategy selection can be based on data analysis
 * - The "no compression" strategy shows the null object pattern
 */
void demonstrate_compression_strategies() {
    print_section("DATA COMPRESSION STRATEGIES");

    std::cout << "Scenario: Compressing data with different algorithms\n\n";
    std::cout << "Different compression algorithms have different trade-offs:\n";
    std::cout << "  - No Compression: Fastest, no size reduction\n";
    std::cout << "  - RLE: Fast, good for repetitive data\n";
    std::cout << "  - Huffman: Slower, good general compression\n";

    // -------------------------------------------------------------------------
    // Test data: Create text with some repetition (good for compression)
    // -------------------------------------------------------------------------
    std::string test_data =
        "The Strategy pattern is one of the most useful design patterns. "
        "The Strategy pattern is one of the most useful design patterns. "
        "The Strategy pattern is one of the most useful design patterns. "
        "It allows algorithms to vary independently from the clients that use them.";

    std::cout << "\n";
    std::cout << std::format("Test data: {} bytes\n", test_data.size());
    std::cout << std::format("Preview: \"{}...\"\n\n", test_data.substr(0, 50));

    // -------------------------------------------------------------------------
    // Example 1: No Compression (baseline)
    // -------------------------------------------------------------------------
    print_subsection("Example 1: No Compression (Baseline)");

    DataCompressor compressor(std::make_unique<NoCompression>());

    auto compressed = compressor.compress_string(test_data);
    auto stats = compressor.get_last_stats();

    std::cout << std::format("Compression ratio: {:.1f}%\n", stats.ratio());
    std::cout << std::format("Space saved: {} bytes\n", stats.bytes_saved());

    // Verify decompression works
    auto decompressed = compressor.decompress_to_string(compressed);
    std::cout << std::format("Decompression verified: {}\n",
                             decompressed == test_data ? "Success" : "FAILED");

    // -------------------------------------------------------------------------
    // Example 2: Run-Length Encoding
    // -------------------------------------------------------------------------
    print_subsection("Example 2: Run-Length Encoding (RLE)");

    compressor.set_strategy(std::make_unique<RLECompression>());

    compressed = compressor.compress_string(test_data);
    stats = compressor.get_last_stats();

    std::cout << std::format("Compression ratio: {:.1f}%\n", stats.ratio());
    std::cout << std::format("Space saved: {} bytes\n", stats.bytes_saved());

    // RLE may not compress well for normal text
    std::cout << "\nNote: RLE is designed for data with long runs of repeated bytes.\n";
    std::cout << "It works better for images, simple graphics, etc.\n";

    // Test with highly repetitive data
    std::string repetitive = std::string(100, 'A') + std::string(100, 'B') +
                              std::string(100, 'C') + std::string(100, 'D');

    std::cout << "\nTrying with highly repetitive data (100 each of A,B,C,D):\n";
    compressed = compressor.compress_string(repetitive);
    stats = compressor.get_last_stats();
    std::cout << std::format("  Original: {} bytes -> Compressed: {} bytes\n",
                             stats.original_size, stats.compressed_size);
    std::cout << std::format("  Ratio: {:.1f}% (saved {} bytes)\n",
                             stats.ratio(), stats.bytes_saved());

    decompressed = compressor.decompress_to_string(compressed);
    std::cout << std::format("  Decompression verified: {}\n",
                             decompressed == repetitive ? "Success" : "FAILED");

    // -------------------------------------------------------------------------
    // Example 3: Huffman Coding
    // -------------------------------------------------------------------------
    print_subsection("Example 3: Huffman Coding");

    compressor.set_strategy(std::make_unique<HuffmanCompression>());

    compressed = compressor.compress_string(test_data);
    stats = compressor.get_last_stats();

    std::cout << std::format("Compression ratio: {:.1f}%\n", stats.ratio());
    std::cout << std::format("Space saved: {} bytes\n", stats.bytes_saved());

    decompressed = compressor.decompress_to_string(compressed);
    std::cout << std::format("Decompression verified: {}\n",
                             decompressed == test_data ? "Success" : "FAILED");

    std::cout << "\nNote: Huffman coding uses variable-length codes based on\n";
    std::cout << "character frequency. Common characters get shorter codes.\n";
}

// ============================================================================
// DEMONSTRATION 3: SORTING ALGORITHM STRATEGIES
// ============================================================================

/**
 * @brief Generate a vector of random integers for sorting tests
 */
std::vector<int> generate_random_vector(size_t size, int min_val = 0, int max_val = 1000) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(min_val, max_val);

    std::vector<int> result(size);
    for (auto& val : result) {
        val = dis(gen);
    }
    return result;
}

/**
 * @brief Print first few elements of a vector
 */
void print_vector_preview(const std::vector<int>& vec, size_t count = 10) {
    std::cout << "[";
    for (size_t i = 0; i < std::min(count, vec.size()); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << vec[i];
    }
    if (vec.size() > count) {
        std::cout << ", ... (" << vec.size() - count << " more)";
    }
    std::cout << "]\n";
}

/**
 * @brief Demonstrate sorting strategies
 *
 * Shows how different sorting algorithms can be selected based on
 * data characteristics. This is a classic example of the Strategy pattern.
 *
 * KEY LEARNINGS:
 * - Different algorithms have different time/space complexities
 * - Strategy selection can be automatic based on data analysis
 * - Statistics tracking shows algorithm performance
 * - Stability matters for certain use cases
 */
void demonstrate_sorting_strategies() {
    print_section("SORTING ALGORITHM STRATEGIES");

    std::cout << "Scenario: Choosing sorting algorithms based on data characteristics\n\n";
    std::cout << "Different sorting algorithms have different trade-offs:\n";
    std::cout << "  - QuickSort: O(n log n) avg, O(n^2) worst, not stable\n";
    std::cout << "  - MergeSort: O(n log n) always, stable, uses O(n) extra space\n";
    std::cout << "  - InsertionSort: O(n) for nearly sorted, O(n^2) worst, stable\n";

    // -------------------------------------------------------------------------
    // Example 1: QuickSort on random data
    // -------------------------------------------------------------------------
    print_subsection("Example 1: QuickSort on Random Data");

    auto data = generate_random_vector(20);
    std::cout << "Original: ";
    print_vector_preview(data);

    Sorter sorter(std::make_unique<QuickSortStrategy>());
    sorter.sort(data);

    std::cout << "\nSorted:   ";
    print_vector_preview(data);

    auto stats = sorter.get_last_stats();
    std::cout << std::format("\nVerified sorted: {}\n",
                             Sorter::verify_sorted(data) ? "Yes" : "No");

    // -------------------------------------------------------------------------
    // Example 2: MergeSort (stable)
    // -------------------------------------------------------------------------
    print_subsection("Example 2: MergeSort (Stable Sorting)");

    std::cout << "MergeSort guarantees stability - equal elements maintain order.\n";
    std::cout << "Important for multi-key sorting (e.g., sort by name, then by age).\n\n";

    data = generate_random_vector(15);
    std::cout << "Original: ";
    print_vector_preview(data);

    sorter.set_strategy(std::make_unique<MergeSortStrategy>());
    sorter.sort(data);

    std::cout << "\nSorted:   ";
    print_vector_preview(data);
    std::cout << std::format("\nVerified sorted: {}\n",
                             Sorter::verify_sorted(data) ? "Yes" : "No");

    // -------------------------------------------------------------------------
    // Example 3: InsertionSort on nearly-sorted data
    // -------------------------------------------------------------------------
    print_subsection("Example 3: InsertionSort on Nearly-Sorted Data");

    std::cout << "InsertionSort is O(n) for nearly-sorted data!\n\n";

    // Create nearly sorted data (sorted with a few swaps)
    data = {1, 2, 3, 5, 4, 6, 7, 8, 10, 9, 11, 12, 13, 14, 15};
    std::cout << "Original (nearly sorted): ";
    print_vector_preview(data);

    sorter.set_strategy(std::make_unique<InsertionSortStrategy>());
    sorter.sort(data);

    std::cout << "\nSorted:   ";
    print_vector_preview(data);

    stats = sorter.get_last_stats();
    std::cout << "\nFor nearly-sorted data, InsertionSort required very few operations!\n";

    // -------------------------------------------------------------------------
    // Example 4: Auto-selection based on data analysis
    // -------------------------------------------------------------------------
    print_subsection("Example 4: Automatic Strategy Selection");

    std::cout << "The Sorter can analyze data and choose the best algorithm.\n\n";

    // Test with a small array
    data = {5, 2, 8, 1, 9};
    std::cout << "Test 1 - Small array (5 elements): ";
    print_vector_preview(data);
    sorter.auto_select_strategy(data);
    sorter.sort(data);
    std::cout << "Result: ";
    print_vector_preview(data);

    // Test with nearly sorted array
    data = {1, 2, 3, 4, 6, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20};
    std::cout << "\nTest 2 - Nearly sorted (95%): ";
    print_vector_preview(data);
    sorter.auto_select_strategy(data);
    sorter.sort(data);
    std::cout << "Result: ";
    print_vector_preview(data);

    // Test with random large array
    data = generate_random_vector(50);
    std::cout << "\nTest 3 - Random large array (50 elements): ";
    print_vector_preview(data, 8);
    sorter.auto_select_strategy(data);
    sorter.sort(data);
    std::cout << "Result: ";
    print_vector_preview(data, 8);
}

// ============================================================================
// DEMONSTRATION 4: TEXT FORMATTING STRATEGIES
// ============================================================================

/**
 * @brief Demonstrate text formatting strategies
 *
 * Shows how the same content can be rendered in different formats
 * (plain text, Markdown, HTML) using the Strategy pattern.
 *
 * KEY LEARNINGS:
 * - Content structure is separate from presentation
 * - New output formats can be added without changing content
 * - Same document can be exported to multiple formats
 * - Security considerations (HTML escaping)
 */
void demonstrate_formatting_strategies() {
    print_section("TEXT FORMATTING STRATEGIES");

    std::cout << "Scenario: Exporting content to different formats\n\n";
    std::cout << "The same content can be rendered in:\n";
    std::cout << "  - Plain Text: For terminals and simple displays\n";
    std::cout << "  - Markdown: For documentation and README files\n";
    std::cout << "  - HTML: For web pages and emails\n";

    // -------------------------------------------------------------------------
    // Create a sample document
    // -------------------------------------------------------------------------
    Document doc;
    doc.title = "Strategy Pattern Guide";
    doc.author = "Design Patterns Tutorial";

    doc.add_heading("Introduction", 2);
    doc.add_paragraph("The Strategy pattern defines a family of algorithms, "
                       "encapsulates each one, and makes them interchangeable.");

    doc.add_heading("Key Benefits", 2);
    doc.add_list_item("Algorithms can vary independently from clients");
    doc.add_list_item("Easy to add new strategies without modifying existing code");
    doc.add_list_item("Eliminates conditional statements for algorithm selection");
    doc.add_list_item("Enables runtime algorithm switching");

    doc.add_heading("Example Code", 2);
    doc.add_code("// Create strategy\nauto strategy = std::make_unique<ConcreteStrategy>();\n\n"
                  "// Use in context\nContext ctx(std::move(strategy));\nctx.execute();",
                  "cpp");

    doc.add_paragraph("For more information, visit the documentation:");
    doc.add_link("GoF Design Patterns", "https://example.com/patterns");

    std::cout << "\nSample document created with:\n";
    std::cout << "  - Title and author\n";
    std::cout << "  - 2 headings\n";
    std::cout << "  - 2 paragraphs\n";
    std::cout << "  - 4 list items\n";
    std::cout << "  - 1 code block\n";
    std::cout << "  - 1 hyperlink\n";

    // -------------------------------------------------------------------------
    // Example 1: Plain Text Format
    // -------------------------------------------------------------------------
    print_subsection("Example 1: Plain Text Output");

    DocumentFormatter formatter(std::make_unique<PlainTextFormatter>());
    std::string output = formatter.format(doc);

    std::cout << "Output:\n";
    std::cout << "────────────────────────────────────────\n";
    std::cout << output;
    std::cout << "────────────────────────────────────────\n";

    // -------------------------------------------------------------------------
    // Example 2: Markdown Format
    // -------------------------------------------------------------------------
    print_subsection("Example 2: Markdown Output");

    formatter.set_strategy(std::make_unique<MarkdownFormatter>());
    output = formatter.format(doc);

    std::cout << "Output:\n";
    std::cout << "────────────────────────────────────────\n";
    std::cout << output;
    std::cout << "────────────────────────────────────────\n";

    // -------------------------------------------------------------------------
    // Example 3: HTML Format
    // -------------------------------------------------------------------------
    print_subsection("Example 3: HTML Output");

    // Use HTML formatter without full wrapper for compact output
    formatter.set_strategy(std::make_unique<HTMLFormatter>(false));
    output = formatter.format(doc);

    std::cout << "Output (fragment, no DOCTYPE/html/body wrapper):\n";
    std::cout << "────────────────────────────────────────\n";
    std::cout << output;
    std::cout << "────────────────────────────────────────\n";

    // -------------------------------------------------------------------------
    // Example 4: Same content, multiple formats
    // -------------------------------------------------------------------------
    print_subsection("Example 4: Multi-Format Export");

    std::cout << "Exporting same document to all formats:\n\n";

    // Reset to plain text
    formatter.set_strategy(std::make_unique<PlainTextFormatter>());
    std::cout << std::format("  Format: {:15} Extension: {}\n",
                             formatter.current_format(), formatter.get_extension());

    formatter.set_strategy(std::make_unique<MarkdownFormatter>());
    std::cout << std::format("  Format: {:15} Extension: {}\n",
                             formatter.current_format(), formatter.get_extension());

    formatter.set_strategy(std::make_unique<HTMLFormatter>());
    std::cout << std::format("  Format: {:15} Extension: {}\n",
                             formatter.current_format(), formatter.get_extension());

    std::cout << "\nIn a real application, you could write each format to a file:\n";
    std::cout << "  document.txt, document.md, document.html\n";
}

// ============================================================================
// MAIN FUNCTION
// ============================================================================

int main() {
    std::cout << R"(
╔══════════════════════════════════════════════════════════════════════════╗
║                                                                          ║
║                 STRATEGY DESIGN PATTERN DEMONSTRATION                    ║
║                        (Gang of Four Pattern)                            ║
║                                                                          ║
║  "Define a family of algorithms, encapsulate each one, and make them    ║
║   interchangeable. Strategy lets the algorithm vary independently from  ║
║   clients that use it."                                                  ║
║                                                                          ║
╚══════════════════════════════════════════════════════════════════════════╝
)";

    std::cout << "\nThis program demonstrates 4 practical use cases of the Strategy pattern:\n";
    std::cout << "\n  1. PAYMENT PROCESSING - Credit Card, PayPal, Crypto";
    std::cout << "\n  2. DATA COMPRESSION   - None, RLE, Huffman";
    std::cout << "\n  3. SORTING ALGORITHMS - QuickSort, MergeSort, InsertionSort";
    std::cout << "\n  4. TEXT FORMATTING    - Plain Text, Markdown, HTML";
    std::cout << "\n\n";
    std::cout << "Press Enter to begin...";
    std::cin.get();

    // Run all demonstrations
    demonstrate_payment_strategies();

    std::cout << "\n\nPress Enter to continue to Compression Strategies...";
    std::cin.get();

    demonstrate_compression_strategies();

    std::cout << "\n\nPress Enter to continue to Sorting Strategies...";
    std::cin.get();

    demonstrate_sorting_strategies();

    std::cout << "\n\nPress Enter to continue to Formatting Strategies...";
    std::cin.get();

    demonstrate_formatting_strategies();

    // Summary
    print_section("SUMMARY: STRATEGY PATTERN BENEFITS");

    std::cout << "The Strategy pattern provides several key benefits:\n\n";

    std::cout << "1. OPEN/CLOSED PRINCIPLE\n";
    std::cout << "   - New strategies can be added without modifying existing code\n";
    std::cout << "   - Example: Add Apple Pay without changing PaymentProcessor\n\n";

    std::cout << "2. SINGLE RESPONSIBILITY\n";
    std::cout << "   - Each strategy class has one job: implement one algorithm\n";
    std::cout << "   - Example: CreditCardPayment only handles credit cards\n\n";

    std::cout << "3. RUNTIME FLEXIBILITY\n";
    std::cout << "   - Strategies can be switched at runtime\n";
    std::cout << "   - Example: User selects payment method during checkout\n\n";

    std::cout << "4. TESTABILITY\n";
    std::cout << "   - Each strategy can be tested in isolation\n";
    std::cout << "   - Mock strategies can be used for testing contexts\n\n";

    std::cout << "5. ELIMINATES CONDITIONALS\n";
    std::cout << "   - No if/else or switch statements for algorithm selection\n";
    std::cout << "   - Polymorphism handles the dispatch automatically\n\n";

    std::cout << "════════════════════════════════════════════════════════════════════\n";
    std::cout << "                     Demo Complete! Thank you.\n";
    std::cout << "════════════════════════════════════════════════════════════════════\n";

    return 0;
}
