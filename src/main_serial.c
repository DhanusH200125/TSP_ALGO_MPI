#include "tsp_utils.h"
#include "ga.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <tsp_file>\n", argv[0]);
        printf("Example: %s data/berlin52.tsp\n", argv[0]);
        return 1;
    }
    
    // Seed random number generator
    srand(time(NULL));
    
    // Load TSP problem
    TSPProblem *tsp = load_tsp_file(argv[1]);
    if (!tsp) {
        fprintf(stderr, "Failed to load TSP file\n");
        return 1;
    }
    
    // Run serial GA
    double runtime, best_cost;
    printf("\n========== Running Serial GA ==========\n");
    run_serial_ga(tsp, &runtime, &best_cost);
    
    // Cleanup
    free_tsp_problem(tsp);
    
    return 0;
}