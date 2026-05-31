#include "search.h"
#include "attacks.h"
#include "bitboards.h"
#include "checkinfo.h"
#include "enums.h"
#include "evaluate.h"
#include "history.h"
#include "move.h"
#include "movegen.h"
#include "nnue.h"
#include "pyrrhic/tbprobe.h"
#include "see.h"
#include "spsa.h"
#include "stats.h"
#include "structs.h"
#include "syzygy.h"
#include "threads.h"
#include "transposition.h"
#include "uci.h"
#include "utils.h"
#include "wdl.h"
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern volatile uint8_t ABORT_SIGNAL;

extern int thread_count;

extern keys_t keys;

extern TUNABLE(int QUIET_HISTORY_MAX_TT);
extern TUNABLE(int QUIET_HISTORY_TT_FACTOR);
extern TUNABLE(int QUIET_HISTORY_TT_BASE);

extern uint8_t disable_norm;
extern uint8_t minimal;

// Depths and untunable values (SPSA poison)
TUNABLE(int RAZOR_DEPTH = 7);
TUNABLE(int RFP_DEPTH = 9);
TUNABLE(int FP_DEPTH = 10);
TUNABLE(int IIR_DEPTH = 4);
TUNABLE(int SEE_DEPTH = 10);
TUNABLE(int ASP_DEPTH = 4);
TUNABLE(int SE_DEPTH = 6);
TUNABLE(int PROBCUT_DEPTH = 5);
TUNABLE(int PROBCUT_SHALLOW_DEPTH = 3);
TUNABLE(int SE_DEPTH_REDUCTION = 6);
TUNABLE(int IIR_DEPTH_REDUCTION = 3);
TUNABLE(int EVAL_STABILITY_VAR = 9);
TUNABLE(int QS_SEE_THRESHOLD = 7);
TUNABLE(int SE_PV_DOUBLE_MARGIN = 1);
TUNABLE(int SE_DOUBLE_MARGIN = 0);
TUNABLE(int LMR_SHALLOWER_MARGIN = 6);
TUNABLE(int SEARCH_QUIET_HIST_MULT = 1024);
TUNABLE(int SEARCH_CONT1_HIST_MULT = 1024);
TUNABLE(int SEARCH_CONT2_HIST_MULT = 1024);
TUNABLE(int SEARCH_CAPT_HIST_MULT = 1024);
TUNABLE(int SEARCH_MVV_MULT = 1024);

// SPSA Tuned params
TUNABLE(int RAZOR_MARGIN = 322);
TUNABLE(int RFP_MARGIN = 58);
TUNABLE(int RFP_BASE_MARGIN = 26);
TUNABLE(int RFP_IMPROVING = 71);
TUNABLE(int RFP_OPP_WORSENING = 15);
TUNABLE(int FP_MULTIPLIER = 145);
TUNABLE(int FP_ADDITION = 185);
TUNABLE(int FP_HISTORY_DIVISOR = 26);
TUNABLE(int NMP_BASE_ADD = 240);
TUNABLE(int NMP_MULTIPLIER = 17);
TUNABLE(int NMP_BASE_REDUCTION = 1401);
TUNABLE(int NMP_DIVISER = 84);
TUNABLE(int SEE_QUIET_QUAD = 10);
TUNABLE(int SEE_QUIET_LINEAR = 10234);
TUNABLE(int SEE_QUIET_CONST = 276);
TUNABLE(int SEE_CAPTURE = 23);
TUNABLE(int SEE_QUIET_HISTORY_DIVISOR = 32);
TUNABLE(int SEE_NOISY_HISTORY_DIVISOR = 41);
TUNABLE(int SE_TRIPLE_MARGIN = 39);
TUNABLE(int SE_DOUBLE_CORR_MARGIN = 161);
TUNABLE(int SE_TRIPLE_CORR_MARGIN = 187);
TUNABLE(int SE_BETA_BASE = 63);
TUNABLE(int SE_BETA_MULTIPLIER = 62);
TUNABLE(int SE_BETA_DIVISOR = 62);
TUNABLE(int LDSE_MARGIN = 25);
TUNABLE(int LMR_PV_NODE = 825);
TUNABLE(int LMR_HISTORY_QUIET = 192);
TUNABLE(int LMR_HISTORY_CONT1 = 212);
TUNABLE(int LMR_HISTORY_CONT2 = 176);
TUNABLE(int LMR_HISTORY_NOISY = 155);
TUNABLE(int LMR_HISTORY_MVV = 142);
TUNABLE(int LMR_IN_CHECK = 870);
TUNABLE(int LMR_CUTNODE = 1905);
TUNABLE(int LMR_TT_DEPTH = 1172);
TUNABLE(int LMR_TT_PV = 984);
TUNABLE(int LMR_TT_PV_CUTNODE = 904);
TUNABLE(int LMR_TT_SCORE = 833);
TUNABLE(int LMR_CUTOFF_CNT = 822);
TUNABLE(int LMR_IMPROVING = 967);
TUNABLE(int LMR_DEEPER_MARGIN = 40);
TUNABLE(int LMP_BETA_MARGIN = 15);
TUNABLE(int LMR_CORRECTION = 1844);
TUNABLE(int LMR_HASH_FLAG_EXACT = 1005);
TUNABLE(int ASP_WINDOW = 13);
TUNABLE(int QS_FUTILITY_THRESHOLD = 87);
TUNABLE(int MO_SEE_THRESHOLD = 88);
TUNABLE(int LMP_HISTORY_DIVISOR = 7994);
TUNABLE(int ASP_WINDOW_DIVISER = 29906);
TUNABLE(int ASP_WINDOW_FAIL_LOW = 25);
TUNABLE(int ASP_WINDOW_FAIL_HIGH = 61);
TUNABLE(int HINDSIGH_REDUCTION_ADD = 2669);
TUNABLE(int HINDSIGH_REDUCTION_RED = 1650);
TUNABLE(int HINDSIGN_REDUCTION_EVAL_MARGIN = 83);
TUNABLE(int PROBCUT_MARGIN = 266);
TUNABLE(int MO_SEE_HISTORY_DIVISER = 30);
TUNABLE(int MO_QUIET_HIST_MULT = 944);
TUNABLE(int MO_CONT1_HIST_MULT = 1052);
TUNABLE(int MO_CONT2_HIST_MULT = 992);
TUNABLE(int MO_CONT4_HIST_MULT = 944);
TUNABLE(int MO_PAWN_HIST_MULT = 1058);
TUNABLE(int MO_CAPT_HIST_MULT = 1477);
TUNABLE(int MO_MVV_MULT = 16713);
TUNABLE(int HISTORY_PRUNING_MARGIN = 2691);
TUNABLE(int BNFP_MARGIN = 160);
TUNABLE(int BNFP_DIVISOR = 27);

TUNABLE(int QUIET_HISTORY_MALUS_MAX = 1088);
TUNABLE(int QUIET_HISTORY_BONUS_MAX = 1140);
TUNABLE(int QUIET_HISTORY_BASE_BONUS = 11);
TUNABLE(int QUIET_HISTORY_FACTOR_BONUS = 170);
TUNABLE(int QUIET_HISTORY_BASE_MALUS = 7);
TUNABLE(int QUIET_HISTORY_FACTOR_MALUS = 282);
TUNABLE(int QUIET_HISTORY_MAX_TT = 1420);
TUNABLE(int QUIET_HISTORY_TT_FACTOR = 138);
TUNABLE(int QUIET_HISTORY_TT_BASE = 84);

TUNABLE(int CAPTURE_HISTORY_MALUS_MAX = 971);
TUNABLE(int CAPTURE_HISTORY_BONUS_MAX = 1755);
TUNABLE(int CAPTURE_HISTORY_BASE_BONUS = 10);
TUNABLE(int CAPTURE_HISTORY_FACTOR_BONUS = 140);
TUNABLE(int CAPTURE_HISTORY_BASE_MALUS = 10);
TUNABLE(int CAPTURE_HISTORY_FACTOR_MALUS = 286);
TUNABLE(int CAPTURE_HISTORY_QS_BONUS = 170);
TUNABLE(int CAPTURE_HISTORY_QS_MALUS = 273);

TUNABLE(int CONT_HISTORY_MALUS_MAX = 1219);
TUNABLE(int CONT_HISTORY_BONUS_MAX = 2738);
TUNABLE(int CONT_HISTORY_BASE_BONUS = 9);
TUNABLE(int CONT_HISTORY_FACTOR_BONUS = 190);
TUNABLE(int CONT_HISTORY_BASE_MALUS = 9);
TUNABLE(int CONT_HISTORY_FACTOR_MALUS = 235);

TUNABLE(int PAWN_HISTORY_MALUS_MAX = 833);
TUNABLE(int PAWN_HISTORY_BONUS_MAX = 1403);
TUNABLE(int PAWN_HISTORY_BASE_BONUS = 8);
TUNABLE(int PAWN_HISTORY_FACTOR_BONUS = 184);
TUNABLE(int PAWN_HISTORY_BASE_MALUS = 11);
TUNABLE(int PAWN_HISTORY_FACTOR_MALUS = 138);

TUNABLE(double LMP_MARGIN_WORSENING_BASE = 1.4069522776296088);
TUNABLE(double LMP_MARGIN_WORSENING_FACTOR = 0.40997254430020075);
TUNABLE(double LMP_MARGIN_WORSENING_POWER = 1.7389636629447756);
TUNABLE(double LMP_MARGIN_IMPROVING_BASE = 2.832917680924425);
TUNABLE(double LMP_MARGIN_IMPROVING_FACTOR = 0.8708760931060716);
TUNABLE(double LMP_MARGIN_IMPROVING_POWER = 1.859717391204355);

TUNABLE(int LMR_OFFSET_QUIET = 736);
TUNABLE(int LMR_MULT_QUIET = 482);
TUNABLE(int LMR_OFFSET_NOISY = -119);
TUNABLE(int LMR_MULT_NOISY = 431);

TUNABLE(double NODE_TIME_MULTIPLIER = 2.4051728309835916);
TUNABLE(double NODE_TIME_ADDITION = 0.4668439260776529);
TUNABLE(double NODE_TIME_MIN = 0.55344713929795);

TUNABLE(double EVAL_TIME_ADDITION = 1.1957827234197818);
TUNABLE(double EVAL_TIME_MULTIPLIER = 0.0606536324287245);

TUNABLE(int SEEPieceValues[] = {58, 315, 341, 637, 1617, 0, 0});

TUNABLE(int mvv[] = {124, 319, 341, 482, 1163, 0});

int lmr[2][MAX_PLY + 1][256];
int lmp_margin[2][256];

TUNABLE(double bestmove_scale[5] = {2.3812808137782557, 1.3624648049411983,
                                    1.0956192815806722, 0.8938533977945867,
                                    0.7205011820100148});

uint64_t nodes_spent_table[4096] = {0};

// Initializes the late move reduction array
void init_reductions(void) {
  for (int depth = 0; depth <= MAX_PLY; depth++) {
    for (int move = 0; move < 256; move++) {
      if (move == 0 || depth == 0) {
        lmr[0][depth][move] = 0;
        lmr[1][depth][move] = 0;
        continue;
      }
      lmr[0][depth][move] =
          LMR_OFFSET_NOISY + log(depth) * log(move) * LMR_MULT_NOISY;
      lmr[1][depth][move] =
          LMR_OFFSET_QUIET + log(depth) * log(move) * LMR_MULT_QUIET;
    }
    lmp_margin[0][depth] =
        LMP_MARGIN_WORSENING_BASE +
        LMP_MARGIN_WORSENING_FACTOR * pow(depth, LMP_MARGIN_WORSENING_POWER);
    lmp_margin[1][depth] =
        LMP_MARGIN_IMPROVING_BASE +
        LMP_MARGIN_IMPROVING_FACTOR * pow(depth, LMP_MARGIN_IMPROVING_POWER);
  }
}

void scale_time(thread_t *thread, uint8_t best_move_stability,
                uint8_t eval_stability, uint16_t move) {
  const double not_bm_nodes_fraction =
      1 - (double)nodes_spent_table[move >> 4] / (double)thread->nodes;
  const double node_scaling_factor =
      MAX(NODE_TIME_MULTIPLIER * not_bm_nodes_fraction + NODE_TIME_ADDITION,
          NODE_TIME_MIN);
  const double eval =
      EVAL_TIME_ADDITION - eval_stability * EVAL_TIME_MULTIPLIER;
  limits.soft_limit =
      MIN(thread->starttime + limits.base_soft *
                                  bestmove_scale[best_move_stability] * eval *
                                  node_scaling_factor,
          limits.max_time + thread->starttime);
}

uint8_t check_time(thread_t *thread) {
  // if time is up break here
  if (thread->index == 0 &&
      ((limits.timeset && ((thread->nodes % 1024) == 0) &&
        get_time_ms() > limits.hard_limit) ||
       (limits.nodes_set && thread->nodes >= limits.node_limit_hard))) {
    // tell engine to stop calculating
    thread->stopped = 1;
    return 1;
  }
  return 0;
}

// position repetition detection
static inline uint8_t is_repetition(thread_t *thread) {
  position_t *pos = &thread->positions[thread->ply];
  uint32_t end = thread->repetition_index;
  const uint32_t root_position_index = thread->root_repetition_index + 1;
  uint32_t prior_occurances = 0;
  // loop over repetition indices range
  for (uint32_t offs = 1; offs <= MIN(end, (uint32_t)pos->fifty); offs++) {
    const uint32_t index = end - offs;
    if (thread->repetition_table[index] != pos->hash_keys.hash_key) {
      continue;
    }

    if (index > root_position_index) {
      return 1;
    }

    if (++prior_occurances == 2) {
      return 1;
    }
  }
  // if no repetition found
  return 0;
}

static inline uint8_t only_pawns(position_t *pos) {
  return !((pos->bitboards[N] | pos->bitboards[n] | pos->bitboards[B] |
            pos->bitboards[b] | pos->bitboards[R] | pos->bitboards[r] |
            pos->bitboards[Q] | pos->bitboards[q]) &
           pos->occupancies[pos->side]);
}

static inline uint32_t pack(move_t m, uint16_t i) {
  const int score = m.score;
  return (uint32_t)(score + (1 << 23)) << 8 | (i ^ 0xff);
}

static inline uint16_t unpack(uint32_t packed) {
  return (packed & 0xff) ^ 0xff;
}

static inline move_t pick_next_best_move(moves *move_list, uint16_t *index) {
  if (*index >= move_list->count)
    return (move_t){0}; // Return dummy if we're out of bounds

  const int initial_index = *index;
  const int len = move_list->count;

  move_t *const moves = move_list->entry;

  uint32_t best_packed = pack(moves[initial_index], initial_index);

  for (int i = initial_index + 1; i < len; ++i) {
    best_packed = MAX(best_packed, pack(moves[i], i));
  }

  const uint16_t best = unpack(best_packed);

  // Swap best with current index
  if (best != initial_index) {
    move_t temp = moves[initial_index];
    moves[initial_index] = moves[best];
    moves[best] = temp;
  }

  // Return and increment index for next call
  return move_list->entry[(*index)++];
}

// Scores noisy moves and splits them into good/bad lists based on SEE
static inline void score_noisy(thread_t *thread, searchstack_t *ss,
                               const unscored_moves *noisy_list,
                               moves *good_noisy, moves *bad_noisy,
                               uint16_t tt_move) {
  position_t *pos = &thread->positions[thread->ply];
  for (uint32_t i = 0; i < noisy_list->count; i++) {
    move_t entry;
    uint16_t move = entry.move = noisy_list->entry[i];

    if (entry.move == tt_move)
      continue;

    const uint8_t source = get_move_source(move);
    const uint8_t target = get_move_target(move);
    const uint8_t source_threatened = is_square_threatened(ss, source);
    const uint8_t target_threatened = is_square_threatened(ss, target);

    int target_piece;
    if (get_move_enpassant(move))
      target_piece = pos->mailbox[pos->side ? target - 8 : target + 8];
    else
      target_piece = pos->mailbox[target];

    entry.score = mvv[target_piece % 6] * MO_MVV_MULT;
    entry.score +=
        thread->capture_history[pos->mailbox[source]][target_piece][target]
                               [source_threatened][target_threatened] *
        MO_CAPT_HIST_MULT;
    entry.score /= 1024;

    const int see_threshold =
        -MO_SEE_THRESHOLD - entry.score / MO_SEE_HISTORY_DIVISER;
    if (SEE(pos, move, see_threshold))
      good_noisy->entry[good_noisy->count++] = entry;
    else
      bad_noisy->entry[bad_noisy->count++] = entry;
  }
}

// Scores quiet moves in place
static inline void score_quiet(thread_t *thread, searchstack_t *ss,
                               const unscored_moves *quiet_in,
                               moves *quiet_list, uint16_t tt_move) {
  position_t *pos = &thread->positions[thread->ply];
  quiet_list->count = quiet_in->count;
  for (uint32_t i = 0; i < quiet_in->count; i++) {
    move_t *entry = &quiet_list->entry[i];
    const uint16_t move = quiet_in->entry[i];
    entry->move = move;

    if (move == tt_move) {
      entry->score = -(1 << 20);
      continue;
    }

    const uint8_t source = get_move_source(move);
    const uint8_t target = get_history_target(move);
    const uint8_t source_threatened = is_square_threatened(ss, source);
    const uint8_t target_threatened = is_square_threatened(ss, target);

    entry->score =
        thread->quiet_history[pos->side][source][target][source_threatened]
                             [target_threatened] *
            MO_QUIET_HIST_MULT +
        get_conthist_score(thread, ss, move, 1) * MO_CONT1_HIST_MULT +
        get_conthist_score(thread, ss, move, 2) * MO_CONT2_HIST_MULT +
        get_conthist_score(thread, ss, move, 4) * MO_CONT4_HIST_MULT +
        thread->pawn_history[pos->hash_keys.pawn_key % 2048]
                            [pos->mailbox[source]][target] *
            MO_PAWN_HIST_MULT;
    entry->score /= 1024;
  }
}

typedef enum {
  STAGE_TABLE = 0,
  STAGE_GENERATE_NOISY,
  STAGE_GOOD_NOISY,
  STAGE_GENERATE_QUIET,
  STAGE_QUIET,
  STAGE_BAD_NOISY,
  STAGE_DONE,
} picker_stage_t;

typedef struct {
  picker_stage_t stage;
  moves good_noisy;
  moves bad_noisy;
  moves quiets;
  uint16_t good_noisy_index;
  uint16_t bad_noisy_index;
  uint16_t quiet_index;
  uint16_t tt_move;
  uint8_t generate_all;
  uint8_t skip_quiets;
  thread_t *thread;
  searchstack_t *ss;
  check_info_t *check_info;
} picker_t;

static inline void init_picker(picker_t *picker, thread_t *thread,
                               searchstack_t *ss, uint16_t tt_move,
                               uint8_t generate_all, check_info_t *check_info) {
  picker->stage = STAGE_TABLE;
  picker->good_noisy.count = 0;
  picker->bad_noisy.count = 0;
  picker->quiets.count = 0;
  picker->good_noisy_index = 0;
  picker->bad_noisy_index = 0;
  picker->quiet_index = 0;
  picker->tt_move = tt_move;
  picker->generate_all = generate_all;
  picker->skip_quiets = 0;
  picker->thread = thread;
  picker->ss = ss;
  picker->check_info = check_info;
}

static inline uint16_t select_next(picker_t *picker) {
  position_t *pos = &picker->thread->positions[picker->thread->ply];

  switch (picker->stage) {

  case STAGE_TABLE:
    picker->stage = STAGE_GENERATE_NOISY;
    if (picker->tt_move != 0 &&
        (picker->generate_all || is_noisy(picker->tt_move)) &&
        is_pseudo_legal(pos, picker->tt_move) && is_legal(pos, picker->tt_move))
      return picker->tt_move;
    /* fallthrough */

  case STAGE_GENERATE_NOISY: {
    unscored_moves tmp;
    generate_noisy(pos, &tmp, 0);
    score_noisy(picker->thread, picker->ss, &tmp, &picker->good_noisy,
                &picker->bad_noisy, picker->tt_move);
    picker->stage = STAGE_GOOD_NOISY;
    /* fallthrough */
  }

  case STAGE_GOOD_NOISY:
    while (picker->good_noisy_index < picker->good_noisy.count)
      return pick_next_best_move(&picker->good_noisy, &picker->good_noisy_index)
          .move;
    if (!picker->generate_all) {
      picker->stage = STAGE_DONE;
      return 0;
    }
    picker->stage = STAGE_GENERATE_QUIET;
    /* fallthrough */

  case STAGE_GENERATE_QUIET:
    if (picker->skip_quiets) {
      picker->stage = STAGE_BAD_NOISY;
    } else {
      unscored_moves tmp;
      generate_quiets(pos, &tmp, 0);
      score_quiet(picker->thread, picker->ss, &tmp, &picker->quiets,
                  picker->tt_move);
      picker->stage = STAGE_QUIET;
    }
    /* fallthrough */

  case STAGE_QUIET:
    if (picker->skip_quiets) {
      picker->stage = STAGE_BAD_NOISY;
    } else {
      while (picker->quiet_index < picker->quiets.count) {
        uint16_t move =
            pick_next_best_move(&picker->quiets, &picker->quiet_index).move;
        if (move != picker->tt_move)
          return move;
      }
      picker->stage = STAGE_BAD_NOISY;
    }
    /* fallthrough */

  case STAGE_BAD_NOISY:
    while (picker->bad_noisy_index < picker->bad_noisy.count)
      return pick_next_best_move(&picker->bad_noisy, &picker->bad_noisy_index)
          .move;
    picker->stage = STAGE_DONE;
    /* fallthrough */

  case STAGE_DONE:
    return 0;

  default:
    return 0;
  }
}

// quiescence search
static inline int16_t quiescence(thread_t *thread, searchstack_t *ss,
                                 int16_t alpha, int16_t beta, uint8_t pv_node) {
  const uint8_t ply = thread->ply;
  // Derive current position from the thread's position stack.
  position_t *pos = &thread->positions[ply];

  // Check on time
  if (check_time(thread)) {
    stop_threads(thread, thread_count);
    return 0;
  }

  // we are too deep, hence there's an overflow of arrays relying on max ply
  // constant
  if (ply > MAX_PLY - 4) {
    // evaluate position
    return evaluate(thread, pos, &thread->accumulator[ply]);
  }

  if (ply > thread->seldepth) {
    thread->seldepth = ply;
  }

  uint16_t best_move = 0;
  uint16_t tt_move = 0;
  int16_t score = NO_SCORE, best_score = NO_SCORE, futility_score = NO_SCORE;
  int16_t raw_static_eval = NO_SCORE;
  int16_t tt_score = NO_SCORE;
  int16_t tt_static_eval = NO_SCORE;
  uint8_t tt_hit = 0;
  uint8_t tt_flag = HASH_FLAG_EXACT;
  uint8_t tt_was_pv = pv_node;

  tt_entry_t *tt_entry = read_hash_entry(pos, &tt_hit);

  if (tt_hit) {
    tt_move = tt_entry->move;
    tt_was_pv |= tt_entry->tt_pv;
    tt_score = score_from_tt(ply, tt_entry->score);
    tt_static_eval = tt_entry->static_eval;
    tt_flag = tt_entry->flag;
  }

  // If we arent in PV node and we hit requirements for cutoff
  // we can return early from search
  if (!pv_node && can_use_score(alpha, beta, tt_score, tt_flag)) {
    return tt_score;
  }

  const uint8_t in_check = !!pos->checkers;

  if (in_check) {
    ss->static_eval = NO_SCORE;
    raw_static_eval = NO_SCORE;
  } else {
    if (tt_hit && tt_static_eval != NO_SCORE) {
      raw_static_eval = tt_static_eval;
      ss->static_eval = best_score =
          adjust_static_eval(thread, raw_static_eval);

      if (tt_score != NO_SCORE && ((tt_flag == HASH_FLAG_EXACT) ||
                                   ((tt_flag == HASH_FLAG_UPPER_BOUND) &&
                                    (tt_score < ss->static_eval)) ||
                                   ((tt_flag == HASH_FLAG_LOWER_BOUND) &&
                                    (tt_score > ss->static_eval)))) {
        best_score = tt_score;
      }
    } else {
      raw_static_eval = evaluate(thread, pos, &thread->accumulator[ply]);
      ss->static_eval = best_score =
          adjust_static_eval(thread, raw_static_eval);
    }

    // fail-hard beta cutoff
    if (best_score >= beta) {
      if (!tt_hit) {
        write_hash_entry(tt_entry, pos, ply, NO_SCORE, raw_static_eval, 0, 0,
                         HASH_FLAG_NONE, tt_was_pv);
      }
      if (!is_decisive(best_score) && !is_decisive(beta)) {
        best_score = (best_score + beta) / 2;
      }
      // node (position) fails high
      return best_score;
    }

    // found a better move
    alpha = MAX(alpha, best_score);

    futility_score = best_score + QS_FUTILITY_THRESHOLD;
  }

  check_info_t check_info = {.valid = 0};
  picker_t picker;
  init_picker(&picker, thread, ss, tt_move, in_check, &check_info);

  unscored_moves capture_list[1];
  capture_list->count = 0;

  uint16_t previous_square = 0;
  uint16_t moves_seen = 0;

  if ((ss - 1)->move != 0) {
    previous_square = get_move_target((ss - 1)->move);
  }

  // loop over moves within a movelist
  uint16_t move;
  while ((move = select_next(&picker)) != 0) {

    if (!is_legal(pos, move)) {
      continue;
    }

    moves_seen++;

    if (!in_check && !is_loss(best_score)) {
      if (!SEE(pos, move, -QS_SEE_THRESHOLD))
        continue;

      if (get_move_target(move) != previous_square) {
        if (moves_seen >= 3 && !is_direct_check(pos, &check_info, move)) {
          continue;
        }
      }

      if (!in_check && get_move_capture(move) && futility_score <= alpha &&
          !SEE(pos, move, 1)) {
        best_score = MAX(best_score, futility_score);
        continue;
      }
    }

    // Copy current ply's position to the next ply slot and advance.
    thread->positions[++thread->ply] = *pos;
    position_t *next_pos = &thread->positions[thread->ply];

    // increment repetition index & store hash key
    thread->repetition_index++;
    thread->repetition_table[thread->repetition_index] =
        next_pos->hash_keys.hash_key;

    // make move on the new ply's position
    make_move(next_pos, move);

    calculate_threats(next_pos, ss + 1);

    update_nnue(next_pos, thread, pos->mailbox, move);

    ss->move = move;
    ss->piece = pos->mailbox[get_move_source(move)];
    ss->continuation_history =
        thread->continuation_history[ss->piece][get_history_target(move)];

    thread->nodes++;

    if (get_move_capture(move)) {
      add_move(capture_list, move);
    }

    // score current move
    score = -quiescence(thread, ss + 1, -beta, -alpha, pv_node);

    // restore ply (position is unchanged at thread->ply, no board restore
    // needed)
    thread->ply--;
    thread->repetition_index--;

    // return 0 if time is up
    if (thread->stopped == 1) {
      return 0;
    }

    if (score > best_score) {
      best_score = score;
      // found a better move
      if (score > alpha) {
        best_move = move;
        // beta cutoff
        if (score < beta) {
          alpha = score;
        } else {
          const int capt_bonus = CAPTURE_HISTORY_QS_BONUS;
          const int capt_malus = -CAPTURE_HISTORY_QS_MALUS;
          for (uint32_t i = 0; i < capture_list->count; ++i) {
            if (capture_list->entry[i] == best_move) {
              update_capture_history(thread, ss, best_move, capt_bonus);
            } else {
              update_capture_history(thread, ss, capture_list->entry[i],
                                     capt_malus);
            }
          }
          break;
        }
      }
    }
  }

  // we don't have any legal moves to make in the current postion
  if (moves_seen == 0) {
    // king is in check
    if (in_check)
      // return mating score (assuming closest distance to mating position)
      return -MATE_VALUE + ply;
  }

  const uint8_t hash_flag =
      best_score >= beta ? HASH_FLAG_LOWER_BOUND : HASH_FLAG_UPPER_BOUND;

  write_hash_entry(tt_entry, pos, ply, best_score, raw_static_eval, 0,
                   best_move, hash_flag, tt_was_pv);

  return best_score;
}

static inline void update_pv(PV_t *pv, uint8_t ply, uint16_t move) {
  const uint8_t child_len = pv->pv_length[ply + 1];
  pv->pv_table[ply][0] = move;
  memcpy(&pv->pv_table[ply][1], pv->pv_table[ply + 1],
         child_len * sizeof(uint16_t));
  pv->pv_length[ply] = child_len + 1;
}

// negamax alpha beta search
static inline int16_t negamax(thread_t *thread, searchstack_t *ss,
                              int16_t alpha, int16_t beta, int depth,
                              uint8_t cutnode, uint8_t pv_node) {
  const uint8_t ply = thread->ply;
  // Derive current position from the thread's position stack.
  position_t *pos = &thread->positions[ply];

  // we are too deep, hence there's an overflow of arrays relying on max ply
  // constant
  if (ply > MAX_PLY - 4) {
    // evaluate position
    return evaluate(thread, pos, &thread->accumulator[ply]);
  }

  // Reset PV Length for this ply so stale continuations aren't inherited
  // if no alpha improvement occurs here.
  thread->pv.pv_length[ply] = 0;

  // variable to store current move's score (from the static evaluation
  // perspective)
  int16_t raw_static_eval = NO_SCORE;

  uint16_t tt_move = 0;
  int16_t tt_score = NO_SCORE;
  int16_t tt_static_eval = NO_SCORE;
  uint8_t tt_hit = 0;
  uint8_t tt_depth = 0;
  uint8_t tt_flag = HASH_FLAG_EXACT;
  ss->tt_pv = ss->excluded_move ? ss->tt_pv : pv_node;

  const uint8_t root_node = ply == 0;
  const uint8_t all_node = !(pv_node || cutnode);

  // Limit depth to MAX_PLY - 1 in case extensions make it too big
  depth = clamp(depth, 0, MAX_PLY - 1);

  if (depth == 0 && ply > thread->seldepth) {
    thread->seldepth = ply;
  }

  if (!root_node) {
    // if position repetition occurs
    if (is_repetition(thread) || pos->fifty >= 100) {
      // return draw score
      return 1 - (thread->nodes & 2);
    }

    // Mate distance pruning
    alpha = MAX(alpha, -MATE_VALUE + (int)ply);
    beta = MIN(beta, MATE_VALUE - (int)ply - 1);
    if (alpha >= beta)
      return alpha;
  }

  // is king in check
  const uint8_t in_check = !!pos->checkers;

  // recursion escape condition
  if (depth <= 0) {
    // run quiescence search
    return quiescence(thread, ss, alpha, beta, pv_node);
  }

  tt_entry_t *tt_entry = read_hash_entry(pos, &tt_hit);

  if (tt_hit) {
    ss->tt_pv |= tt_entry->tt_pv;
    tt_score = score_from_tt(ply, tt_entry->score);
    tt_static_eval = tt_entry->static_eval;
    tt_depth = tt_entry->depth;
    tt_flag = tt_entry->flag;
    tt_move = tt_entry->move;
  }

  // If we arent in excluded move or PV node and we hit requirements for cutoff
  // we can return early from search
  if (!ss->excluded_move && !pv_node && tt_depth >= depth &&
      can_use_score(alpha, beta, tt_score, tt_flag)) {
    if (tt_move != 0 && is_quiet(tt_move) && tt_score >= beta) {
      int16_t bonus =
          MIN(QUIET_HISTORY_MAX_TT,
              (QUIET_HISTORY_TT_FACTOR * depth - QUIET_HISTORY_TT_BASE));
      update_quiet_history(thread, ss, pos->side, tt_move, bonus);
    }
    return tt_score;
  }

  if (in_check) {
    ss->static_eval = NO_SCORE;
    raw_static_eval = NO_SCORE;
    ss->eval = NO_SCORE;
  } else if (ss->excluded_move) {
    raw_static_eval = ss->eval = ss->static_eval;
  } else if (tt_hit) {
    raw_static_eval = tt_static_eval != NO_SCORE
                          ? tt_static_eval
                          : evaluate(thread, pos, &thread->accumulator[ply]);
    ss->eval = ss->static_eval = adjust_static_eval(thread, raw_static_eval);

    if (tt_score != NO_SCORE &&
        ((tt_flag == HASH_FLAG_UPPER_BOUND && tt_score < ss->eval) ||
         (tt_flag == HASH_FLAG_LOWER_BOUND && tt_score > ss->eval) ||
         (tt_flag == HASH_FLAG_EXACT))) {
      ss->eval = tt_score;
    }
  } else {
    raw_static_eval = evaluate(thread, pos, &thread->accumulator[ply]);
    ss->eval = ss->static_eval = adjust_static_eval(thread, raw_static_eval);

    write_hash_entry(tt_entry, pos, ply, NO_SCORE, raw_static_eval, 0, 0,
                     HASH_FLAG_NONE, ss->tt_pv);
  }

  const int16_t correction = correction_value(thread);

  const uint8_t initial_depth = depth;
  int32_t improvement = 0;
  uint8_t opponent_worsening = 0;

  const uint8_t potential_singularity =
      depth >= SE_DEPTH && tt_depth >= depth - SE_DEPTH_REDUCTION &&
      tt_flag != HASH_FLAG_UPPER_BOUND && tt_score != NO_SCORE &&
      !is_loss(tt_score);

  if ((ss - 2)->static_eval != NO_SCORE && !in_check) {
    improvement = ss->static_eval - (ss - 2)->static_eval;
  }
  if (!in_check) {
    opponent_worsening = ss->static_eval + (ss - 1)->static_eval > 1;
  }

  const uint8_t improving = improvement > 0;

  (ss + 2)->cutoff_cnt = 0;

  // Check on time
  if (check_time(thread)) {
    stop_threads(thread, thread_count);
    return 0;
  }

  if (!root_node && !in_check && !ss->excluded_move &&
      (ss - 1)->eval != NO_SCORE) {
    if (is_quiet((ss - 1)->move) && depth < 6) {
      int value = -(ss->static_eval + (ss - 1)->static_eval);
      int bonus = clamp(value, -65, 200);
      update_quiet_history(thread, ss - 1, pos->side ^ 1, (ss - 1)->move,
                           bonus);
    }

    if ((ss - 1)->reduction >= HINDSIGH_REDUCTION_ADD && !opponent_worsening) {
      ++depth;
    }

    if (depth >= 2 && (ss - 1)->reduction >= HINDSIGH_REDUCTION_RED &&
        (ss - 1)->eval != NO_SCORE &&
        ss->static_eval + (ss - 1)->eval > HINDSIGN_REDUCTION_EVAL_MARGIN) {
      --depth;
    }
  }

  // moves seen counter
  uint16_t moves_seen = 0;

  // Razoring
  if (!pv_node && !in_check && !ss->excluded_move && depth <= RAZOR_DEPTH &&
      ss->static_eval + RAZOR_MARGIN * depth < alpha) {
    const int16_t razor_score = quiescence(thread, ss, alpha, beta, NON_PV);
    if (razor_score <= alpha) {
      return razor_score;
    }
  }

  // Reverse Futility Pruning
  if (!ss->tt_pv && !ss->excluded_move && depth <= RFP_DEPTH &&
      !is_loss(beta) && !is_win(ss->eval) &&
      ss->eval >= beta + RFP_BASE_MARGIN + RFP_MARGIN * depth -
                      RFP_IMPROVING * improving -
                      RFP_OPP_WORSENING * opponent_worsening) {
    // evaluation margin substracted from static evaluation score
    return beta + (ss->eval - beta) / 3;
  }

  // Null Move Pruning
  if (cutnode && !in_check && !ss->excluded_move && !ss->null_move &&
      ply > thread->nmp_min_ply && ss->eval >= beta &&
      ss->static_eval >= beta - NMP_MULTIPLIER * depth + NMP_BASE_ADD &&
      ss->eval >= ss->static_eval && !is_loss(beta) && !only_pawns(pos)) {
    const int R = MIN((depth * NMP_DIVISER + NMP_BASE_REDUCTION) / 256, depth);

    // Copy current position to the next ply slot and advance.
    null_move_copy_accumulator(thread, ply, ply + 1);
    thread->positions[++thread->ply] = *pos;
    position_t *null_pos = &thread->positions[thread->ply];

    // increment repetition index & store hash key
    thread->repetition_index++;
    thread->repetition_table[thread->repetition_index] =
        null_pos->hash_keys.hash_key;

    // hash enpassant if available
    if (null_pos->enpassant != no_sq)
      null_pos->hash_keys.hash_key ^= keys.enpassant_keys[null_pos->enpassant];

    // reset enpassant capture square
    null_pos->enpassant = no_sq;

    // switch the side, literally giving opponent an extra move to make
    null_pos->side ^= 1;

    // hash the side
    null_pos->hash_keys.hash_key ^= keys.side_key;

    prefetch_hash_entry(null_pos->hash_keys.hash_key);

    ss->move = 0;
    ss->piece = NO_PIECE;
    null_pos->checkers = 0;
    null_pos->checker_count = 0;
    (ss + 1)->null_move = 1;
    ss->continuation_history = thread->continuation_history[0][0];

    calculate_threats(null_pos, ss + 1);

    /* search moves with reduced depth to find beta cutoffs
       depth - 1 - R where R is a reduction limit */
    const int16_t score =
        -negamax(thread, ss + 1, -beta, -beta + 1, depth - R, !cutnode, NON_PV);

    (ss + 1)->null_move = 0;

    // restore ply (original position at thread->ply is unchanged)
    thread->ply--;
    thread->repetition_index--;

    // return 0 if time is up
    if (thread->stopped == 1) {
      return 0;
    }

    // fail-hard beta cutoff
    if (score >= beta && !is_win(score)) {
      if (thread->nmp_min_ply != 0 || depth <= 14) {
        return score;
      }
      thread->nmp_min_ply = ply + 3 * (depth - R) / 4;

      const int16_t verification_score =
          negamax(thread, ss, beta - 1, beta, depth - R, 0, 0);

      thread->nmp_min_ply = 0;

      if (verification_score >= beta) {
        return verification_score;
      }
    }
  }

  const int16_t probcut_beta = beta + PROBCUT_MARGIN;

  check_info_t check_info = {.valid = 0};

  // ProbCut pruning
  if (!pv_node && !in_check && !ss->excluded_move && depth >= PROBCUT_DEPTH &&
      !is_win(beta) &&
      (!tt_hit || tt_depth + 3 < depth ||
       (tt_score >= probcut_beta && !is_decisive(tt_score)))) {
    const int probcut_depth = MAX(1, depth - PROBCUT_SHALLOW_DEPTH - 1);

    // Generate captures and good promotions for ProbCut
    picker_t probcut_picker;
    init_picker(&probcut_picker, thread, ss, 0, 0, &check_info);

    // Try moves that look promising
    uint16_t move;
    while ((move = select_next(&probcut_picker)) != 0) {

      // Skip moves that don't pass SEE threshold
      if (!SEE(pos, move, probcut_beta - ss->static_eval)) {
        continue;
      }

      if (!is_legal(pos, move)) {
        continue;
      }

      // Copy current position to the next ply slot and advance.
      thread->positions[++thread->ply] = *pos;
      position_t *next_pos = &thread->positions[thread->ply];

      // increment repetition index & store hash key
      thread->repetition_index++;
      thread->repetition_table[thread->repetition_index] =
          next_pos->hash_keys.hash_key;

      // make move on the new ply's position
      make_move(next_pos, move);

      calculate_threats(next_pos, ss + 1);
      update_nnue(next_pos, thread, pos->mailbox, move);

      ss->move = move;
      ss->piece = pos->mailbox[get_move_source(move)];
      ss->continuation_history =
          thread->continuation_history[ss->piece][get_history_target(move)];

      thread->nodes++;

      // Shallow search with raised beta
      int16_t probcut_score =
          -quiescence(thread, ss + 1, -probcut_beta, -probcut_beta + 1, NON_PV);

      // If qsearch doesn't fail high, try a deeper search
      if (probcut_score >= probcut_beta) {
        probcut_score =
            -negamax(thread, ss + 1, -probcut_beta, -probcut_beta + 1,
                     probcut_depth, !cutnode, NON_PV);
      }

      // Restore ply (original position at thread->ply is unchanged)
      thread->ply--;
      thread->repetition_index--;

      // Check if we need to stop
      if (thread->stopped == 1) {
        return 0;
      }

      // If shallow search failed high, we can prune
      if (probcut_score >= probcut_beta) {
        // Store in transposition table
        write_hash_entry(tt_entry, pos, ply, probcut_score, raw_static_eval,
                         probcut_depth + 1, move, HASH_FLAG_LOWER_BOUND,
                         ss->tt_pv);
        return probcut_score;
      }
    }
  }

  // Internal Iterative Reductions
  if (!root_node && !all_node && !ss->excluded_move && depth >= IIR_DEPTH &&
      (!tt_move || tt_depth < depth - IIR_DEPTH_REDUCTION ||
       tt_flag == HASH_FLAG_UPPER_BOUND)) {
    depth--;
  }

  int extensions = 0;

  // Singular Extensions
  // A rather simple idea that if our TT move is accurate we run a reduced
  // search to see if we can beat this score. If not we extend the TT move
  // search
  if (!root_node && !ss->excluded_move && tt_move && potential_singularity) {
    const int s_beta = tt_score - (SE_BETA_BASE + SE_BETA_MULTIPLIER *
                                                      (ss->tt_pv && !pv_node)) *
                                      depth / SE_BETA_DIVISOR;
    const int s_depth = depth / 2;

    ss->excluded_move = tt_move;

    // Singular search at the same ply (thread->ply is unchanged)
    const int16_t s_score =
        negamax(thread, ss, s_beta - 1, s_beta, s_depth, cutnode, NON_PV);

    ss->excluded_move = 0;

    // No move beat tt score so we extend the search
    if (s_score < s_beta) {
      const int16_t double_margin =
          SE_DOUBLE_MARGIN + SE_PV_DOUBLE_MARGIN * pv_node -
          SE_DOUBLE_CORR_MARGIN * abs(correction) / 1024;
      const int16_t triple_margin =
          SE_TRIPLE_MARGIN - SE_TRIPLE_CORR_MARGIN * abs(correction) / 1024;
      extensions++;
      extensions += s_score < s_beta - double_margin;
      extensions += s_score < s_beta - triple_margin;
    }

    // Multicut: Singular search failed high so if singular beta beats our
    // beta we can assume the main search will also fail high and thus we can
    // just cutoff here
    else if (s_beta >= beta) {
      return s_beta;
    }

    // Negative Extensions
    else if (tt_score >= beta || cutnode) {
      extensions -= 3;
    }
  }
  // Low Depth Singular Extensions (LDSE)
  else if (depth <= 7 && !in_check && ss->static_eval <= alpha - LDSE_MARGIN &&
           tt_flag == HASH_FLAG_LOWER_BOUND) {
    extensions = 1;
  }

  picker_t picker;
  init_picker(&picker, thread, ss, tt_move, 1, &check_info);

  unscored_moves quiet_list[1];
  unscored_moves capture_list[1];
  quiet_list->count = 0;
  capture_list->count = 0;

  int16_t best_score = NO_SCORE;

  uint16_t best_move = 0;

  uint8_t bound = HASH_FLAG_UPPER_BOUND;

  // loop over moves within a movelist
  uint16_t move;
  while ((move = select_next(&picker)) != 0) {
    if (root_node && limits.search_moves_set) {
      uint32_t i = 0;
      while (i < limits.search_moves.count &&
             limits.search_moves.entry[i] != move)
        ++i;
      if (i == limits.search_moves.count)
        continue;
    }
    uint8_t quiet = is_quiet(move);

    if (move == ss->excluded_move) {
      continue;
    }

    if (!is_legal(pos, move)) {
      continue;
    }

    moves_seen++;

    uint8_t target_square = get_move_enpassant(move) == 0
                                ? get_move_target(move)
                            : pos->side ? get_move_target(move) - 8
                                        : get_move_target(move) + 8;

    const int16_t quiet_history =
        thread
            ->quiet_history[pos->side][get_move_source(move)]
                           [get_history_target(move)]
                           [is_square_threatened(ss, get_move_source(move))]
                           [is_square_threatened(ss, get_history_target(move))];
    const int16_t conthist_1ply = get_conthist_score(thread, ss, move, 1);
    const int16_t conthist_2ply = get_conthist_score(thread, ss, move, 2);
    const int16_t capture_history =
        thread->capture_history[pos->mailbox[get_move_source(move)]]
                               [pos->mailbox[target_square]][target_square]
                               [is_square_threatened(ss, get_move_source(move))]
                               [is_square_threatened(ss, target_square)];
    const int16_t mvv_value = mvv[pos->mailbox[target_square] % 6];

    ss->history_score = quiet ? quiet_history * SEARCH_QUIET_HIST_MULT +
                                    conthist_1ply * SEARCH_CONT1_HIST_MULT +
                                    conthist_2ply * SEARCH_CONT2_HIST_MULT
                              : capture_history * SEARCH_CAPT_HIST_MULT +
                                    mvv_value * SEARCH_MVV_MULT;
    ss->history_score /= 1024;

    int reduction = lmr[quiet][depth][MIN(255, moves_seen)];

    if (!root_node && !is_loss(best_score)) {
      const int lmp_treshold =
          lmp_margin[improving || ss->static_eval >= beta + LMP_BETA_MARGIN]
                    [initial_depth];

      // Late Move Pruning
      if (!pv_node && quiet &&
          moves_seen >=
              lmp_treshold + ss->history_score / LMP_HISTORY_DIVISOR &&
          !only_pawns(pos)) {
        picker.skip_quiets = 1;
      }

      const int lmr_depth = MAX(1, depth - 1 - MAX(reduction / 1024, 1));
      // Futility Pruning
      if (lmr_depth <= FP_DEPTH && !in_check && quiet &&
          ss->static_eval + lmr_depth * FP_MULTIPLIER + FP_ADDITION +
                  ss->history_score / FP_HISTORY_DIVISOR <=
              alpha &&
          !is_direct_check(pos, &check_info, move)) {
        picker.skip_quiets = 1;
        continue;
      }

      int noisy_futility_margin = ss->static_eval + BNFP_MARGIN * depth +
                                  ss->history_score / BNFP_DIVISOR;
      if (!in_check && depth < 10 && picker.stage == STAGE_BAD_NOISY &&
          noisy_futility_margin <= alpha &&
          !is_direct_check(pos, &check_info, move)) {
        break;
      }

      int see_treshold;
      if (!get_move_capture(move)) {
        see_treshold = ((SEE_QUIET_QUAD * depth * depth -
                         SEE_QUIET_LINEAR * depth + SEE_QUIET_CONST) >>
                        8) -
                       ss->history_score / SEE_QUIET_HISTORY_DIVISOR;
      } else {
        see_treshold = -SEE_CAPTURE * depth * depth -
                       ss->history_score / SEE_NOISY_HISTORY_DIVISOR;
      }

      see_treshold = MIN(see_treshold, 0);

      // SEE PVS Pruning
      if (depth <= SEE_DEPTH && !SEE(pos, move, see_treshold))
        continue;
    }

    // Copy current position to the next ply slot and advance.
    thread->positions[++thread->ply] = *pos;
    position_t *next_pos = &thread->positions[thread->ply];

    // increment repetition index & store hash key
    thread->repetition_index++;
    thread->repetition_table[thread->repetition_index] =
        next_pos->hash_keys.hash_key;

    // make move on the new ply's position
    make_move(next_pos, move);

    calculate_threats(next_pos, ss + 1);

    update_nnue(next_pos, thread, pos->mailbox, move);

    ss->move = move;
    ss->piece = pos->mailbox[get_move_source(move)];
    ss->continuation_history =
        thread->continuation_history[ss->piece][get_history_target(move)];

    // increment nodes count
    thread->nodes++;

    if (quiet) {
      add_move(quiet_list, move);
    } else {
      add_move(capture_list, move);
    }

    const uint64_t nodes_before_search = thread->nodes;

    // PVS & LMR
    int new_depth = moves_seen == 1 ? depth + extensions - 1 : depth - 1;

    int16_t score = NO_SCORE;

    // LMR
    if (depth >= 2 && moves_seen > 1 + root_node) {
      int R = reduction;
      R += !pv_node * LMR_PV_NODE;
      if (quiet) {
        R -= (quiet_history * LMR_HISTORY_QUIET +
              conthist_1ply * LMR_HISTORY_QUIET +
              conthist_2ply * LMR_HISTORY_QUIET) /
             1024;
      } else {
        R -= (capture_history * LMR_HISTORY_NOISY +
              mvv_value * LMR_HISTORY_NOISY) /
             1024;
      }
      R += cutnode * LMR_CUTNODE;
      R -= (tt_depth >= depth) * LMR_TT_DEPTH;
      R -= ss->tt_pv * LMR_TT_PV;
      R += (ss->tt_pv && tt_hit && tt_score <= alpha) * LMR_TT_SCORE;
      R -= (ss->tt_pv && cutnode) * LMR_TT_PV_CUTNODE;
      R -= !!next_pos->checkers * LMR_IN_CHECK; // check on the new position
      R += (ss->cutoff_cnt > 3) * LMR_CUTOFF_CNT;
      R -= improving * LMR_IMPROVING;
      R += (bound == HASH_FLAG_EXACT) * LMR_HASH_FLAG_EXACT;
      R -= LMR_CORRECTION * abs(correction) / 1024;

      ss->reduction = R;

      R = R / 1024;
      int reduced_depth = MAX(1, MIN(new_depth - R, new_depth + 1)) + pv_node;

      score = -negamax(thread, ss + 1, -alpha - 1, -alpha, reduced_depth, 1,
                       NON_PV);
      ss->reduction = 0;

      if (score > alpha && R != 0) {
        if (!root_node) {
          new_depth += (score > best_score + LMR_DEEPER_MARGIN);
          new_depth -= (score < best_score + LMR_SHALLOWER_MARGIN);
        }

        if (new_depth > reduced_depth) {
          score = -negamax(thread, ss + 1, -alpha - 1, -alpha, new_depth,
                           !cutnode, NON_PV);
        }
      }
      // Full Depth Search
    } else if (!pv_node || moves_seen > 1) {
      score = -negamax(thread, ss + 1, -alpha - 1, -alpha, new_depth, !cutnode,
                       NON_PV);
    }

    // Principal Variation Search
    if (pv_node && (moves_seen == 1 || score > alpha)) {
      score = -negamax(thread, ss + 1, -beta, -alpha, new_depth, 0, PV_NODE);
    }

    // restore ply (original position at thread->ply is unchanged)
    thread->ply--;
    thread->repetition_index--;

    if (thread->index == 0 && root_node) {
      nodes_spent_table[move >> 4] += thread->nodes - nodes_before_search;
    }

    // return 0 if time is up
    if (thread->stopped == 1) {
      return 0;
    }

    // found a better move
    if (score > best_score) {
      best_score = score;
      if (score > alpha) {
        best_move = move;

        if (pv_node)
          update_pv(&thread->pv, ply, move);

        // fail-hard beta cutoff
        if (score >= beta) {
          bound = HASH_FLAG_LOWER_BOUND;
          // on quiet moves
          if (is_quiet(best_move)) {
            const int history_depth = depth + (!in_check && ss->eval <= score);
            const int cont_bonus =
                MIN(CONT_HISTORY_BASE_BONUS +
                        CONT_HISTORY_FACTOR_BONUS * history_depth,
                    CONT_HISTORY_BONUS_MAX);
            const int cont_malus =
                -MIN(CONT_HISTORY_BASE_MALUS +
                         CONT_HISTORY_FACTOR_MALUS * history_depth,
                     CONT_HISTORY_MALUS_MAX);

            const int quiet_bonus =
                MIN(QUIET_HISTORY_BASE_BONUS +
                        QUIET_HISTORY_FACTOR_BONUS * history_depth,
                    QUIET_HISTORY_BONUS_MAX);
            const int quiet_malus =
                -MIN(QUIET_HISTORY_BASE_MALUS +
                         QUIET_HISTORY_FACTOR_MALUS * history_depth,
                     QUIET_HISTORY_MALUS_MAX);

            const int pawn_bonus =
                MIN(PAWN_HISTORY_BASE_BONUS +
                        PAWN_HISTORY_FACTOR_BONUS * history_depth,
                    PAWN_HISTORY_BONUS_MAX);
            const int pawn_malus =
                -MIN(PAWN_HISTORY_BASE_MALUS +
                         PAWN_HISTORY_FACTOR_MALUS * history_depth,
                     PAWN_HISTORY_MALUS_MAX);
            for (uint32_t i = 0; i < quiet_list->count; ++i) {
              const uint16_t move = quiet_list->entry[i];
              if (move == best_move) {
                update_continuation_histories(thread, ss, best_move,
                                              cont_bonus);
                update_pawn_history(thread, best_move, pawn_bonus);
                update_quiet_history(thread, ss, pos->side, best_move,
                                     quiet_bonus);
              } else {
                update_continuation_histories(thread, ss, move, cont_malus);
                update_pawn_history(thread, move, pawn_malus);
                update_quiet_history(thread, ss, pos->side, move, quiet_malus);
              }
            }
          }

          const int capt_bonus = MIN(CAPTURE_HISTORY_BASE_BONUS +
                                         CAPTURE_HISTORY_FACTOR_BONUS * depth,
                                     CAPTURE_HISTORY_BONUS_MAX);
          const int capt_malus = -MIN(CAPTURE_HISTORY_BASE_MALUS +
                                          CAPTURE_HISTORY_FACTOR_MALUS * depth,
                                      CAPTURE_HISTORY_MALUS_MAX);
          for (uint32_t i = 0; i < capture_list->count; ++i) {
            if (capture_list->entry[i] == best_move) {
              update_capture_history(thread, ss, best_move, capt_bonus);
            } else {
              update_capture_history(thread, ss, capture_list->entry[i],
                                     capt_malus);
            }
          }
          ss->cutoff_cnt++;
          break;
        }

        bound = HASH_FLAG_EXACT;
        alpha = score;
      }
    }
  }

  // we don't have any legal moves to make in the current postion
  if (moves_seen == 0) {
    // king is in check
    if (in_check)
      // return mating score (assuming closest distance to mating position)
      return -MATE_VALUE + ply;

    // king is not in check
    else
      // return stalemate score
      return 0;
  }

  if (!root_node && best_score >= beta && !is_decisive(best_score)) {
    best_score = (best_score * depth + beta) / (depth + 1);
  }

  if (!ss->excluded_move) {
    // store hash entry with the score equal to alpha
    write_hash_entry(tt_entry, pos, ply, best_score, raw_static_eval, depth,
                     best_move, bound, ss->tt_pv);
  }

  if (!in_check &&
      !(get_move_capture(best_move) || is_move_promotion(best_move)) &&
      (bound != HASH_FLAG_LOWER_BOUND || best_score > raw_static_eval) &&
      (bound != HASH_FLAG_UPPER_BOUND || best_score <= raw_static_eval)) {
    update_corrhist(thread, raw_static_eval, best_score, depth);
  }

  // node (position) fails low
  return best_score;
}

static void print_thinking(thread_t *threads, uint16_t thread_id, int16_t score,
                           uint8_t current_depth) {
  const uint64_t nodes = total_nodes(threads, thread_count);
  const uint64_t time = get_time_ms() - threads[0].starttime;
  const uint64_t nps = (nodes / fmax(time, 1)) * 1000;

  printf("info depth %d seldepth %d score ", current_depth,
         threads[thread_id].seldepth);

  if (score > -MATE_VALUE && score < -MATE_SCORE) {
    printf("mate %d ", -(MATE_VALUE - abs(score) + 1) / 2);
  } else if (score > MATE_SCORE && score < MATE_VALUE) {
    printf("mate %d ", (MATE_VALUE - abs(score) + 1) / 2);
  } else {
    if (disable_norm) {
      printf("cp %d ", score);
    } else {
      position_t *pos = &threads[thread_id].positions[threads[thread_id].ply];
      const uint16_t material =
          1 * popcount(pos->bitboards[p] | pos->bitboards[P]) +
          3 * popcount(pos->bitboards[n] | pos->bitboards[N]) +
          3 * popcount(pos->bitboards[b] | pos->bitboards[B]) +
          5 * popcount(pos->bitboards[r] | pos->bitboards[R]) +
          9 * popcount(pos->bitboards[q] | pos->bitboards[Q]);
      const int16_t norm_score = wdl_normalize_score(score, material);
      printf("cp %d ", norm_score);
    }
  }
  printf("nodes %" PRIu64 " ", nodes);
  printf("nps %" PRIu64 " ", nps);
  printf("hashfull %d ", hash_full());
  printf("time %" PRIu64 " ", time);
  printf("pv ");

  // loop over the moves within a PV line
  for (int count = 0; count < threads[thread_id].pv.pv_length[0]; count++) {
    // print PV move
    print_move(threads[thread_id].pv.pv_table[0][count]);
    printf(" ");
  }

  // print new line
  printf("\n");
}

void *iterative_deepening(void *thread_void) {
  thread_t *thread = (thread_t *)thread_void;
  position_t *pos = &thread->positions[0];

  uint16_t prev_best_move = 0;
  int16_t average_score = NO_SCORE;
  uint8_t best_move_stability = 0;
  uint8_t eval_stability = 0;

  // iterative deepening
  for (thread->depth = 1; thread->depth <= limits.depth; thread->depth++) {
    // if time is up
    if (thread->stopped == 1) {
      // stop calculating and return best move so far
      break;
    }

    // define initial alpha beta bounds
    int16_t alpha = -INF;
    int16_t beta = INF;

    searchstack_t ss[MAX_PLY + 10];
    for (int i = 0; i < MAX_PLY + 10; ++i) {
      ss[i].excluded_move = 0;
      ss[i].static_eval = NO_SCORE;
      ss[i].eval = NO_SCORE;
      ss[i].history_score = 0;
      ss[i].move = 0;
      ss[i].piece = NO_PIECE;
      ss[i].null_move = 0;
      ss[i].reduction = 0;
      ss[i].tt_pv = 0;
      ss[i].cutoff_cnt = 0;
    }

    calculate_threats(pos, ss + 7);

    thread->seldepth = 0;

    uint16_t window = ASP_WINDOW;

    uint8_t fail_high_count = 0;

    if (thread->depth >= ASP_DEPTH) {
      window += thread->score * thread->score / ASP_WINDOW_DIVISER;

      alpha = MAX(-INF, thread->score - window);
      beta = MIN(INF, thread->score + window);
    }

    const int16_t prev_score = thread->score;
    const uint8_t pv_length = thread->pv.pv_length[0];
    uint16_t prev_pv[MAX_PLY];
    memcpy(prev_pv, thread->pv.pv_table[0], pv_length * sizeof(int16_t));

    while (true) {

      if (check_time(thread)) {
        stop_threads(thread, thread_count);
        break;
      }

      if (thread->stopped) {
        break;
      }

      // find best move within a given position
      // negamax reads root position from thread->positions[0] via
      // thread->ply==0
      thread->score =
          negamax(thread, ss + 7, alpha, beta,
                  MAX(thread->depth - fail_high_count, 1), 0, PV_NODE);

      // We hit an aspiration window cut-off before time ran out and we jumped
      // to another depth with wider search which we didnt finish
      if (thread->stopped) {
        thread->score = prev_score;
        thread->pv.pv_length[0] = pv_length;
        memcpy(thread->pv.pv_table[0], prev_pv, pv_length * sizeof(int16_t));
        return NULL;
      }

      if (thread->score <= alpha) {
        beta = (alpha + beta) / 2;

        alpha = MAX(-INF, alpha - window);
        fail_high_count = 0;
        window += ASP_WINDOW_FAIL_LOW * window / 128;
      }

      else if (thread->score >= beta) {
        beta = MIN(INF, beta + window);

        window += ASP_WINDOW_FAIL_HIGH * window / 128;

        if (alpha < 2000) {
          ++fail_high_count;
        }
      } else {
        average_score = average_score == NO_SCORE
                            ? thread->score
                            : (average_score + thread->score) / 2;
        break;
      }
    }

    if (!thread->stopped) {
      thread->completed_depth = thread->depth;
    }

    if (thread->index == 0) {
      if (thread->pv.pv_table[0][0] == prev_best_move) {
        best_move_stability = MIN(best_move_stability + 1, 4);
      } else {
        prev_best_move = thread->pv.pv_table[0][0];
        best_move_stability = 0;
      }

      if (thread->score > average_score - EVAL_STABILITY_VAR &&
          thread->score < average_score + EVAL_STABILITY_VAR) {
        eval_stability = MIN(eval_stability + 1, 8);
      } else {
        eval_stability = 0;
      }

      if (limits.timeset && thread->depth > 7) {
        scale_time(thread, best_move_stability, eval_stability,
                   thread->pv.pv_table[0][0]);
      }
    }

    if (thread->index == 0 &&
        ((limits.timeset && get_time_ms() >= limits.soft_limit) ||
         (limits.nodes_set && thread->nodes >= limits.node_limit_soft))) {
      stop_threads(thread, thread_count);
    }

    if (thread->index == 0 && !minimal) {
      // if PV is available
      if (thread->pv.pv_length[0]) {
        // print search info
        print_thinking(thread, 0, thread->score, thread->depth);
      }
    }

    if (thread->stopped) {
      return NULL;
    }
  }
  return NULL;
}

int select_thread(thread_t *threads) {
  if (thread_count == 1) {
    return 0;
  }

  int min_score = INT_MAX;
  int first_valid_thread = -1;

  // Find minimal score and first valid thread
  for (int i = 0; i < thread_count; i++) {
    const thread_t *thread = &threads[i];
    if (thread->completed_depth == 0 || thread->pv.pv_table[0][0] == 0) {
      continue;
    }
    if (first_valid_thread == -1) {
      first_valid_thread = i;
    }
    if (thread->score < min_score) {
      min_score = thread->score;
    }
  }

  if (first_valid_thread == -1)
    return 0;

  int best_thread = first_valid_thread;
  int64_t best_votes = -1;

  // Cast votes and elect based on votes the best thread
  for (int i = 0; i < thread_count; i++) {
    const thread_t *thread = &threads[i];
    if (thread->completed_depth == 0 || thread->pv.pv_table[0][0] == 0) {
      continue;
    }
    uint16_t move = thread->pv.pv_table[0][0];
    int64_t move_votes = 0;
    for (int j = 0; j < thread_count; j++) {
      const thread_t *other = &threads[j];
      if (other->completed_depth == 0 || other->pv.pv_table[0][0] != move) {
        continue;
      }
      move_votes +=
          (int64_t)(other->score - min_score + 20) * other->completed_depth;
    }
    if (move_votes > best_votes) {
      best_thread = i;
      best_votes = move_votes;
    }
  }

  return best_thread;
}

// search position for the best move
// TODO: Pass in const ply so we can always restore it to
// original without search changing it
void search_position(position_t *pos, thread_t *threads) {
  increment_tt_age();

  pthread_t pthreads[thread_count];
  const uint32_t root_repetition_index = threads[0].root_repetition_index;
  for (int i = 0; i < thread_count; ++i) {
    threads[i].nodes = 0;
    threads[i].stopped = 0;
    threads[i].positions[threads[0].ply] = *pos;
    threads[i].ply = threads[0].ply;
    threads[i].score = -INF;
    threads[i].quit = 0;
    threads[i].nmp_min_ply = 0;
    threads[i].completed_depth = 0;
    threads[i].root_repetition_index = root_repetition_index;
    memset(&threads[i].pv, 0, sizeof(threads[i].pv));
    if (limits.search_moves_set)
      threads[i].pv.pv_table[0][0] = limits.search_moves.entry[0];
    memset(&threads[i].neurons, 0, sizeof(simd_t));
    init_accumulator(pos, threads[i].accumulator);
    init_finny_tables(&threads[i], pos);
    if (i > 0) {
      threads[i].repetition_index = threads[0].repetition_index;
      memcpy(threads[i].repetition_table, threads[0].repetition_table,
             sizeof(threads[0].repetition_table));
    }
  }

  // clear helper data structures for search
  memset(nodes_spent_table, 0, sizeof(nodes_spent_table));

  for (int thread_index = 1; thread_index < thread_count; ++thread_index) {
    pthread_create(&pthreads[thread_index], NULL, &iterative_deepening,
                   &threads[thread_index]);
  }

  iterative_deepening(&threads[0]);

  stop_threads(threads, thread_count);

  for (int i = 1; i < thread_count; ++i) {
    pthread_join(pthreads[i], NULL);
  }

  int best_thread = 0;

  if (thread_count > 1) {
    best_thread = select_thread(threads);
  }

  if (threads[best_thread].pv.pv_length[0] > 0 &&
      (best_thread != 0 || minimal || threads[0].completed_depth == 0)) {
    print_thinking(threads, best_thread, threads[best_thread].score,
                   MAX(1, threads[best_thread].completed_depth));
  }

  // print best move
  printf("bestmove ");
  if (threads[best_thread].pv.pv_table[0][0]) {
    print_move(threads[best_thread].pv.pv_table[0][0]);
  } else {
    printf("(none)");
  }
  printf("\n");
}
