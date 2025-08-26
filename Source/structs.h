#ifndef STRUCTS_H
#define STRUCTS_H

#include "arch.h"
#include "bitboards.h"
#include <stdint.h>
#include <stddef.h>

#define MAX_PLY 254

typedef struct spsa {
  void *value;
  union {
    int64_t min_int;
    double min_float;
  } min;
  union {
    int64_t max_int;
    double max_float;
  } max;
  double rate;
  void (*func)(void);
  char name[50];
  uint8_t is_float;
  uint8_t tunable;
} spsa_t;

typedef struct tt_entry {
  uint16_t hash_key; // "almost" unique chess position identifier
  uint16_t move;
  int16_t score; // score (alpha/beta/PV)
  int16_t static_eval;
  uint8_t depth;    // current search depth
  uint8_t flag : 2; // flag the type of node (fail-low/fail-high/PV)
  uint8_t tt_pv : 1;
  uint8_t age : 5;  // generation counter; wraps at 32
} tt_entry_t;

typedef struct tt_bucket {
  tt_entry_t tt_entries[3];
  uint16_t padding;
} tt_bucket_t;

typedef struct move {
  int score;
  uint16_t move;
} move_t;

// scored move list structure
typedef struct moves {
  move_t entry[280];
  uint32_t count;
} moves;

// unscored move list structure
typedef struct unscored_moves {
  uint16_t entry[280];
  uint32_t count;
} unscored_moves;

typedef struct keys {
  uint64_t piece_keys[13][64];
  uint64_t enpassant_keys[64];
  uint64_t castle_keys[16];
  uint64_t side_key;
} keys_t;

typedef struct simd {
  _Alignas(64) int8_t l1_neurons[L1_SIZE];
  _Alignas(64) int l2_neurons[L2_SIZE];
  _Alignas(64) float l3_neurons[L3_SIZE];
  _Alignas(64) float l2_floats[2 * L2_SIZE];
} simd_t;

typedef struct accumulator {
  _Alignas(64) int16_t psqt_accumulator[2][L1_SIZE];
  _Alignas(64) int16_t threat_accumulator[2][L1_SIZE];
} accumulator_t;

typedef struct finny_table {
  accumulator_t accumulators;
  uint64_t bitboards[2][12];
} finny_table_t;

typedef struct {
  int w_idx[384];
  int b_idx[384];
  int w_count;
  int b_count;
} threat_list_t;

typedef struct hash_keys {
  uint64_t hash_key;
  uint64_t pawn_key;
  uint64_t non_pawn_key[2];
} hash_keys_t;

typedef struct lazy_acc_state {
  uint8_t  dirty;
  uint8_t  psqt_needs_refresh;   // Replaces needs_refresh
  uint8_t  threat_needs_refresh; // New flag for unbucketed threats
  uint8_t  side;
  uint8_t  color_flag;
  uint8_t  white_king_sq;
  uint8_t  black_king_sq;
  uint8_t  white_bucket;
  uint8_t  black_bucket;
  uint8_t  moving_piece;
  uint8_t  captured_piece;
  uint16_t move;
  uint64_t bitboards[12];
} lazy_acc_state_t;

typedef struct position {
  uint64_t bitboards[12];
  uint64_t occupancies[3];
  uint64_t blockers[2];
  hash_keys_t hash_keys;
  uint64_t checkers;
  uint16_t fullmove;
  uint8_t checker_count;
  uint8_t fifty;
  uint8_t mailbox[64];
  uint8_t side;
  uint8_t enpassant;
  uint8_t castle;
  uint8_t castle_rook_sq[2][2];
} position_t;

typedef struct PV {
  uint8_t pv_length[MAX_PLY + 1];
  uint16_t pv_table[MAX_PLY + 1][MAX_PLY + 1];
} PV_t;

typedef struct searchinfo {
  simd_t neurons;
  finny_table_t finny_tables[2][KING_BUCKETS];
  accumulator_t accumulator[MAX_PLY + 10];
  uint64_t nodes;
  uint64_t starttime;
  position_t positions[MAX_PLY + 10];
  uint8_t ply;
  uint64_t repetition_table[2000];
  uint32_t repetition_index;
  uint32_t root_repetition_index;
  uint32_t nmp_min_ply;
  PV_t pv;
  uint16_t index;
  int16_t score;
  int16_t correction_history[2][16384];
  int16_t b_non_pawn_correction_history[2][16384];
  int16_t w_non_pawn_correction_history[2][16384];
  int16_t quiet_history[2][64][64][2][2];
  int16_t contcorr_history[13][64][12][64];
  int16_t continuation_history[13][64][12][64];
  int16_t capture_history[12][13][64][2][2];
  int16_t pawn_history[2048][12][64];
  lazy_acc_state_t lazy[MAX_PLY + 10];
  uint8_t depth;
  uint8_t seldepth;
  uint8_t completed_depth;
  uint8_t stopped;
  uint8_t quit;
} thread_t;

typedef struct threats {
  uint64_t pawn_threats;
  uint64_t knight_threats;
  uint64_t bishop_threats;
  uint64_t rook_threats;
  uint64_t queen_threats;
  uint64_t king_threats;
} threats_t;

typedef struct limits {
  unscored_moves search_moves;
  uint8_t search_moves_set;
  uint64_t soft_limit;
  uint64_t hard_limit;
  uint64_t node_limit_soft;
  uint64_t node_limit_hard;
  uint64_t start_time;
  int64_t time;
  int32_t inc;
  uint32_t base_soft;
  uint32_t max_time;
  uint16_t movestogo;
  uint8_t depth;
  uint8_t timeset;
  uint8_t nodes_set;
} limits_t;

typedef struct searchthread {
  position_t *pos;
  thread_t *threads;
  char line[10000];
} searchthreadinfo_t;

typedef struct searchstack {
  threats_t threats;
  int32_t cutoff_cnt;
  uint16_t excluded_move;
  uint16_t move;
  int16_t static_eval;
  int16_t eval;
  int16_t reduction;
  int16_t (*continuation_history)[64];
  int history_score;
  uint8_t piece;
  uint8_t null_move;
  uint8_t tt_pv;
} searchstack_t;

#endif
