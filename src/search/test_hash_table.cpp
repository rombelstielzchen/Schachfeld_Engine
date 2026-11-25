// Project: Schachfeld_Engine
// Author: Rombelstielzchen
// License: GPLv3
// Forum: https://www.schachfeld.de/threads/40956-einen-namen-fuer-das-baby

#include "test_hash_table.h"
#include "hash_table.h"
#include "iterative_deepening.h"
#include "../board/board.h"
#include "../board/square_constants.h"
#include "../technical_functions/testing.h"

constexpr  SMove g_g1f3 = { G1, F3, MOVE_TYPE_NORMAL, '\0', 0 };
constexpr int g_evaluation = 177;
constexpr THashKey g_hash_key = 3141592653;
constexpr size_t g_index = 42;
constexpr int g_distance_to_root = 7;
constexpr int g_remaining_depth = 12;

bool CTestHashTable::test_everything() {
    BEGIN_TESTSUITE("CTestHashTable");
    EXPECT(test_entry_found());
    EXPECT(test_sizes());
    EXPECT(test_resizing());
    EXPECT(test_lookup());
    EXPECT(test_lookup_after_resizing());
    EXPECT(test_may_overwrite());
    EXPECT(test_root_node_after_search());
    EXPECT(test_on_new_game());
    EXPECT(test_calculated_deep_enough());
    // TODO: test the various forms of storing
    return true;
}

bool CTestHashTable::test_sizes() {
    TEST_FUNCTION();
    constexpr int a_small_size = 100;;
    EXPECT(hash_table.n_possible_entries(a_small_size) > 1);
    EXPECT(hash_table.n_possible_entries(a_small_size) <= (a_small_size / 8));
    EXPECT(hash_table.n_current_entries() > 10000);
    return true;
}

bool CTestHashTable::test_resizing() {
    TEST_FUNCTION();
    size_t n_entrie = hash_table.n_current_entries();
    constexpr int new_size_MB = 2;
    hash_table.set_size(new_size_MB);
    EXPECT(hash_table.n_current_entries() > n_entrie);
    constexpr int original_size_MB = 1;
    hash_table.set_size(original_size_MB);
    EXPECT(hash_table.n_current_entries() == n_entrie);
    return true;
}

bool CTestHashTable::test_lookup() {
    TEST_FUNCTION();
    EXPECT(hash_table.get_best_move(g_hash_key) != g_g1f3);
    hash_table.store_great_cutoff_result(g_hash_key, g_g1f3, g_evaluation, g_distance_to_root, g_remaining_depth);
    EXPECT(hash_table.get_best_move(g_hash_key) == g_g1f3);
    return true;
}

bool CTestHashTable::test_lookup_after_resizing() {
    TEST_FUNCTION();
    constexpr SMove g1h3 = { G1, H3, MOVE_TYPE_NORMAL, EMPTY_SQUARE, 0 };
    constexpr THashKey small_key = 42;
    constexpr THashKey another_key = 987654321;
    EXPECT(hash_table.get_best_move(small_key) != g1h3);
    EXPECT(hash_table.get_best_move(another_key) != g1h3);
    hash_table.store_great_cutoff_result(small_key, g1h3, g_evaluation, g_distance_to_root, g_remaining_depth);
    hash_table.store_great_cutoff_result(another_key, g1h3, g_evaluation, g_distance_to_root, g_remaining_depth);
    EXPECT(hash_table.get_best_move(small_key) == g1h3);
    EXPECT(hash_table.get_best_move(another_key) == g1h3);
    hash_table.set_size(2);
    // Small keys go to the same index, large keys to a different one after resizing
    EXPECT(hash_table.get_best_move(small_key) == g1h3);
    EXPECT(hash_table.get_best_move(another_key) != g1h3);
    return true;
}

bool CTestHashTable::test_may_overwrite() {
    TEST_FUNCTION();
    constexpr SMove best_move = { G1, F3, MOVE_TYPE_NORMAL, EMPTY_SQUARE, 0 };
    constexpr int g_score = 177;
    constexpr bool binary_age = false;
    constexpr SHashEntry hash_entry = { g_hash_key, g_distance_to_root, g_remaining_depth, best_move, g_score, false, binary_age };
    hash_table.store_great_cutoff_result(g_hash_key, best_move, g_evaluation, 0, 42);
    constexpr size_t different_key = 3623626;
    constexpr int smaller_distance_to_root = g_distance_to_root - 1;
    EXPECT(hash_table.may_overwrite(different_key, smaller_distance_to_root, hash_entry));
    constexpr int larger_distance_to_root = g_distance_to_root + 1;
    EXPECT(hash_table.may_overwrite(g_hash_key, larger_distance_to_root, hash_entry) == false);
    EXPECT(hash_table.may_overwrite(different_key, g_distance_to_root, hash_entry) == false);
    constexpr THashKey same_key = g_hash_key;
    EXPECT(hash_table.may_overwrite(same_key, g_distance_to_root, hash_entry));
    // TODO: test aging
    return true;
}

bool CTestHashTable::test_root_node_after_search() {
    TEST_FUNCTION();
    SILENT_EXPECT(board.set_fen_position("startpos moves e2e3 g8f6 d1g4"));
    // TODO: make test work, though it should get implicitly tested by principal variation
   CIterativeDeepening seaarcher;
   //[[maybe_unused]] SMove best_move = seaarcher.search_depth(2);
   /*
    SILENT_EXPECT(best_move == "f6g4");
    EXPECT(hash_table.get_best_move(board.get_hash()) == best_move);
    */
    return true;
}

bool CTestHashTable::test_on_new_game() {
    bool former_binary_age = hash_table.binary_age;
    hash_table.on_new_search();
    EXPECT(hash_table.binary_age != former_binary_age);
    EXPECT(hash_table.hash_full_permill() == 0);
    return true;
};

bool CTestHashTable::test_calculated_deep_enough() {
    TEST_FUNCTION();
    board.set_start_position();
    hash_table.store_great_cutoff_result(g_hash_key, g_g1f3, g_evaluation, g_distance_to_root, g_remaining_depth);
    EXPECT(hash_table.calculated_deep_enough(g_hash_key, g_remaining_depth));
    EXPECT(hash_table.calculated_deep_enough(g_hash_key, g_remaining_depth - 1));
    EXPECT(hash_table.calculated_deep_enough(g_hash_key, g_remaining_depth + 1) == false);
    return true;
}

bool CTestHashTable::test_entry_found() {
    TEST_FUNCTION();
    THashKey random_key = 123;
    EXPECT(hash_table.entry_found(random_key) == false);
    hash_table.store_great_cutoff_result(random_key, g_g1f3, g_evaluation, g_distance_to_root, g_remaining_depth);
    EXPECT(hash_table.entry_found(random_key));
    return true;
}

