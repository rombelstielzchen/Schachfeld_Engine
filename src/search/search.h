#pragma once

// Project: Schachfeld_Engine
// Author: Rombelstielzchen
// License: GPLv3
// Forum: https://www.schachfeld.de/threads/40956-einen-namen-fuer-das-baby

#include "iterative_deepening.h"

class CSearch {
    friend class CTestSearch;
  public:
    int alpha_beta_negamax__entry_point(int const remaining_depth, int const distance_to_root, int const alpha, int const beta);
  private:
    int alpha_beta_negamax(int const remaining_depth, int const distance_to_root, int alpha, int const beta);
  private:
    // Use the first function as entry-point. It supports the hash-table,
    // mate- and stalemate-detection for regular search.
    // The latter one is for internal recursive calculations.
    int quiescence_negamax_entry_point(int const remaining_depth, int const distance_to_root, int alpha, int const beta);
    int quiescence_negamax_recursive_no_stalemate_detection(int const remaining_depth, int const distance_to_root, int alpha, int const beta);
  private:
    int static_exchange_evaluation_negamax(SSquare const &target_square, int alpha, int const beta);
  private:
    constexpr bool score_causes_beta_cutoff(int const score, int const beta) const;
    bool no_legal_moves() const;
  private:
    // For testing.
    // Returns SCORE_TECHNICAL_MIN in case of incorrect fen_position
    int search_position(std::string const fen_position, int const remaining_depth = 1);
  private:
    // Minimax interface-functions. 
    // Used for the transition to negamax, still used for testing
    int alpha_beta_minimax(int const remaining_depth, int const distance_to_root, SAlphaBetaWindow alpha_beta_window);
    int quiescence_minimax(int const remaining_depth, int const distance_to_root, SAlphaBetaWindow alpha_beta_window);
    int static_exchange_evaluation_minimax(const SSquare &target_square, SAlphaBetaWindow alpha_beta_window);
  private:
    uint64_t nodes_calculated;
};

