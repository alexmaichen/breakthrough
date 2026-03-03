#include "player.h" // declarations and macros

int main(int _ac, char** _av){
  if(_ac != 3){
    fprintf(stderr, "usage: %s BOARD PLAYER\n", _av[0]);
    return 0;
  }
  
  Timer timer(TIMELIMIT);
  Board64_t B(_av[1]);
  
  // Seed the RNG with a unique value based on time to ensure variability
  B.seed = chrono::system_clock::now().time_since_epoch().count();
  
  #ifdef ebug
  B.print_board(stderr);
  #endif
  
  bool is_white = (_av[2][0] == WHITE_PAWN);
  string move = genmove(B, is_white, timer);
  printf("%s\n", move.c_str());
  
  return 0;
}

/*
util
*/
string genmove(Board64_t board, bool is_white, Timer& timer){
  #if algo == 0
    return algo_random(board, is_white, timer);
  #elif algo == 1
    return algo_dls(board, is_white, timer);
  #elif algo == 2
    return algo_ids(board, is_white, timer);
  #elif algo == 3
    return algo_alphabeta(board, is_white, timer);
  #elif algo == 4
    return algo_montecarlo(board, is_white, timer);
  #elif algo == 5
    return algo_mcts(board, is_white, timer);
  #else
    return algo_random(board, is_white, timer);
  #endif
}

vector<Move64_t> get_all_moves(const Board64_t& board, bool is_white){
  uint64_t l = board.left(is_white);
  uint64_t f = board.forward(is_white);
  uint64_t r = board.right(is_white);
  Lfr_t lfr(l, f, r);
  return lfr.get_moves(is_white);
}

string move_to_string(const Move64_t& m){
  return pos_to_coord(m.pi) + string("-") + pos_to_coord(m.pf);
}

int eval_pos(Board64_t& board, bool is_white){
  int total_eval = board.eval(is_white);
  return total_eval;
  
  /*
  // I tried to experiment but it didn't really work out
  int white_pieces = 0;
  int black_pieces = 0;
  uint64_t wp = board.white;
  uint64_t bp = board.black;
  
  while(wp){
    white_pieces++;
    wp &= wp - 1;
  }
  while(bp){
    black_pieces++;
    bp &= bp - 1;
  }
  
  int material_score = (white_pieces - black_pieces);
  
  // bonuses
  int white_center_bonus = 0;
  int black_center_bonus = 0;
  int white_cohesion_bonus = 0;
  int black_cohesion_bonus = 0;
  
  for(int i = 0; i < 64; i++){
    int col = i % 8;
    int row = i / 8;
    
    int center_bonus = 0;
    if(col >= 1 && col <= 6) center_bonus = 2;
    
    if((board.white & (1ULL << i)) != 0){
      white_center_bonus += center_bonus;
      
      int cohesion_bonus = 0;
      if(row > 0){
        if(col > 0 && (board.white & (1ULL << (i - 9)))) cohesion_bonus += 3;  // diagonal back-left
        if(col < 7 && (board.white & (1ULL << (i - 7)))) cohesion_bonus += 3;  // diagonal back-right
      }
      if(row < 7){
        if(col > 0 && (board.white & (1ULL << (i + 7)))) cohesion_bonus += 2;  // forward-left
        if(col < 7 && (board.white & (1ULL << (i + 9)))) cohesion_bonus += 2;  // forward-right
      }
      white_cohesion_bonus += cohesion_bonus;
    }
    
    if((board.black & (1ULL << i)) != 0){
      black_center_bonus += center_bonus;
      
      int cohesion_bonus = 0;
      if(row < 7){
        if(col > 0 && (board.black & (1ULL << (i + 7)))) cohesion_bonus += 3;   // diagonal back-left
        if(col < 7 && (board.black & (1ULL << (i + 9)))) cohesion_bonus += 3;   // diagonal back-right
      }
      if(row > 0){
        if(col > 0 && (board.black & (1ULL << (i - 9)))) cohesion_bonus += 2;   // forward-left
        if(col < 7 && (board.black & (1ULL << (i - 7)))) cohesion_bonus += 2;   // forward-right
      }
      black_cohesion_bonus += cohesion_bonus;
    }
  }
  
  // commented because ai was imo playing too passively
  //int strategic_bonus = (white_center_bonus - black_center_bonus);
  //int strategic_bonus = (white_center_bonus + white_cohesion_bonus) - (black_center_bonus + black_cohesion_bonus);
  
  //TODO change depending on needs
  int total_eval = material_score * 5 + strategic_bonus;
  
  // w/b
  if(!is_white) total_eval = -total_eval;
  
  return total_eval;
  */
}

string check_winning_move(Board64_t board, bool is_white){
  vector<Move64_t> moves = get_all_moves(board, is_white);
  
  // Find furthest-pushed white piece (smallest position = closest to row 1)
  int white_furthest = -1;
  for(int i = 0; i < 64; i++){
    if((board.white & (1ULL << i)) != 0){
      white_furthest = i;
      break;
    }
  }
  
  // Find furthest-pushed black piece (largest position = closest to row 8)
  int black_furthest = -1;
  for(int i = 63; i >= 0; i--){
    if((board.black & (1ULL << i)) != 0){
      black_furthest = i;
      break;
    }
  }
  
  if(is_white){
    // If white's furthest piece is ahead of black's furthest piece, move it
    if(white_furthest >= 0 && (black_furthest < 0 || white_furthest < black_furthest)){
      // Find and return a move with the furthest white piece
      for(Move64_t& m : moves){
        if((m.pi & (1ULL << white_furthest)) != 0){
          return move_to_string(m);
        }
      }
    }
  }
  else{
    // If black's furthest piece is ahead of white's furthest piece, move it
    if(black_furthest >= 0 && (white_furthest < 0 || black_furthest > white_furthest)){
      // Find and return a move with the furthest black piece
      for(Move64_t& m : moves){
        if((m.pi & (1ULL << black_furthest)) != 0){
          return move_to_string(m);
        }
      }
    }
  }
  
  return string("");
}

/*
random
*/
#if algo == 0
string algo_random(Board64_t board, bool is_white, Timer& timer){
  (void) timer;
  if(is_white){
    return move_to_string(board.get_rand_white_move());
  }
  else{
    return move_to_string(board.get_rand_black_move());
  }
}
#endif

/*
depth limited search
*/
#if algo == 1 || algo == 2
int dls_evaluate(Board64_t& board, int depth, int max_depth, bool is_max, Timer& timer){
  if(timer.time_up()) return eval_pos(board, true);
  if(depth >= max_depth) return eval_pos(board, true);
  if(board.white_win() || board.black_win()) return eval_pos(board, true);
  
  vector<Move64_t> moves = get_all_moves(board, is_max);
  
  if(moves.empty()) return eval_pos(board, true);
  
  if(is_max){
    int max_eval = INT_MIN;
    for(Move64_t& m : moves){
      Board64_t new_board = board;
      new_board.apply_move(m, is_max);
      int eval = dls_evaluate(new_board, depth + 1, max_depth, false, timer);
      max_eval = max(max_eval, eval);
      if(timer.time_up()) break;
    }
    return max_eval;
  }
  else{
    int min_eval = INT_MAX;
    for(Move64_t& m : moves){
      Board64_t new_board = board;
      new_board.apply_move(m, is_max);
      int eval = dls_evaluate(new_board, depth + 1, max_depth, true, timer);
      min_eval = min(min_eval, eval);
      if(timer.time_up()) break;
    }
    return min_eval;
  }
}
#endif
#if algo == 1
string algo_dls(Board64_t board, bool is_white, Timer& timer){
  vector<Move64_t> moves = get_all_moves(board, is_white);
  if(moves.empty()) return string("resign");
  if(moves.size() == 1) return move_to_string(moves[0]);
  
  Move64_t best_move = moves[0];
  int best_eval = is_white ? INT_MIN : INT_MAX;
  
  for(Move64_t& m : moves){
    if(timer.time_up()) break;
    Board64_t new_board = board;
    new_board.apply_move(m, is_white);
    int eval = dls_evaluate(new_board, 1, DLS_MAX, !is_white, timer);
    if(is_white && eval > best_eval){
      best_eval = eval;
      best_move = m;
    }
    else if(!is_white && eval < best_eval){
      best_eval = eval;
      best_move = m;
    }
  }
  
  return move_to_string(best_move);
}
#endif

/*
iterative deepening search
*/
#if algo == 2
string algo_ids(Board64_t board, bool is_white, Timer& timer){
  vector<Move64_t> moves = get_all_moves(board, is_white);
  if(moves.empty()) return string("resign");
  if(moves.size() == 1) return move_to_string(moves[0]);
  
  Move64_t best_move = moves[0];
  
  for(int depth = 1; depth <= 20; depth++){
    if(timer.time_up()) break;
    
    int best_eval = is_white ? INT_MIN : INT_MAX;
    for(Move64_t& m : moves){
      if(timer.time_up()) break;
      Board64_t new_board = board;
      new_board.apply_move(m, is_white);
      int eval = dls_evaluate(new_board, 1, depth, !is_white, timer);
      if(is_white && eval > best_eval){
        best_eval = eval;
        best_move = m;
      }
      else if(!is_white && eval < best_eval){
        best_eval = eval;
        best_move = m;
      }
    }
  }
  
  return move_to_string(best_move);
}
#endif

/*
alphabeta
*/
#if algo == 3
int alphabeta(Board64_t& board, int depth, int max_depth, int alpha, int beta, bool is_max, Timer& timer){
  if(timer.time_up()) return eval_pos(board, true);
  if(depth >= max_depth) return eval_pos(board, true);
  if(board.white_win() || board.black_win()) return eval_pos(board, true);
  
  vector<Move64_t> moves = get_all_moves(board, is_max);
  if(moves.empty()) return eval_pos(board, true);
  
  if(is_max){
    int max_eval = INT_MIN;
    for(Move64_t& m : moves){
      Board64_t new_board = board;
      new_board.apply_move(m, is_max);
      int eval = alphabeta(new_board, depth + 1, max_depth, alpha, beta, false, timer);
      max_eval = max(max_eval, eval);
      alpha = max(alpha, eval);
      if(beta <= alpha) break;
      if(timer.time_up()) break;
    }
    return max_eval;
  }
  else{
    int min_eval = INT_MAX;
    for(Move64_t& m : moves){
      Board64_t new_board = board;
      new_board.apply_move(m, is_max);
      int eval = alphabeta(new_board, depth + 1, max_depth, alpha, beta, true, timer);
      min_eval = min(min_eval, eval);
      beta = min(beta, eval);
      if(beta <= alpha) break;
      if(timer.time_up()) break;
    }
    return min_eval;
  }
}

string algo_alphabeta(Board64_t board, bool is_white, Timer& timer){
  vector<Move64_t> moves = get_all_moves(board, is_white);
  if(moves.empty()) return string("resign");
  if(moves.size() == 1) return move_to_string(moves[0]);
  
  Move64_t best_move = moves[0];
  int best_eval = is_white ? INT_MIN : INT_MAX;
  
  for(Move64_t& m : moves){
    if(timer.time_up()) break;
    Board64_t new_board = board;
    new_board.apply_move(m, is_white);
    int eval = alphabeta(new_board, 1, AB_MAX, INT_MIN, INT_MAX, !is_white, timer);
    if(is_white && eval > best_eval){
      best_eval = eval;
      best_move = m;
    }
    else if(!is_white && eval < best_eval){
      best_eval = eval;
      best_move = m;
    }
  }
  
  return move_to_string(best_move);
}
#endif

/*
monte carlo
*/
#if algo == 4
string algo_montecarlo(Board64_t board, bool is_white, Timer& timer){
  vector<Move64_t> moves = get_all_moves(board, is_white);
  if(moves.empty()) return string("resign");
  if(moves.size() == 1) return move_to_string(moves[0]);
  
  Move64_t best_move = moves[0];
  float best_score = -INFINITY;
  
  for(Move64_t& m : moves){
    if(timer.time_up()) break;
    
    Board64_t new_board = board;
    new_board.apply_move(m, is_white);
    
    int wins = 0;
    for(int i = 0; i < MC_PO && !timer.time_up(); i++){
      Board64_t sim_board = new_board;
      sim_board.seq_playout(!is_white);
      bool ww = sim_board.white_win();
      bool bw = sim_board.black_win();
      wins += (ww && is_white) || (bw && !is_white);
      wins -= (ww && !is_white) || (bw && is_white);
    }

    float score = (float) wins / MC_PO;
    if(score > best_score){
      best_score = score;
      best_move = m;
    }
  }
  
  return move_to_string(best_move);
}
#endif

/*
monte carlo tree search
*/
#if algo == 5
float ucb(const MCTSNode* node, float c = 1.414f){
  if(node->visits == 0) return 1e9;
  if(node->parent->visits == 0) return 1e9;
  return node->value / node->visits + c * sqrt(log((double) node->parent->visits) / node->visits);
}

MCTSNode* select_best_child(MCTSNode* node){
  MCTSNode* best = nullptr;
  float best_ucb = -1e9;
  for(MCTSNode* child : node->children){
    float u = ucb(child);
    if(u > best_ucb){
      best_ucb = u;
      best = child;
    }
  }
  return best;
}

float simulate(Board64_t board, bool is_white, int depth = 0){
  if(board.white_win()) return 1.0f;
  if(board.black_win()) return -1.0f;
  if(depth > 20) {
    int eval = eval_pos(board, true);
    return eval > 0 ? 1.0f : (eval < 0 ? -1.0f : 0.0f);
  }
  
  board.rand_move(is_white);
  return simulate(board, !is_white, depth + 1);
}

void backpropagate(MCTSNode* node, float result){
  while(node){
    node->visits++;
    node->value += result;
    node = node->parent;
  }
}

void delete_tree(MCTSNode* node){
  if(!node) return;
  for(MCTSNode* child : node->children){
    delete_tree(child);
  }
  delete node;
}

string algo_mcts(Board64_t board, bool is_white, Timer& timer){
  vector<Move64_t> moves = get_all_moves(board, is_white);
  if(moves.empty()) return string("resign");
  if(moves.size() == 1) return move_to_string(moves[0]);
  
  Move64_t best_move = moves[0];
  float best_score = -INFINITY;
  
  // Fast Monte Carlo: evaluate each move with random playouts
  for(Move64_t& m : moves){
    if(timer.time_up()) break;
    
    Board64_t new_board = board;
    new_board.apply_move(m, is_white);
    
    // Count wins from this move
    int wins = 0;
    int playouts = 0;
    while(!timer.time_up() && playouts < MCTS_PO){
      Board64_t sim_board = new_board;
      // After our move, it's opponent's turn
      float result = simulate(sim_board, !is_white, 0);
      
      // Convert result to win/loss (from perspective of current player)
      if((result > 0 && is_white) || (result < 0 && !is_white)){
        wins++;
      }
      playouts++;
    }
    
    float score = playouts > 0 ? (float)wins / playouts : -1.0f;
    if(score > best_score){
      best_score = score;
      best_move = m;
    }
  }
  
  return move_to_string(best_move);
}
#endif
