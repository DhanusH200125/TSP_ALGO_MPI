#include "parallel_ga.h"

// Comparison function for sorting tours
int compare_tours(const void *a, const void *b) {
    Tour *tour_a = *(Tour**)a;
    Tour *tour_b = *(Tour**)b;
    
    if (tour_a->fitness < tour_b->fitness) return -1;
    if (tour_a->fitness > tour_b->fitness) return 1;
    return 0;
}

// Broadcast best tours from each island to all other islands
void broadcast_best_tours(Population *pop, int rank, int num_procs, TSPProblem *tsp) {
    int num_cities = tsp->num_cities;
    int num_migrate = (MIGRATION_SIZE * pop->size) / 100;
    
    // Sort population by fitness
    qsort(pop->tours, pop->size, sizeof(Tour*), compare_tours);
    
    // Allocate buffer for sending/receiving tours
    int *send_buffer = (int*)malloc(num_migrate * num_cities * sizeof(int));
    int *recv_buffer = (int*)malloc(num_migrate * num_cities * sizeof(int));
    
    // Pack best tours into send buffer
    for (int i = 0; i < num_migrate; i++) {
        memcpy(&send_buffer[i * num_cities], 
               pop->tours[i]->cities, 
               num_cities * sizeof(int));
    }
    
    // Each process broadcasts its best tours to all others
    for (int src = 0; src < num_procs; src++) {
        if (src == rank) {
            // This process broadcasts
            MPI_Bcast(send_buffer, num_migrate * num_cities, MPI_INT, src, MPI_COMM_WORLD);
        } else {
            // Other processes receive
            MPI_Bcast(recv_buffer, num_migrate * num_cities, MPI_INT, src, MPI_COMM_WORLD);
            
            // Replace worst tours with received tours
            for (int i = 0; i < num_migrate; i++) {
                int replace_idx = pop->size - num_migrate + i;
                memcpy(pop->tours[replace_idx]->cities,
                       &recv_buffer[i * num_cities],
                       num_cities * sizeof(int));
                pop->tours[replace_idx]->fitness = 
                    calculate_tour_length(pop->tours[replace_idx], tsp);
            }
        }
    }
    
    free(send_buffer);
    free(recv_buffer);
}

// Alternative migration using ring topology
void migrate_islands(Population *pop, int rank, int num_procs, TSPProblem *tsp) {
    int num_cities = tsp->num_cities;
    int num_migrate = (MIGRATION_SIZE * pop->size) / 100;
    
    // Sort population by fitness
    qsort(pop->tours, pop->size, sizeof(Tour*), compare_tours);
    
    // Determine neighbors in ring topology
    int prev_rank = (rank - 1 + num_procs) % num_procs;
    int next_rank = (rank + 1) % num_procs;
    
    // Allocate buffers
    int *send_buffer = (int*)malloc(num_migrate * num_cities * sizeof(int));
    int *recv_buffer = (int*)malloc(num_migrate * num_cities * sizeof(int));
    
    // Pack best tours
    for (int i = 0; i < num_migrate; i++) {
        memcpy(&send_buffer[i * num_cities],
               pop->tours[i]->cities,
               num_cities * sizeof(int));
    }
    
    // Send to next, receive from previous
    MPI_Status status;
    MPI_Sendrecv(send_buffer, num_migrate * num_cities, MPI_INT, next_rank, 0,
                 recv_buffer, num_migrate * num_cities, MPI_INT, prev_rank, 0,
                 MPI_COMM_WORLD, &status);
    
    // Replace worst tours with received tours
    for (int i = 0; i < num_migrate; i++) {
        int replace_idx = pop->size - num_migrate + i;
        memcpy(pop->tours[replace_idx]->cities,
               &recv_buffer[i * num_cities],
               num_cities * sizeof(int));
        pop->tours[replace_idx]->fitness = 
            calculate_tour_length(pop->tours[replace_idx], tsp);
    }
    
    free(send_buffer);
    free(recv_buffer);
}

// Run parallel genetic algorithm
void run_parallel_ga(TSPProblem *tsp, int rank, int num_procs, 
                     double *runtime, double *best_cost) {
    double start_time = MPI_Wtime();
    
    // Calculate subpopulation size for this process
    int local_pop_size = POPULATION_SIZE / num_procs;
    if (rank < POPULATION_SIZE % num_procs) {
        local_pop_size++;  // Load balancing
    }
    
    if (rank == 0) {
        printf("Total processes: %d\n", num_procs);
        printf("Population per process: ~%d\n", local_pop_size);
        printf("Migration interval: %d generations\n", MIGRATION_INTERVAL);
        printf("Migration size: %d%% of population\n", MIGRATION_SIZE);
    }
    
    // Initialize local population with different random seed per process
    srand(time(NULL) + rank * 1000);
    Population *pop = initialize_population(local_pop_size, tsp);
    evaluate_population(pop, tsp);
    update_best_tour(pop);
    
    if (rank == 0) {
        printf("Initial best: %.2f\n", pop->best_tour->fitness);
    }
    
    // Main evolution loop
    for (int gen = 0; gen < NUM_GENERATIONS; gen++) {
        Population *new_pop = initialize_population(local_pop_size, tsp);
        
        // Elitism
        copy_tour(new_pop->tours[0], pop->best_tour);
        
        // Generate new population
        for (int i = 1; i < local_pop_size; i += 2) {
            Tour *parent1 = tournament_selection(pop);
            Tour *parent2 = tournament_selection(pop);
            
            if ((double)rand() / RAND_MAX < CROSSOVER_RATE) {
                pmx_crossover(parent1, parent2,
                             new_pop->tours[i],
                             i + 1 < local_pop_size ? new_pop->tours[i + 1] : new_pop->tours[i]);
            } else {
                copy_tour(new_pop->tours[i], parent1);
                if (i + 1 < local_pop_size) {
                    copy_tour(new_pop->tours[i + 1], parent2);
                }
            }
            
            inversion_mutation(new_pop->tours[i]);
            if (i + 1 < local_pop_size) {
                inversion_mutation(new_pop->tours[i + 1]);
            }
        }
        
        // Evaluate new population
        evaluate_population(new_pop, tsp);
        
        // Apply 2-opt to best individuals
        int num_to_optimize = local_pop_size < 5 ? local_pop_size : 5;
        for (int i = 0; i < num_to_optimize; i++) {
            two_opt(new_pop->tours[i], tsp);
        }
        
        update_best_tour(new_pop);
        
        // Migration between islands
        if ((gen + 1) % MIGRATION_INTERVAL == 0) {
            broadcast_best_tours(new_pop, rank, num_procs, tsp);
            // Alternative: migrate_islands(new_pop, rank, num_procs, tsp);
        }
        
        // Gather global best
        double local_best = new_pop->best_tour->fitness;
        double global_best;
        MPI_Allreduce(&local_best, &global_best, 1, MPI_DOUBLE, MPI_MIN, MPI_COMM_WORLD);
        
        // Progress report
        if (rank == 0 && gen % 100 == 0) {
            printf("Generation %d: Global Best = %.2f\n", gen, global_best);
        }
        
        free_population(pop);
        pop = new_pop;
    }
    
    double end_time = MPI_Wtime();
    *runtime = end_time - start_time;
    
    // Find global best tour
    double local_best = pop->best_tour->fitness;
    double global_best;
    int best_rank;
    
    // Structure for MPI_MINLOC
    struct {
        double fitness;
        int rank;
    } local_result, global_result;
    
    local_result.fitness = local_best;
    local_result.rank = rank;
    
    MPI_Allreduce(&local_result, &global_result, 1, MPI_DOUBLE_INT, 
                  MPI_MINLOC, MPI_COMM_WORLD);
    
    best_rank = global_result.rank;
    global_best = global_result.fitness;
    *best_cost = global_best;
    
    // Broadcast best tour from best_rank to all processes
    int num_cities = tsp->num_cities;
    int *best_tour_cities = (int*)malloc(num_cities * sizeof(int));
    
    if (rank == best_rank) {
        memcpy(best_tour_cities, pop->best_tour->cities, num_cities * sizeof(int));
    }
    
    MPI_Bcast(best_tour_cities, num_cities, MPI_INT, best_rank, MPI_COMM_WORLD);
    
    if (rank == 0) {
        printf("\n========== Final Results ==========\n");
        printf("Best tour length: %.2f\n", global_best);
        
        if (tsp->optimal_cost > 0) {
            double error = ((global_best - tsp->optimal_cost) / tsp->optimal_cost) * 100.0;
            printf("Known optimal: %.2f\n", tsp->optimal_cost);
            printf("Error from optimal: %.2f%%\n", error);
            
            if (error <= 5.0) {
                printf("✓ Within 5%% target!\n");
            } else {
                printf("✗ Exceeds 5%% target\n");
            }
        }
        
        printf("Runtime: %.2f seconds\n", *runtime);
        printf("Best tour found by process: %d\n", best_rank);
        
        printf("\nTour (first 10 cities): ");
        for (int i = 0; i < 10 && i < num_cities; i++) {
            printf("%d ", best_tour_cities[i] + 1);
        }
        if (num_cities > 10) printf("...");
        printf("\n");
    }
    
    free(best_tour_cities);
    free_population(pop);
}