#ifndef PLAYER_H
#define PLAYER_H

#ifndef algo // default ID of the algorithm to use
#define algo 0
#endif // algo

#ifndef TIMELIMIT // time in ms before an answer must be given
#define TIMELIMIT 850 // stddev = approx. 150
#endif // TIMELIMIT

#ifndef DLS_MAX
#define DLS_MAX 8
#endif // DLS_MAX

#ifndef AB_MAX
#define AB_MAX 9
#endif // AB_MAX

#ifndef MC_PO // monte carlo playouts
#define MC_PO 10000
#endif // MC_PO

#ifndef MCTS_PO // monte carlo tree search playouts
#define MCTS_PO 10000
#endif // MCTS_PO

#include <cmath> // sqrt and INFINITY
#include "bkbb64.h" // helpers

#define WHITE 0
#define BLACK 1

using namespace std;

class Timer{
    public:
  
    chrono::steady_clock::time_point start_time;
    int limit_ms;
    
    Timer(int ms) : limit_ms(ms){
      start_time = chrono::steady_clock::now();
    }
    
    bool time_up() const{
      chrono::_V2::steady_clock::time_point now = chrono::steady_clock::now();
      int64_t elapsed = chrono::duration_cast<chrono::milliseconds>(now - start_time).count();
      return elapsed >= limit_ms;
    }
    
    int elapsed_ms() const{
      chrono::_V2::steady_clock::time_point now = chrono::steady_clock::now();
      return chrono::duration_cast<chrono::milliseconds>(now - start_time).count();
    }
  };
  
struct MCTSNode{
    Move64_t move;
    Board64_t board;
    int visits = 0;
    float value = 0.0f;
    vector<MCTSNode*> children;
    MCTSNode* parent = nullptr;

    ~MCTSNode(){
        for(MCTSNode* child : children) delete child;
    }
};

vector<Move64_t> get_all_moves(const Board64_t& board, bool is_white);
string move_to_string(const Move64_t& m);

string algo_random(Board64_t board, bool is_white, Timer& timer);

int dls_evaluate(Board64_t& board, int depth, int max_depth, bool is_max, Timer& timer);
string algo_dls(Board64_t board, bool is_white, Timer& timer);

string algo_ids(Board64_t board, bool is_white, Timer& timer);

int alphabeta(Board64_t& board, int depth, int max_depth, int alpha, int beta, bool is_max, Timer& timer);
string algo_alphabeta(Board64_t board, bool is_white, Timer& timer);

string algo_montecarlo(Board64_t board, bool is_white, Timer& timer);

float ucb(const MCTSNode* node, float c);
float simulate(Board64_t board, bool is_white, int depth);
void backpropagate(MCTSNode* node, float result);
string algo_mcts(Board64_t board, bool is_white, Timer& timer);

string genmove(Board64_t board, bool is_white, Timer& timer);
#endif // PLAYER_H
