#ifndef GAME_SIM_H
#define GAME_SIM_H

#include "game_state.h"
#include "../common/graph.h"

DaySimulationOutput simulate_day(const MultiGameConfig *cfg,
                                 const Graph *g,
                                 const DaySimulationInput *input,
                                 int num_players);

GameResult simulate_full_game(const MultiGameConfig *cfg,
                              const Graph *g,
                              MultiPlayerState initial_states[],
                              PlayerAction *strategies[MAX_PLAYERS],
                              const Weather *weather_seq,
                              int num_players,
                              int max_days);

int is_node_in_list_mp(int node, const int *list, int count);

#endif
