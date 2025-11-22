#include "ga.h"

// Initialize population with random tours
Population* initialize_population(int pop_size, TSPProblem *tsp) {
    Population *pop = (Population*)malloc(sizeof(Population));
    pop->size = pop_size;
    pop->tours = (Tour**)malloc(pop_size * sizeof(Tour*));
    pop->best_tour = create_tour(tsp->num_cities);
    pop->best_tour->fitness = INFINITY;
    
    for (int i = 0; i < pop_size; i++) {
        pop->tours[i] = create_tour(tsp->num_cities);
        shuffle_array(pop->tours[i]->cities, tsp->num_cities);
    }
    
    return pop;
}

// Free population memory
void free_population(Population *pop) {
    if (pop) {
        for (int i = 0; i < pop->size; i++) {
            free_tour(pop->tours[i]);
        }
        free(pop->tours);
        free_tour(pop->best_tour);
        free(pop);
    }
}

// Evaluate fitness of all tours in population
void evaluate_population(Population *pop, TSPProblem *tsp) {
    for (int i = 0; i < pop->size; i++) {
        pop->tours[i]->fitness = calculate_tour_length(pop->tours[i], tsp);
    }
}

// Update best tour in population
void update_best_tour(Population *pop) {
    for (int i = 0; i < pop->size; i++) {
        if (pop->tours[i]->fitness < pop->best_tour->fitness) {
            copy_tour(pop->best_tour, pop->tours[i]);
        }
    }
}

// Tournament selection (k=4)
Tour* tournament_selection(Population *pop) {
    Tour *best = NULL;
    double best_fitness = INFINITY;
    
    for (int i = 0; i < TOURNAMENT_SIZE; i++) {
        int idx = rand() % pop->size;
        if (pop->tours[idx]->fitness < best_fitness) {
            best_fitness = pop->tours[idx]->fitness;
            best = pop->tours[idx];
        }
    }
    
    return best;
}

// Partially Mapped Crossover (PMX) - FIXED VERSION
void pmx_crossover(Tour *p1, Tour *p2, Tour *c1, Tour *c2) {
    int n = p1->size;

    // Pick two random cut points
    int a = rand() % n;
    int b = rand() % n;
    if (a > b) { 
        int t = a; 
        a = b; 
        b = t; 
    }

    // Step 1: initialize children as copies
    memcpy(c1->cities, p1->cities, n * sizeof(int));
    memcpy(c2->cities, p2->cities, n * sizeof(int));

    // Step 2: mapping arrays
    int map1[n];
    int map2[n];
    for (int i = 0; i < n; i++) {
        map1[i] = -1;
        map2[i] = -1;
    }

    // Step 3: Copy segment & build mapping
    for (int i = a; i <= b; i++) {
        int from1 = p1->cities[i];
        int from2 = p2->cities[i];

        c1->cities[i] = from2;
        c2->cities[i] = from1;

        map1[from2] = from1;
        map2[from1] = from2;
    }

    // Step 4: Fix conflicts in child1
    for (int i = 0; i < n; i++) {
        if (i >= a && i <= b) continue;

        int city = c1->cities[i];
        while (map1[city] != -1) {
            city = map1[city];
        }
        c1->cities[i] = city;
    }

    // Step 5: Fix conflicts in child2
    for (int i = 0; i < n; i++) {
        if (i >= a && i <= b) continue;

        int city = c2->cities[i];
        while (map2[city] != -1) {
            city = map2[city];
        }
        c2->cities[i] = city;
    }
}


// Inversion mutation
void inversion_mutation(Tour *tour) {
    if ((double)rand() / RAND_MAX > MUTATION_RATE) return;
    
    int n = tour->size;
    int point1 = rand() % n;
    int point2 = rand() % n;
    
    if (point1 > point2) {
        int temp = point1;
        point1 = point2;
        point2 = temp;
    }
    
    // Reverse subsequence
    while (point1 < point2) {
        int temp = tour->cities[point1];
        tour->cities[point1] = tour->cities[point2];
        tour->cities[point2] = temp;
        point1++;
        point2--;
    }
}

// 2-opt local search (lightweight for serial version)
void two_opt(Tour *tour, TSPProblem *tsp) {
    int n = tour->size;
    int improved = 1;
    int max_iterations = 1;  // was 3 – reduced for speed
    int iteration = 0;
    
    while (improved && iteration < max_iterations) {
        improved = 0;
        iteration++;
        
        for (int i = 0; i < n - 1; i++) {
            for (int j = i + 2; j < n; j++) {
                int i_next = (i + 1) % n;
                int j_next = (j + 1) % n;
                
                double d1 = tsp->distance_matrix[tour->cities[i]][tour->cities[i_next]];
                double d2 = tsp->distance_matrix[tour->cities[j]][tour->cities[j_next]];
                double d3 = tsp->distance_matrix[tour->cities[i]][tour->cities[j]];
                double d4 = tsp->distance_matrix[tour->cities[i_next]][tour->cities[j_next]];
                
                double delta = (d3 + d4) - (d1 + d2);
                
                if (delta < -0.001) {  // Improvement found
                    // Reverse segment between i+1 and j
                    int left = i + 1;
                    int right = j;
                    while (left < right) {
                        int temp = tour->cities[left];
                        tour->cities[left] = tour->cities[right];
                        tour->cities[right] = temp;
                        left++;
                        right--;
                    }
                    improved = 1;
                    tour->fitness = calculate_tour_length(tour, tsp);
                }
            }
        }
    }
}

// Run serial genetic algorithm
void run_serial_ga(TSPProblem *tsp, double *runtime, double *best_cost) {
    clock_t start = clock();
    
    // Initialize population
    Population *pop = initialize_population(POPULATION_SIZE, tsp);
    evaluate_population(pop, tsp);
    update_best_tour(pop);
    
    printf("Initial best: %.2f\n", pop->best_tour->fitness);
    
    // Main evolution loop
    for (int gen = 0; gen < NUM_GENERATIONS; gen++) {
        Population *new_pop = initialize_population(POPULATION_SIZE, tsp);
        
        // Elitism: keep best tour
        copy_tour(new_pop->tours[0], pop->best_tour);
        
        // Generate new population
        for (int i = 1; i < POPULATION_SIZE; i += 2) {
            Tour *parent1 = tournament_selection(pop);
            Tour *parent2 = tournament_selection(pop);
            
            if ((double)rand() / RAND_MAX < CROSSOVER_RATE) {
                pmx_crossover(parent1, parent2, 
                              new_pop->tours[i], 
                              i + 1 < POPULATION_SIZE ? new_pop->tours[i + 1] : new_pop->tours[i]);
            } else {
                copy_tour(new_pop->tours[i], parent1);
                if (i + 1 < POPULATION_SIZE) {
                    copy_tour(new_pop->tours[i + 1], parent2);
                }
            }
            
            inversion_mutation(new_pop->tours[i]);
            if (i + 1 < POPULATION_SIZE) {
                inversion_mutation(new_pop->tours[i + 1]);
            }
        }
        
        // Evaluate new population
        evaluate_population(new_pop, tsp);

        // Occasionally apply 2-opt to top individuals (expensive step)
        if (gen % 20 == 0) {  // every 20 generations
            int num_to_optimize = POPULATION_SIZE < 3 ? POPULATION_SIZE : 3;
            for (int i = 0; i < num_to_optimize; i++) {
                two_opt(new_pop->tours[i], tsp);
            }
            // Re-evaluate after local search to keep fitness consistent
            evaluate_population(new_pop, tsp);
        }
        
        update_best_tour(new_pop);
        
        // Progress report
        if (gen % 100 == 0) {
            printf("Generation %d: Best = %.2f\n", gen, new_pop->best_tour->fitness);
        }
        
        free_population(pop);
        pop = new_pop;
    }
    
    clock_t end = clock();
    *runtime = (double)(end - start) / CLOCKS_PER_SEC;
    *best_cost = pop->best_tour->fitness;
    
    printf("\nFinal result:\n");
    print_tour(pop->best_tour, tsp);
    printf("Runtime: %.2f seconds\n", *runtime);
    
    free_population(pop);
}
