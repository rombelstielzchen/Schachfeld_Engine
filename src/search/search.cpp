// Project: Schachfeld_Engine 
// Author: Rombelstielzchen
// License: GPLv3
// Forum: https://www.schachfeld.de/threads/40956-einen-namen-fuer-das-baby

#include "search.h"
#include "hash_table.h"
#include "killer_heuristics.h"
#include "search_statistics.h"
#include "../board/board.h"
#include "../board/board_logic.h"
#include "../evaluator/evaluator.h"
#include "../evaluator/scores.h"
#include "../move_generator/move_generator.h"
#include "../technical_functions/profiling.h"
#include "../universal_chess_interface/command_interface.h"

constexpr bool CSearch::score_causes_beta_cutoff(int const score, int const beta) const {
    return (score >= beta);
}

int CSearch::alpha_beta_negamax__entry_point(int const remaining_depth, int const distance_to_root, int const alpha, int const beta) {
    assert(distance_to_root > 0);
    assert(alpha <= beta);
    // TODO: hash-handling maybe here, in case we hash top-level quiescence
    if (remaining_depth <= 0) {
        // No negamax-negation here. We did not yet make a move; still same side to act
        int quiescence_evaluation = quiescence_negamax_entry_point(distance_to_root, alpha, beta);
        // TODO: store quiescence-rsult, maybe depending on hash-fulll
        ///hash_table.store_quiescence_result(my_hash, quiescence_evaluation, distance_to_root);
        return quiescence_evaluation;
    }
    return alpha_beta_negamax(remaining_depth, distance_to_root, alpha, beta);
}

int CSearch::alpha_beta_negamax(int const remaining_depth, int const distance_to_root, int alpha, int const beta) {
    assert(remaining_depth > 0);
    assert(distance_to_root > 0);
    assert(alpha <= beta);
    // TODO: Logically hash should be looked up before move-generation, 
    // but this causes NULL_MOVE-assertions later-on ???
    CMoveGenerator move_generator;
    move_generator.generate_all();
    if (move_generator.move_list.king_capture_on_list()) {
        // TODO: store result, if we handle hash before illegalpositions 
        // Unclear: szotr which remaining depth?
        //!!!assert(score_causes_beta_cutoff(SCORE_ENEMY_KING_CAPTURED, beta));
        return SCORE_ENEMY_KING_CAPTURED;
    }
    THashKey const my_hash = board.get_hash();
    profiling.increment(0, "get hash-key");
    if (hash_table.entry_found(my_hash)) {
        profiling.increment(1, "hash found");
        // TODO: save results of quiescence too? (but be careful, undefined bestmove
        // TODO: Detect repetitions
        if (hash_table.calculated_deep_enough(my_hash, remaining_depth)) {
            profiling.increment(8, "calculated_deep_enough");
            int const old_value = hash_table.calculated_result(my_hash);
            if (score_causes_beta_cutoff(old_value, beta)) {
                profiling.increment(9, "beta_cutoff by hash");
                return old_value;
            }
        }
        SMove const hash_move = hash_table.get_best_move(my_hash);
        assert(!is_null_move(hash_move));
        profiling.increment_if(2,  move_generator.move_list.move_on_list(hash_move), "hash-move on list");
        move_generator.move_list.integrate_hash_move(hash_move);
    }
    [[maybe_unused]] int const root_evaluation = board.evaluator.evaluate();
    int best_score = SCORE_TECHNICAL_MIN; // SCORE_OWN_KING_WILL_GET_CAPTURED!!!
    int const n_moves = move_generator.move_list.list_size();
    SMove move_candidate;
    SMove best_move = NULL_MOVE;
    for (int j = 0; j < n_moves; ++j) {
        move_candidate = move_generator.move_list.get_next__hash_capture_killer_silent(distance_to_root);
        assert(is_null_move(move_candidate) == false);
        assert(move_in_range(move_candidate));
        board.move_maker.make_move(move_candidate);
        int candidate_score;
        if (remaining_depth > 1) {
            if (DOBB_DOBB_DOBB_the_gui_wants_us_to_stop_stop_stop) {
                board.move_maker.unmake_move();
                constexpr int score_does_not_matter_wont_get_used = 314159;
                return score_does_not_matter_wont_get_used;
            }
            assert(alpha <= beta); 
            candidate_score = -alpha_beta_negamax(remaining_depth - 1, distance_to_root + 1, -beta, -alpha);
        } else {
            candidate_score = -quiescence_negamax_entry_point(distance_to_root + 1, -beta, -alpha);
        }
        board.move_maker.unmake_move();
        if (candidate_score > best_score) {
            if (score_causes_beta_cutoff(candidate_score, beta)) {
                search_statistics.add_nodes(j + 1);
                killer_heuristic.store_killer(distance_to_root, move_candidate);
                profiling.increment(3, "storing hash (great!)");
                hash_table.store_great_cutoff_result(my_hash, move_candidate, candidate_score, distance_to_root, remaining_depth);
                return candidate_score;
            }
            best_score = candidate_score;
            best_move = move_candidate;
            alpha = std::max(alpha, best_score);
        }
        assert(board.get_hash() == my_hash);
        assert(root_evaluation == board.evaluator.evaluate());
    }
    assert(move_generator.move_list.get_next() == NULL_MOVE);
    search_statistics.add_nodes(n_moves);
    assert((best_move != NULL_MOVE) || (n_moves == 0));
    if (best_move != NULL_MOVE) {
        assert(move_in_range(best_move));
        hash_table.store_mediocre_allnode_result(my_hash, best_move, best_score, distance_to_root, remaining_depth);
        profiling.increment(4, "storing hash (\"best\")");
    }
    if (best_score != SCORE_OWN_KING_WILL_GET_CAPTURED) {
        return best_score;
    }
    if (CBoardLogic::own_king_in_check()) {
        return CScores::losing_mate_score(distance_to_root);
    }
    return SCORE_STALEMATE;
}

int CSearch::quiescence_negamax_entry_point(int const distance_to_root, int alpha, int const beta) {
    assert(distance_to_root > 0);
    assert(alpha <= beta);
    int const stand_pat_score = board.evaluator.nega_score();
    if (score_causes_beta_cutoff(stand_pat_score, beta)) {
        // TODO: sdtore hash?
        return stand_pat_score;
    }
    THashKey const my_hash = board.get_hash();
    if (hash_table.entry_found(my_hash)) {
        [[maybe_unused]] int zero_additional_depth_required = 0;
        assert(hash_table.calculated_deep_enough(my_hash, zero_additional_depth_required));
        return hash_table.calculated_result(my_hash);
    }
    CMoveGenerator move_generator;
    // TODO: on the first level of quiescence we generate the moves twice
    move_generator.generate_captures();
    if (move_generator.move_list.king_capture_on_list()) {
        constexpr int last_move_of_regular_search_was_illegal = SCORE_ENEMY_KING_CAPTURED; 
        //!!!assert(score_causes_beta_cutoff(last_move_of_regular_search_was_illegal, beta));
        return last_move_of_regular_search_was_illegal;
    }
    int const quiescence_score = quiescence_negamax_recursive_no_stalemate_detection(distance_to_root, alpha, beta);
    // Quiescence assumes, that both players can stand pat / "sit out" if all else fails.
    // Therefore stalemate scores possible.
    // Mate score possible however, if the last regular move was illegal.
    // TODO: store such a result at all? Storing seems to slow sown the calculations by 50 %
    ///hash_table.store_quiescence_result(my_hash, quiescence_score, distance_to_root);
    return quiescence_score;
}

int CSearch::quiescence_negamax_recursive_no_stalemate_detection(int const distance_to_root, int alpha, int const beta) {
    assert(distance_to_root > 0);
    assert(alpha <= beta);
    int const initial_score = board.evaluator.nega_score();
    if (score_causes_beta_cutoff(initial_score, beta)) {
        return initial_score;
    }
    int best_score = initial_score;
    CMoveGenerator move_generator;
    move_generator.generate_captures();
    int const n_moves = move_generator.move_list.list_size();
    for (int j = 0; j < n_moves; ++j) {
        SMove const move_candidate = move_generator.move_list.get_next__best_capture();
        assert(is_null_move(move_candidate) == false);
        assert(move_in_range(move_candidate));
        assert(is_any_capture(move_candidate));
        assert(move_candidate.potential_gain > 0);
        board.move_maker.make_move(move_candidate);
        //!!!assert(board.evaluator.nega_score() > initial_score);
        int const candidate_score = -quiescence_negamax_recursive_no_stalemate_detection(distance_to_root + 1, -beta, -alpha);
        board.move_maker.unmake_move();
        if (candidate_score > best_score) {
            if (score_causes_beta_cutoff(candidate_score, beta)) {
                search_statistics.add_nodes(j + 1);
                return candidate_score;
            }
            best_score = candidate_score;
            alpha = std::max(alpha, best_score);
        }
    }
    assert(is_any_capture(move_generator.move_list.get_next()) == false);
    search_statistics.add_nodes(n_moves);
    return best_score;
}

int CSearch::static_exchange_evaluation_negamax(SSquare const &target_square, int alpha, int const beta) {
    assert(square_in_range(target_square));
    assert(alpha <= beta);
    int const initial_score = board.evaluator.nega_score(); 
    if (score_causes_beta_cutoff(initial_score, beta)) {
        return -initial_score;
    }
    alpha = std::max(alpha, initial_score);
    CMoveGenerator move_generator;
    move_generator.generate_recaptures(target_square);
    SMove const recapture = move_generator.move_list.get_least_valuable_aggressor();
    if (is_null_move(recapture)) {
        return initial_score;
    }
    assert(move_in_range(recapture));
    assert(recapture.target == target_square);
    board.move_maker.make_move(recapture);
    search_statistics.add_nodes(1);
    // Recursion guaranteed to terminate, as recaptures are limited
    int const score_after_capture = -static_exchange_evaluation_negamax(target_square, -beta, -alpha);
    board.move_maker.unmake_move();
   int const final_Score = std::max(initial_score, score_after_capture);
    return final_Score;
}

bool CSearch::no_legal_moves() const {
    CMoveGenerator move_generator;
    move_generator.generate_all();
    move_generator.move_list.prune_illegal_moves();
    return (move_generator.move_list.list_size() ==  0);
}

//### Old minimax functions, still used for testing ########

int CSearch::alpha_beta_minimax(int remaining_depth, int distance_to_root, SAlphaBetaWindow alpha_beta_window) {
    assert(remaining_depth >= 0);
    assert(distance_to_root > 0);
    assert(is_valid_alpha_beta_window(alpha_beta_window)); 
    if (board.get_side_to_move() == WHITE_PLAYER) {
        int const score = alpha_beta_negamax(remaining_depth, distance_to_root, alpha_beta_window.alpha, alpha_beta_window.beta);
        return score;
    }
    assert(board.get_side_to_move() == BLACK_PLAYER);
    int const score = alpha_beta_negamax(remaining_depth, distance_to_root, -alpha_beta_window.beta, -alpha_beta_window.alpha);
    return -score;
}

///int CSearch::quiescence_minimax(int const remaining_depth, int const distance_to_root, SAlphaBetaWindow alpha_beta_window) {
/*int CSearch::quiescence_negamax_entry_point(int const remaining_depth, int const distance_to_root, int alpha, int const beta) {
    if (board.get_side_to_move() == WHITE_PLAYER) {
        int const score = quiescence_negamax(remaining_depth, distance_to_root, alpha_beta_window.alpha, alpha_beta_window.beta);
        return score;
    }
    assert(board.get_side_to_move() == BLACK_PLAYER);
    int const score = quiescence_negamax(remaining_depth, distance_to_root, -alpha_beta_window.beta, -alpha_beta_window.alpha);
    return -score;
}*/

int CSearch::static_exchange_evaluation_minimax(const SSquare &target_square, const SAlphaBetaWindow alpha_beta_window) {
    assert(square_in_range(target_square));
    assert(is_valid_alpha_beta_window(alpha_beta_window)); 
    if (board.get_side_to_move() == WHITE_PLAYER) {
        int const score = static_exchange_evaluation_negamax(target_square, alpha_beta_window.alpha, alpha_beta_window.beta);
        return score;
    }
    assert(board.get_side_to_move() == BLACK_PLAYER);
    int const score = static_exchange_evaluation_negamax(target_square, -alpha_beta_window.beta, -alpha_beta_window.alpha);
    return -score;
}

int CSearch::search_position(std::string const fen_position, int const remaining_depth) {
    assert(fen_position != "");
    assert(remaining_depth >= 0);
    bool const valid_position = board.set_fen_position(fen_position);
    if (!valid_position) {
        return SCORE_TECHNICAL_MIN;
    }
    constexpr int initial_distance_to_root = 1;
    return alpha_beta_negamax(remaining_depth, initial_distance_to_root, INFINITE_ALPHA_BETA_WINDOW.alpha, INFINITE_ALPHA_BETA_WINDOW.beta);
}

