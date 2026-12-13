// Project: Schachfeld_Engine
// Author: Rombelstielzchen
// License: GPLv3
// Forum: https://www.schachfeld.de/threads/40956-einen-namen-fuer-das-baby

#include "hash_table.h"
#include "../board/square_constants.h"
#include "../technical_functions/standard_headers.h"
#include "../universal_chess_interface/uci_protocol.h"

constexpr THashKey initial_dummy_hash_key = 3141;
constexpr int initial_dummy_distance_to_root = 999;
constexpr bool initial_binary_age = false;

// TODO: switch to C++ 20 one day
constexpr SHashEntry initial_entry = { 
    initial_dummy_hash_key, 
    initial_dummy_distance_to_root, 
    /* .calculated_remaining_depth_in_plies = */ 0,
    NULL_MOVE,
    /* .evaluation = */ 0,
    /* is_cutoff_result = */ false,
    initial_binary_age
}; 

bool operator ==(const SHashEntry &a, const SHashEntry &b) {
    return ((a.hash_key == b.hash_key)
        && (a.distance_to_root == b.distance_to_root)
        && (a.best_move == b.best_move)
        && (a.evaluation == b.evaluation));
}

inline void CHashTable::increment_age() {
    binary_age = !binary_age;
}

CHashTable::CHashTable() {
    set_size(minimum_hash_MB);
    reset_statistics();
}

CHashTable::~CHashTable() {
}

inline size_t CHashTable::n_possible_entries(size_t size_in_bytes) const {
    static_assert(sizeof(SHashEntry) > 0);
    assert(size_in_bytes > sizeof(SHashEntry));
    size_t result = size_in_bytes / sizeof(SHashEntry);
    assert(result > 0);
    return result;
}

inline size_t CHashTable::n_current_entries() const {
    size_t n_entries = data.size();
    assert(n_entries > 0);
    return n_entries;
}

inline size_t CHashTable::hash_index(const THashKey hash_key) const {
    assert(n_current_entries() > 1000);
    return hash_key % n_current_entries();
}

void CHashTable::set_size(size_t n_mega_bytes) {
    n_mega_bytes = std::max(n_mega_bytes, minimum_hash_MB);
    n_mega_bytes = std::min(n_mega_bytes, maximum_hash_MB);
    assert(n_mega_bytes > 0);
    size_t size_in_bytes = n_mega_bytes * ONE_EGABYTE;
    data.resize(n_possible_entries(size_in_bytes), initial_entry);
    reset_statistics();
    //TODO: reset() or re-hash, as old adreses lost their meaning
    std::string info = "hash-table resized to " + std::to_string(data.size()) + " entries";
    CUciProtocol::send_info(info);
}

SMove CHashTable::get_best_move(THashKey hash_key) const {
    size_t position = hash_index(hash_key);
    if (data[position].hash_key != hash_key) {
        return NULL_MOVE;
    }
    assert(data[position].distance_to_root >= 0);
    assert((data[position].distance_to_root < initial_dummy_distance_to_root) || (hash_key == initial_dummy_hash_key));
    SMove best_move = data[position].best_move;
    assert(move_in_range(best_move) || (best_move == NULL_MOVE));
    return best_move;
}

void CHashTable::clear_all_memory() {
    ///data.assign(data.size(), initial_entry);
    binary_age = false;
    reset_statistics();
    for (size_t j = 0; j <= data.size(); ++j) {
        data[j] = initial_entry;
    }
    assert(data[0] == initial_entry);
    assert(data[last_index()] == initial_entry);
    [[maybe_unused]] constexpr int somewhere_in_the_middle = 17;
    assert(somewhere_in_the_middle <= last_index());
    assert(data[somewhere_in_the_middle] == initial_entry);
}

inline bool CHashTable::is_older_entry(const THashKey hash_key) const {
    //TODO: switch from key to index?
    size_t index = hash_index(hash_key);
    return data[index].binary_age != binary_age;
}

inline bool CHashTable::may_overwrite(const THashKey hash_key, int distance_to_root, const SHashEntry &existing_entry) const {
    if ( is_older_entry(hash_key)) {
        return true;
    }
    if (distance_to_root > existing_entry.distance_to_root) {
        return false;
    }
    if (distance_to_root < existing_entry.distance_to_root) {
        return true;
    }
    assert(distance_to_root == existing_entry.distance_to_root);
    return (hash_key == existing_entry.hash_key);
}

inline void CHashTable::store(const THashKey hash_key, const SMove &best_move, const int evaluation, bool is_cutoff_result, const int distance_to_root, int calculated_remaining_depth_in_plies) {
    assert((move_in_range(best_move)) || is_null_move(best_move));
    [[maybe_unused]] constexpr int heuristic_max_depth_for_debugging = 64;
    assert(distance_to_root >= 0);
    assert(distance_to_root <= heuristic_max_depth_for_debugging);
    assert(calculated_remaining_depth_in_plies >= 0);
    assert(calculated_remaining_depth_in_plies <= heuristic_max_depth_for_debugging);
    size_t const index = hash_index(hash_key);
    data[index].hash_key = hash_key;
    data[index].distance_to_root = distance_to_root;
    data[index].calculated_remaining_depth_in_plies = calculated_remaining_depth_in_plies;
    data[index].binary_age = binary_age;
    data[index].best_move = best_move;
    data[index].evaluation = evaluation;
    data[index].is_cutoff_result = is_cutoff_result;
}

void CHashTable::store_great_cutoff_result(THashKey const hash_key, SMove const &best_move, int const evaluation, int const distance_to_root, int const calculated_remaining_depth_in_plies) {
    size_t const index = hash_index(hash_key);
    SHashEntry &existing_entry = data[index];
    if (may_overwrite(hash_key, distance_to_root, existing_entry)) {
        store(hash_key, best_move, evaluation, true, distance_to_root, calculated_remaining_depth_in_plies);
        ++successful_write_attempts;
    } else {
        ++failed_write_attempts;
    }
}

void CHashTable::store_mediocre_allnode_result(const THashKey hash_key, const SMove &best_move, const int evaluation, const int distance_to_root, int calculated_remaining_depth_in_plies) {
    size_t const index = hash_index(hash_key);
    SHashEntry &existing_entry = data[index];
    if (may_overwrite(hash_key, distance_to_root, existing_entry)) {
        store(hash_key, best_move, evaluation, false, distance_to_root, calculated_remaining_depth_in_plies);
        ++successful_write_attempts;
    } else {
        ++failed_write_attempts;
    }
}

void CHashTable::store_quiescence_result(const THashKey hash_key, const int evaluation, const int distance_to_root) {
    size_t const index = hash_index(hash_key);
    SHashEntry &existing_entry = data[index];
    // TODO: different may_overwrite for less valuable quiescence
    if (may_overwrite(hash_key, distance_to_root, existing_entry)) {
        store(hash_key, NULL_MOVE, evaluation, false, distance_to_root, 0);
        ++successful_write_attempts;
    } else {
        ++failed_write_attempts;
    }
}

void CHashTable::show_hash(const THashKey hash_key) const {
    const std::string separator = "-----";
    CUciProtocol::send_info(separator);
    std::string info = "hash_key:         " + std::to_string(hash_key);
    CUciProtocol::send_info(info);
    size_t index = hash_index(hash_key);
    info = "index:            " + std::to_string(index);;
    CUciProtocol::send_info(info);
    info = "distance_to_root: " + std::to_string(data[index].distance_to_root);
    CUciProtocol::send_info(info);
    info = "best_move:        " + move_as_text(get_best_move(hash_key));
    CUciProtocol::send_info(info);
    info = "evaluation:       " + std::to_string(calculated_result(hash_key));
    CUciProtocol::send_info(info);
    info = "age:              " + std::to_string(data[index].binary_age);;
    CUciProtocol::send_info(info);
    CUciProtocol::send_info(separator);
}

inline void CHashTable::reset_statistics() {
    constexpr int64_t anti_division_by_zero = 1;
    successful_write_attempts = anti_division_by_zero;
    failed_write_attempts = 0;
}

int CHashTable::hash_full_permill() const {
    assert(successful_write_attempts > 0);
    assert(failed_write_attempts >= 0);
    int64_t total = successful_write_attempts + failed_write_attempts;
    assert(total > 0);
    int64_t failed_permill = (1000 * failed_write_attempts) / total;
    assert(failed_permill >= 0);
    assert(failed_permill < 1000);
    return failed_permill;
}

void CHashTable::on_new_search() {
    increment_age();
    reset_statistics();
}

bool CHashTable::calculated_deep_enough(THashKey hash_key, int desired_depth) const {
    assert(desired_depth >= 0);
    size_t index = hash_index(hash_key);
    assert(data[index].hash_key == hash_key);
    return (data[index].calculated_remaining_depth_in_plies >= desired_depth);

}

bool CHashTable::entry_found(THashKey const hash_key) const {
    size_t index = hash_index(hash_key);
    return (data[index].hash_key == hash_key);
}

int CHashTable::calculated_result(THashKey const hash_key) const {
    assert(entry_found(hash_key));
    int index = hash_index(hash_key);
    return data[index].evaluation;
}

