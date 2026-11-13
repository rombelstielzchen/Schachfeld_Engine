#pragma once

// Project: Schachfeld_Engine
// Author: Rombelstielzchen
// License: GPLv3
// Forum: https://www.schachfeld.de/threads/40956-einen-namen-fuer-das-baby

#include "../move_generator/move.h"
#include <vector>

constexpr size_t minimum_hash_MB = 1;
constexpr size_t maximum_hash_MB = 1024;
constexpr size_t ONE_EGABYTE = 1000000;
static_assert(ONE_EGABYTE < (1 << 20));
static_assert(ONE_EGABYTE > (1 << 19));

typedef size_t THashKey; 

#pragma pack(push)
#pragma pack(1)

typedef struct {
    THashKey hash_key;
    int distance_to_root;
    int calculated_remaining_depth_in_plies;
    SMove best_move;
    int evaluation;
    bool binary_age;
} SHashEntry;

#pragma pack(pop)

class CHashTable {
    friend class CTestHashTable;
  public:
    CHashTable();
    ~CHashTable();
  public:
    void clear_all_memory();
    bool entry_found(THashKey hash_key) const;
    int calculated_result(THashKey hash_key) const;
    void store_best_move(const THashKey hash_key, const SMove &best_move, const int evaluation, const int distance_to_root, int calculated_remaining_depth_in_plies);
    SMove get_best_move(THashKey hash_key) const;
    bool calculated_deep_enough(THashKey hash_key, int desired_depth) const;
    void set_size(size_t n_mega_bytes);
    void show_hash(const THashKey hash_key) const;
    int hash_full_permill() const;
  public:
    // Increment the age of new entries *exactly* once per search. Threading!
    void on_new_search();
  private:
    size_t n_possible_entries(size_t size_in_bytes) const;
    size_t n_current_entries() const;
    size_t hash_index(const THashKey key) const;
    size_t last_index() const { return data.size() - 1; }
  private:
    bool may_overwrite(const THashKey new_hash_key, int new_distance_to_root, const SHashEntry &existing_entry_entry) const;
    bool is_older_entry(const THashKey hash_key) const;
    void reset_statistics();
    void increment_age();
  private:
    bool binary_age;
    std::vector<SHashEntry> data;
    int64_t successful_write_attempts;
    int64_t failed_write_attempts;
};

inline CHashTable hash_table;

