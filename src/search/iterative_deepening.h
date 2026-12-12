#pragma once

// Project: Schachfeld_Engine
// Author: Rombelstielzchen
// License: GPLv3
// Forum: https://www.schachfeld.de/threads/40956-einen-namen-fuer-das-baby

#include "depth_control.h"
#include "root_node_list.h"
#include "../evaluator/scores.h"
#include"../move_generator/move.h"

#pragma pack(push)
#pragma pack(1)

struct SAlphaBetaWindow {
     int32_t alpha;
     int32_t beta;
};

static_assert(sizeof(SAlphaBetaWindow) <= sizeof(int64_t));

#pragma pack(pop)

constexpr bool is_valid_alpha_beta_window(SAlphaBetaWindow const alpha_beta_window) {
    return alpha_beta_window.alpha <= alpha_beta_window.beta;
}

constexpr SAlphaBetaWindow INFINITE_ALPHA_BETA_WINDOW = { SCORE_TECHNICAL_MIN, SCORE_TECHNICAL_MAX }; 

static_assert(is_valid_alpha_beta_window(INFINITE_ALPHA_BETA_WINDOW));

class CIterativeDeepening {
    friend class CTestHashTable;
  public:
    CIterativeDeepening();
  public:
    // Public interface to be used by CCommandInterface
    // Do not confuse the external "depth"-function with the internal ones!
    SMove search_depth(int64_t depth);
    SMove search_nodes(int64_t const nodes);
    SMove search_movetime(int64_t const movetime_ms);
    SMove search_time(
        int64_t const white_time_milliseconds,
        int64_t const black_time_milliseconds,
        int64_t const white_increment_milliseconds,
        int64_t const black_increment_milliseconds,
        int64_t const moves_to_go);
  private:
    // The functions call each other in the following order:
    SMove search_common_entry_point();
    SMove search_anti_repetition();
    SMove search_iterative();
    SMove search_fixed_depth(int const depth);
  private:
    void reset();
  private:
    bool mate_found;
    CDepthControl depth_control;
    CRootNodeList root_node_list;
};

