#ifndef PARALLEL_GA_H
#define PARALLEL_GA_H

#include "tsp_utils.h"
#include "ga.h"
#include <mpi.h>

#define MIGRATION_INTERVAL 50
#define MIGRATION_SIZE 5  // Top 5% of population

// Parallel GA functions
void run_parallel_ga(TSPProblem *tsp, int rank, int num_procs, 
                     double *runtime, double *best_cost);
void migrate_islands(Population *pop, int rank, int num_procs, TSPProblem *tsp);
void broadcast_best_tours(Population *pop, int rank, int num_procs, TSPProblem *tsp);
int compare_tours(const void *a, const void *b);

#endif