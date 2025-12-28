/**
 * @file sorting_strategy.cpp
 * @brief Implementation of Sorting Strategies
 *
 * Contains the actual sorting algorithm implementations.
 * Each algorithm demonstrates different trade-offs and use cases.
 */

#include "sorting_strategy.hpp"
#include <algorithm>
#include <utility>

// ============================================================================
// QUICKSORT IMPLEMENTATION
// ============================================================================

int QuickSortStrategy::choose_pivot(std::vector<int>& data, int low, int high,
                                     SortingStats& stats)
{
    /**
     * MEDIAN-OF-THREE PIVOT SELECTION:
     * ---------------------------------
     * Instead of always choosing first, last, or random element,
     * we look at three candidates and pick the median.
     *
     * This gives good pivot choices for:
     * - Random data (all three are random)
     * - Sorted data (median of first, mid, last avoids worst case)
     * - Reverse sorted (same reasoning)
     *
     * The three candidates are: first, middle, last elements.
     *
     * After finding median, we swap it to the high position
     * so partition() can use it as pivot.
     */

    int mid = low + (high - low) / 2;

    // Sort the three candidates (first, mid, last)
    // We want: data[low] <= data[mid] <= data[high]
    stats.comparisons++;
    if (data[mid] < data[low]) {
        std::swap(data[mid], data[low]);
        stats.swaps++;
    }

    stats.comparisons++;
    if (data[high] < data[low]) {
        std::swap(data[high], data[low]);
        stats.swaps++;
    }

    stats.comparisons++;
    if (data[high] < data[mid]) {
        std::swap(data[high], data[mid]);
        stats.swaps++;
    }

    // Now data[mid] is the median - move it to high-1 position
    std::swap(data[mid], data[high - 1]);
    stats.swaps++;

    return high - 1;  // Pivot is now at high-1
}

int QuickSortStrategy::partition(std::vector<int>& data, int low, int high,
                                  SortingStats& stats)
{
    /**
     * PARTITION (LOMUTO SCHEME):
     * --------------------------
     * Given a pivot, rearrange array so that:
     * - Elements < pivot are on the left
     * - Elements >= pivot are on the right
     * - Pivot is in its final position
     *
     * Algorithm:
     * 1. Choose pivot (we use median-of-three)
     * 2. Maintain index 'i' for boundary of elements < pivot
     * 3. Scan from left to right
     * 4. When element < pivot found, swap it into left portion
     * 5. Finally, place pivot at boundary
     *
     * Visual example (pivot = 5):
     * [3, 7, 1, 9, 5, 2, 8, 4]
     *  ^                       i = 0, pivot at end
     *
     * After partitioning:
     * [3, 1, 2, 4, 5, 9, 8, 7]
     *              ^           pivot in final position
     */

    // For small subarrays, just use last element as pivot
    // (median-of-three needs at least 3 elements)
    int pivot_idx;
    if (high - low >= 2) {
        pivot_idx = choose_pivot(data, low, high, stats);
    } else {
        pivot_idx = high;
    }

    int pivot = data[pivot_idx];

    // Move pivot to end
    if (pivot_idx != high) {
        std::swap(data[pivot_idx], data[high]);
        stats.swaps++;
    }

    int i = low - 1;  // Boundary of elements smaller than pivot

    for (int j = low; j < high; ++j) {
        stats.comparisons++;
        if (data[j] < pivot) {
            ++i;
            if (i != j) {
                std::swap(data[i], data[j]);
                stats.swaps++;
            }
        }
    }

    // Place pivot in its final position
    ++i;
    if (i != high) {
        std::swap(data[i], data[high]);
        stats.swaps++;
    }

    return i;  // Return pivot's final position
}

void QuickSortStrategy::quick_sort(std::vector<int>& data, int low, int high,
                                    SortingStats& stats)
{
    /**
     * RECURSIVE QUICKSORT:
     * --------------------
     * 1. Base case: array of 0 or 1 elements is already sorted
     * 2. Partition the array around a pivot
     * 3. Recursively sort the two partitions
     *
     * Note: We don't include the pivot in recursive calls
     * because partition places it in its final position.
     *
     * Tail recursion optimization:
     * We always recurse into the smaller partition first,
     * which limits stack depth to O(log n) in the worst case.
     */

    if (low < high) {
        int pivot_pos = partition(data, low, high, stats);

        // Recurse on smaller partition first (tail-call optimization)
        int left_size = pivot_pos - low;
        int right_size = high - pivot_pos;

        if (left_size < right_size) {
            quick_sort(data, low, pivot_pos - 1, stats);
            quick_sort(data, pivot_pos + 1, high, stats);
        } else {
            quick_sort(data, pivot_pos + 1, high, stats);
            quick_sort(data, low, pivot_pos - 1, stats);
        }
    }
}

void QuickSortStrategy::sort(std::vector<int>& data, SortingStats& stats) {
    std::cout << std::format("[QuickSort] Sorting {} elements...\n", data.size());

    stats.reset();
    stats.algorithm = get_name();

    if (data.size() <= 1) {
        std::cout << "[QuickSort] Array trivially sorted (0 or 1 elements)\n";
        return;
    }

    quick_sort(data, 0, static_cast<int>(data.size()) - 1, stats);

    std::cout << "[QuickSort] Sorting complete:\n";
    stats.print();
}

std::string QuickSortStrategy::get_name() const {
    return "QuickSort (Median-of-Three)";
}

std::string QuickSortStrategy::get_complexity() const {
    return "Time: O(n log n) average, O(n^2) worst | Space: O(log n)";
}

bool QuickSortStrategy::is_stable() const {
    return false;  // QuickSort is NOT stable
}

// ============================================================================
// MERGESORT IMPLEMENTATION
// ============================================================================

void MergeSortStrategy::merge(std::vector<int>& data, int left, int mid, int right,
                               SortingStats& stats)
{
    /**
     * MERGE OPERATION:
     * ----------------
     * Combines two sorted subarrays into one sorted array.
     *
     * Input: [..., |sorted left half|, |sorted right half|, ...]
     * Output: [..., |    sorted merged result          |, ...]
     *
     * Algorithm:
     * 1. Copy both halves to temporary buffers
     * 2. Use two pointers, one for each half
     * 3. Compare elements at pointers, take smaller
     * 4. Advance pointer of the half we took from
     * 5. When one half exhausted, copy remainder of other
     *
     * This is where MergeSort achieves stability:
     * When elements are equal, we take from the LEFT half first.
     *
     * Visual example:
     * Left:  [1, 3, 5]    Right: [2, 4, 6]
     *         ^                   ^
     * Compare 1 vs 2: take 1
     * Compare 3 vs 2: take 2
     * Compare 3 vs 4: take 3
     * Compare 5 vs 4: take 4
     * Compare 5 vs 6: take 5
     * Right exhausted: take 6
     * Result: [1, 2, 3, 4, 5, 6]
     */

    // Calculate sizes
    int left_size = mid - left + 1;
    int right_size = right - mid;

    // Create temporary arrays
    std::vector<int> left_arr(left_size);
    std::vector<int> right_arr(right_size);

    // Copy data to temporary arrays
    for (int i = 0; i < left_size; ++i) {
        left_arr[i] = data[left + i];
        stats.swaps++;  // Count copies as moves
    }
    for (int j = 0; j < right_size; ++j) {
        right_arr[j] = data[mid + 1 + j];
        stats.swaps++;
    }

    // Merge the temporary arrays back
    int i = 0;      // Index for left_arr
    int j = 0;      // Index for right_arr
    int k = left;   // Index for merged array

    while (i < left_size && j < right_size) {
        stats.comparisons++;
        if (left_arr[i] <= right_arr[j]) {
            // Take from left (use <= for stability!)
            data[k] = left_arr[i];
            ++i;
        } else {
            data[k] = right_arr[j];
            ++j;
        }
        stats.swaps++;
        ++k;
    }

    // Copy remaining elements of left_arr, if any
    while (i < left_size) {
        data[k] = left_arr[i];
        stats.swaps++;
        ++i;
        ++k;
    }

    // Copy remaining elements of right_arr, if any
    while (j < right_size) {
        data[k] = right_arr[j];
        stats.swaps++;
        ++j;
        ++k;
    }
}

void MergeSortStrategy::merge_sort(std::vector<int>& data, int left, int right,
                                    SortingStats& stats)
{
    /**
     * RECURSIVE MERGESORT:
     * --------------------
     * 1. Base case: single element is already sorted
     * 2. Find middle point to divide array
     * 3. Recursively sort first half
     * 4. Recursively sort second half
     * 5. Merge the sorted halves
     *
     * The recursion forms a binary tree:
     * - Depth is O(log n)
     * - Each level does O(n) work in total
     * - Total work: O(n log n)
     *
     * Visual example for [38, 27, 43, 3]:
     *
     *              [38, 27, 43, 3]
     *                 /        \
     *          [38, 27]      [43, 3]
     *           /    \        /    \
     *         [38]  [27]    [43]  [3]
     *           \    /        \    /
     *          [27, 38]      [3, 43]
     *                \        /
     *             [3, 27, 38, 43]
     */

    if (left < right) {
        // Find middle point (avoid overflow for large arrays)
        int mid = left + (right - left) / 2;

        // Sort first and second halves
        merge_sort(data, left, mid, stats);
        merge_sort(data, mid + 1, right, stats);

        // Merge the sorted halves
        merge(data, left, mid, right, stats);
    }
}

void MergeSortStrategy::sort(std::vector<int>& data, SortingStats& stats) {
    std::cout << std::format("[MergeSort] Sorting {} elements...\n", data.size());

    stats.reset();
    stats.algorithm = get_name();

    if (data.size() <= 1) {
        std::cout << "[MergeSort] Array trivially sorted (0 or 1 elements)\n";
        return;
    }

    merge_sort(data, 0, static_cast<int>(data.size()) - 1, stats);

    std::cout << "[MergeSort] Sorting complete:\n";
    stats.print();
}

std::string MergeSortStrategy::get_name() const {
    return "MergeSort";
}

std::string MergeSortStrategy::get_complexity() const {
    return "Time: O(n log n) all cases | Space: O(n)";
}

bool MergeSortStrategy::is_stable() const {
    return true;  // MergeSort IS stable
}

// ============================================================================
// INSERTION SORT IMPLEMENTATION
// ============================================================================

void InsertionSortStrategy::sort(std::vector<int>& data, SortingStats& stats) {
    /**
     * INSERTION SORT ALGORITHM:
     * -------------------------
     * Build sorted array one element at a time.
     * Like sorting playing cards in your hand:
     * - Pick up a card
     * - Find where it belongs in your sorted hand
     * - Slide cards over to make room
     * - Insert the card
     *
     * Algorithm:
     * 1. First element is trivially sorted
     * 2. For each subsequent element (the "key"):
     *    a. Save the key value
     *    b. Compare with elements to its left
     *    c. Shift larger elements right
     *    d. Insert key in correct position
     *
     * Visual example:
     * Initial: [5, 2, 4, 6, 1, 3]
     *           ^sorted
     *
     * i=1, key=2: [2, 5, 4, 6, 1, 3]  (5 shifts right)
     *              ^^^^sorted
     *
     * i=2, key=4: [2, 4, 5, 6, 1, 3]  (5 shifts right)
     *              ^^^^^^^sorted
     *
     * i=3, key=6: [2, 4, 5, 6, 1, 3]  (already in place)
     *              ^^^^^^^^^^sorted
     *
     * i=4, key=1: [1, 2, 4, 5, 6, 3]  (all shift right)
     *              ^^^^^^^^^^^^^sorted
     *
     * i=5, key=3: [1, 2, 3, 4, 5, 6]  (4,5,6 shift right)
     *              ^^^^^^^^^^^^^^^^sorted
     *
     * WHY IT'S O(n) FOR NEARLY SORTED DATA:
     * If data is already sorted, the inner while loop
     * never executes - we just verify each element is
     * in the right place. That's O(n) comparisons, O(0) moves.
     */

    std::cout << std::format("[InsertionSort] Sorting {} elements...\n", data.size());

    stats.reset();
    stats.algorithm = get_name();

    if (data.size() <= 1) {
        std::cout << "[InsertionSort] Array trivially sorted (0 or 1 elements)\n";
        return;
    }

    int n = static_cast<int>(data.size());

    for (int i = 1; i < n; ++i) {
        // The "key" is the element we're inserting into the sorted portion
        int key = data[i];
        int j = i - 1;

        // Shift elements greater than key to the right
        while (j >= 0) {
            stats.comparisons++;
            if (data[j] > key) {
                data[j + 1] = data[j];  // Shift right
                stats.swaps++;
                --j;
            } else {
                break;  // Found correct position
            }
        }

        // Insert key at its correct position
        if (j + 1 != i) {  // Only count if we actually moved the key
            data[j + 1] = key;
            stats.swaps++;
        }
    }

    std::cout << "[InsertionSort] Sorting complete:\n";
    stats.print();
}

std::string InsertionSortStrategy::get_name() const {
    return "InsertionSort";
}

std::string InsertionSortStrategy::get_complexity() const {
    return "Time: O(n) best, O(n^2) avg/worst | Space: O(1)";
}

bool InsertionSortStrategy::is_stable() const {
    return true;  // InsertionSort IS stable
}

// ============================================================================
// SORTER (CONTEXT) IMPLEMENTATION
// ============================================================================

Sorter::Sorter(std::unique_ptr<ISortingStrategy> strategy)
    : strategy_(std::move(strategy))
{
    /**
     * The Context is initialized with a strategy.
     * It owns the strategy exclusively via unique_ptr.
     */
}

void Sorter::set_strategy(std::unique_ptr<ISortingStrategy> strategy) {
    /**
     * RUNTIME STRATEGY SWITCHING:
     * Allows changing the sorting algorithm after construction.
     *
     * Use cases:
     * - User selects preferred algorithm
     * - Auto-selection based on data analysis
     * - Fallback if one algorithm has issues
     */
    strategy_ = std::move(strategy);
}

double Sorter::sorted_percentage(const std::vector<int>& data) const {
    /**
     * ANALYZING DATA CHARACTERISTICS:
     * Check what percentage of adjacent elements are in order.
     *
     * 100% = perfectly sorted
     * 50% = random order
     * 0% = reverse sorted
     *
     * This helps decide whether to use InsertionSort
     * (which is O(n) for nearly sorted data).
     */
    if (data.size() <= 1) return 100.0;

    size_t in_order = 0;
    for (size_t i = 0; i < data.size() - 1; ++i) {
        if (data[i] <= data[i + 1]) {
            ++in_order;
        }
    }

    return (static_cast<double>(in_order) / (data.size() - 1)) * 100.0;
}

void Sorter::auto_select_strategy(const std::vector<int>& data) {
    /**
     * AUTOMATIC ALGORITHM SELECTION:
     * Choose the best algorithm based on data characteristics.
     *
     * This demonstrates a common real-world pattern where
     * the Context analyzes input and selects an appropriate strategy.
     *
     * Heuristics used:
     * 1. Small arrays (n < 20): InsertionSort has lower overhead
     * 2. Nearly sorted (>90% in order): InsertionSort is O(n)
     * 3. Otherwise: QuickSort for good average performance
     *
     * Note: Real implementations might also consider:
     * - Memory availability (MergeSort needs O(n) extra)
     * - Stability requirements
     * - Worst-case guarantees
     */

    std::cout << "================================\n";
    std::cout << "Auto-selecting sorting strategy...\n";
    std::cout << std::format("Array size: {}\n", data.size());

    double sorted_pct = sorted_percentage(data);
    std::cout << std::format("Sorted percentage: {:.1f}%\n", sorted_pct);

    if (data.size() < 20) {
        std::cout << "Decision: Using InsertionSort (small array)\n";
        strategy_ = std::make_unique<InsertionSortStrategy>();
    } else if (sorted_pct > 90.0) {
        std::cout << "Decision: Using InsertionSort (nearly sorted)\n";
        strategy_ = std::make_unique<InsertionSortStrategy>();
    } else {
        std::cout << "Decision: Using QuickSort (general case)\n";
        strategy_ = std::make_unique<QuickSortStrategy>();
    }
    std::cout << "================================\n";
}

void Sorter::sort(std::vector<int>& data) {
    if (!strategy_) {
        std::cerr << "No sorting strategy set!\n";
        return;
    }

    std::cout << "================================\n";
    std::cout << std::format("Sorting with: {}\n", strategy_->get_name());
    std::cout << std::format("Complexity: {}\n", strategy_->get_complexity());
    std::cout << std::format("Stable: {}\n", strategy_->is_stable() ? "Yes" : "No");
    std::cout << "================================\n";

    strategy_->sort(data, last_stats_);
}

bool Sorter::verify_sorted(const std::vector<int>& data) {
    /**
     * VERIFICATION:
     * Check that the array is actually sorted.
     * Useful for testing and debugging.
     */
    for (size_t i = 1; i < data.size(); ++i) {
        if (data[i - 1] > data[i]) {
            return false;
        }
    }
    return true;
}

SortingStats Sorter::get_last_stats() const {
    return last_stats_;
}

std::string Sorter::current_algorithm() const {
    return strategy_ ? strategy_->get_name() : "None";
}
