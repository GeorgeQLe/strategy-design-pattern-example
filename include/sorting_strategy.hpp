/**
 * @file sorting_strategy.hpp
 * @brief Sorting Algorithm Strategy Pattern Implementation
 *
 * This file demonstrates the Strategy Design Pattern applied to
 * sorting algorithms - a classic computer science example that
 * illustrates algorithm selection based on data characteristics.
 *
 * STRATEGY PATTERN IN SORTING:
 * ----------------------------
 * Different sorting algorithms have different characteristics:
 *
 * | Algorithm      | Best    | Average | Worst   | Space | Stable |
 * |----------------|---------|---------|---------|-------|--------|
 * | QuickSort      | O(nlogn)| O(nlogn)| O(n^2)  | O(logn)| No    |
 * | MergeSort      | O(nlogn)| O(nlogn)| O(nlogn)| O(n)  | Yes   |
 * | InsertionSort  | O(n)    | O(n^2)  | O(n^2)  | O(1)  | Yes   |
 *
 * USE CASES FOR STRATEGY SWITCHING:
 * ---------------------------------
 * 1. Small arrays: InsertionSort is faster due to low overhead
 * 2. Nearly sorted: InsertionSort is O(n) for nearly sorted data
 * 3. Stability required: MergeSort preserves equal element order
 * 4. Memory constrained: QuickSort uses less memory
 * 5. Guaranteed performance: MergeSort has O(nlogn) worst case
 *
 * MODERN C++20 FEATURES:
 * - Concepts for constraining sortable types
 * - std::ranges for modern algorithm syntax
 * - std::span for non-owning views
 */

#ifndef SORTING_STRATEGY_HPP
#define SORTING_STRATEGY_HPP

#include <vector>
#include <memory>
#include <concepts>
#include <ranges>
#include <span>
#include <functional>
#include <iostream>
#include <algorithm>
#include <string>
#include "compat.hpp"  // C++20 std::format compatibility

/**
 * @brief C++20 Concept: Sortable type requirements
 *
 * A type is Sortable if it supports:
 * - Less-than comparison (<)
 * - Copy/move operations
 *
 * This concept is used to constrain template parameters,
 * ensuring at compile-time that the sorting strategy
 * can actually sort the provided type.
 *
 * Examples of Sortable types:
 * - int, double, char (primitive types)
 * - std::string (has operator<)
 * - Custom classes with operator< defined
 */
template<typename T>
concept Sortable = std::totally_ordered<T> && std::movable<T>;

/**
 * @brief Sorting statistics for performance analysis
 *
 * Tracks metrics during sorting to compare algorithm performance:
 * - Number of comparisons made
 * - Number of swaps/moves performed
 * - Whether the algorithm is stable
 */
struct SortingStats {
    size_t comparisons = 0;    // Number of element comparisons
    size_t swaps = 0;          // Number of element swaps/moves
    std::string algorithm;     // Name of the algorithm used

    void reset() {
        comparisons = 0;
        swaps = 0;
    }

    void print() const {
        std::cout << std::format("  Comparisons: {}\n", comparisons);
        std::cout << std::format("  Swaps/Moves: {}\n", swaps);
    }
};

/**
 * @brief Abstract base class for sorting strategies
 *
 * The Strategy interface for sorting algorithms.
 * All concrete sorting strategies must implement the sort() method.
 *
 * DESIGN DECISIONS:
 * - Template method for type flexibility
 * - Separate stats tracking for analysis
 * - In-place sorting (modifies original vector)
 *
 * NOTE: We use a template method approach here. Each concrete
 * strategy implements sorting for a specific type in its cpp file,
 * but the interface is type-erased for use with the context.
 */
class ISortingStrategy {
public:
    virtual ~ISortingStrategy() = default;

    /**
     * @brief Sort a vector of integers in place
     * @param data Vector to sort
     * @param stats Optional statistics tracking
     *
     * Sorts the vector in ascending order.
     * The original vector is modified (in-place sorting).
     */
    virtual void sort(std::vector<int>& data, SortingStats& stats) = 0;

    /**
     * @brief Get the algorithm name
     * @return Human-readable name of the sorting algorithm
     */
    virtual std::string get_name() const = 0;

    /**
     * @brief Get algorithm complexity description
     * @return String describing time and space complexity
     */
    virtual std::string get_complexity() const = 0;

    /**
     * @brief Check if algorithm is stable
     * @return true if the algorithm maintains relative order of equal elements
     *
     * STABILITY IN SORTING:
     * A stable sort maintains the relative order of equal elements.
     *
     * Example: Sorting by age only
     * Input:  [(Alice,30), (Bob,25), (Carol,30)]
     * Stable: [(Bob,25), (Alice,30), (Carol,30)]  <- Alice before Carol
     * Unstable may give: [(Bob,25), (Carol,30), (Alice,30)]
     */
    virtual bool is_stable() const = 0;
};

/**
 * @brief QuickSort Strategy
 *
 * QuickSort is a divide-and-conquer algorithm:
 * 1. Choose a pivot element
 * 2. Partition: elements < pivot go left, > pivot go right
 * 3. Recursively sort left and right partitions
 *
 * CHARACTERISTICS:
 * - Average case: O(n log n) - very fast in practice
 * - Worst case: O(n^2) - when pivot choices are poor
 * - Space: O(log n) - for recursion stack
 * - Not stable - may reorder equal elements
 *
 * WHEN TO USE:
 * - General-purpose sorting (most common choice)
 * - When average-case performance matters most
 * - When memory is constrained (less than MergeSort)
 *
 * WHEN TO AVOID:
 * - Stability required
 * - Already sorted data (unless using random pivot)
 * - Worst-case guarantees needed
 */
class QuickSortStrategy : public ISortingStrategy {
private:
    /**
     * @brief Partition the array around a pivot
     *
     * The partition operation is the heart of QuickSort.
     * It rearranges elements so that:
     * - All elements < pivot are on the left
     * - All elements > pivot are on the right
     * - Pivot is in its final sorted position
     *
     * We use the Hoare partition scheme with median-of-three pivot.
     *
     * @param data The array to partition
     * @param low Starting index
     * @param high Ending index
     * @param stats Statistics tracking
     * @return Final position of the pivot
     */
    int partition(std::vector<int>& data, int low, int high, SortingStats& stats);

    /**
     * @brief Choose a good pivot using median-of-three
     *
     * Bad pivot choices lead to O(n^2) performance.
     * Median-of-three chooses the median of first, middle, and last elements,
     * which tends to be a good pivot for most data distributions.
     *
     * @param data The array
     * @param low Starting index
     * @param high Ending index
     * @param stats Statistics tracking
     * @return Index of the chosen pivot
     */
    int choose_pivot(std::vector<int>& data, int low, int high, SortingStats& stats);

    /**
     * @brief Recursive QuickSort implementation
     * @param data Array to sort
     * @param low Starting index
     * @param high Ending index
     * @param stats Statistics tracking
     */
    void quick_sort(std::vector<int>& data, int low, int high, SortingStats& stats);

public:
    void sort(std::vector<int>& data, SortingStats& stats) override;
    std::string get_name() const override;
    std::string get_complexity() const override;
    bool is_stable() const override;
};

/**
 * @brief MergeSort Strategy
 *
 * MergeSort is a divide-and-conquer algorithm:
 * 1. Divide array into two halves
 * 2. Recursively sort each half
 * 3. Merge the sorted halves
 *
 * CHARACTERISTICS:
 * - All cases: O(n log n) - guaranteed performance!
 * - Space: O(n) - needs auxiliary array for merging
 * - Stable - maintains relative order of equal elements
 *
 * WHEN TO USE:
 * - Stability is required (e.g., sorting by secondary key)
 * - Guaranteed O(n log n) is needed
 * - Linked lists (can be done with O(1) extra space)
 * - External sorting (sorting data too large for memory)
 *
 * WHEN TO AVOID:
 * - Memory is very constrained
 * - In-place sorting required
 * - Random access is slow (e.g., tape storage)
 */
class MergeSortStrategy : public ISortingStrategy {
private:
    /**
     * @brief Merge two sorted halves into one sorted array
     *
     * The merge operation combines two sorted sequences:
     * [1, 3, 5] + [2, 4, 6] -> [1, 2, 3, 4, 5, 6]
     *
     * Uses a temporary buffer to hold the result.
     *
     * @param data The array containing both halves
     * @param left Starting index of first half
     * @param mid Ending index of first half (start of second is mid+1)
     * @param right Ending index of second half
     * @param stats Statistics tracking
     */
    void merge(std::vector<int>& data, int left, int mid, int right, SortingStats& stats);

    /**
     * @brief Recursive MergeSort implementation
     * @param data Array to sort
     * @param left Starting index
     * @param right Ending index
     * @param stats Statistics tracking
     */
    void merge_sort(std::vector<int>& data, int left, int right, SortingStats& stats);

public:
    void sort(std::vector<int>& data, SortingStats& stats) override;
    std::string get_name() const override;
    std::string get_complexity() const override;
    bool is_stable() const override;
};

/**
 * @brief InsertionSort Strategy
 *
 * InsertionSort builds the sorted array one element at a time:
 * 1. Start with first element (trivially sorted)
 * 2. Take next element
 * 3. Insert it into correct position in sorted portion
 * 4. Repeat until all elements processed
 *
 * Like sorting playing cards in your hand!
 *
 * CHARACTERISTICS:
 * - Best case: O(n) - already sorted data
 * - Average/Worst: O(n^2) - reverse sorted data
 * - Space: O(1) - truly in-place
 * - Stable - maintains relative order
 * - Adaptive - efficient for nearly sorted data
 *
 * WHEN TO USE:
 * - Small arrays (n < 10-20) - lower overhead than advanced sorts
 * - Nearly sorted data - O(n) in this case!
 * - Online algorithms (data arrives one element at a time)
 * - Hybrid algorithms (used within QuickSort for small partitions)
 *
 * WHEN TO AVOID:
 * - Large random datasets
 * - Performance-critical applications with unsorted data
 */
class InsertionSortStrategy : public ISortingStrategy {
public:
    void sort(std::vector<int>& data, SortingStats& stats) override;
    std::string get_name() const override;
    std::string get_complexity() const override;
    bool is_stable() const override;
};

/**
 * @brief The Context class that uses sorting strategies
 *
 * Sorter is the "Context" in the Strategy pattern.
 * It provides a clean interface for sorting while allowing
 * runtime algorithm selection.
 *
 * RESPONSIBILITIES:
 * - Maintain the current sorting strategy
 * - Collect and report sorting statistics
 * - Verify sorting correctness (for testing)
 * - Allow runtime strategy switching
 *
 * AUTOMATIC STRATEGY SELECTION:
 * The Sorter can optionally choose the best algorithm
 * based on data characteristics:
 * - Small arrays -> InsertionSort
 * - Nearly sorted -> InsertionSort
 * - Large random arrays -> QuickSort or MergeSort
 */
class Sorter {
private:
    std::unique_ptr<ISortingStrategy> strategy_;
    SortingStats last_stats_;

    /**
     * @brief Check if data is nearly sorted
     *
     * "Nearly sorted" means few inversions (elements out of order).
     * InsertionSort handles this efficiently.
     *
     * @param data The array to check
     * @return Percentage of elements that are in order
     */
    double sorted_percentage(const std::vector<int>& data) const;

public:
    /**
     * @brief Construct with a sorting strategy
     * @param strategy The sorting algorithm to use
     */
    explicit Sorter(std::unique_ptr<ISortingStrategy> strategy);

    /**
     * @brief Change the sorting strategy
     * @param strategy New algorithm to use
     */
    void set_strategy(std::unique_ptr<ISortingStrategy> strategy);

    /**
     * @brief Sort a vector using the current strategy
     * @param data Vector to sort (modified in place)
     */
    void sort(std::vector<int>& data);

    /**
     * @brief Verify that an array is sorted correctly
     * @param data Array to verify
     * @return true if array is sorted in ascending order
     */
    static bool verify_sorted(const std::vector<int>& data);

    /**
     * @brief Get statistics from last sort operation
     * @return SortingStats structure with metrics
     */
    SortingStats get_last_stats() const;

    /**
     * @brief Get name of current sorting algorithm
     */
    std::string current_algorithm() const;

    /**
     * @brief Auto-select best strategy based on data
     * @param data The data to be sorted
     *
     * Analyzes data characteristics and chooses appropriate algorithm:
     * - Size < 20: InsertionSort (lower overhead)
     * - > 90% sorted: InsertionSort (O(n) for nearly sorted)
     * - Otherwise: QuickSort (good general performance)
     */
    void auto_select_strategy(const std::vector<int>& data);
};

#endif // SORTING_STRATEGY_HPP
