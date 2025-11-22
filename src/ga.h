#ifndef GA_H
#define GA_H

#include "tsp_utils.h"

// GA Parameters
#define POPULATION_SIZE 300
#define NUM_GENERATIONS 2000
#define CROSSOVER_RATE 0.8
#define MUTATION_RATE 0.02
#define TOURNAMENT_SIZE 4

// Population structure
typedef struct {
    Tour **tours;
    int size;
    Tour *best_tour;
} Population;

// Function prototypes
Population* initialize_population(int pop_size, TSPProblem *tsp);
void free_population(Population *pop);
void evaluate_population(Population *pop, TSPProblem *tsp);
Tour* tournament_selection(Population *pop);
void pmx_crossover(Tour *parent1, Tour *parent2, Tour *child1, Tour *child2);
void inversion_mutation(Tour *tour);
void two_opt(Tour *tour, TSPProblem *tsp);
void run_serial_ga(TSPProblem *tsp, double *runtime, double *best_cost);
void update_best_tour(Population *pop);

#endif