#include "parallel_ga.h"

int main(int argc, char *argv[]) {
    int rank, num_procs;
    
    // Initialize MPI
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &num_procs);
    
    if (argc < 2) {
        if (rank == 0) {
            printf("Usage: mpirun -np <num_procs> %s <tsp_file>\n", argv[0]);
            printf("Example: mpirun -np 4 %s data/berlin52.tsp\n", argv[0]);
            printf("\nSupported number of processes: 2, 4, 8, 16, 32\n");
        }
        MPI_Finalize();
        return 1;
    }
    
    // Validate number of processes
    if (num_procs != 2 && num_procs != 4 && num_procs != 8 && 
        num_procs != 16 && num_procs != 32) {
        if (rank == 0) {
            printf("Warning: Number of processes (%d) not in {2, 4, 8, 16, 32}\n", num_procs);
            printf("Continuing anyway, but results may not match project requirements.\n\n");
        }
    }
    
    // Seed random number generator differently for each process
    srand(time(NULL) + rank * 1000);
    
    // Load TSP problem
    TSPProblem *tsp = load_tsp_file(argv[1]);
    if (!tsp) {
        if (rank == 0) {
            fprintf(stderr, "Failed to load TSP file\n");
        }
        MPI_Finalize();
        return 1;
    }
    
    if (rank == 0) {
        printf("\n========== Running Parallel GA ==========\n");
        printf("Problem: %s (%d cities)\n", tsp->name, tsp->num_cities);
        printf("Processes: %d\n", num_procs);
    }
    
    // Run parallel GA
    double runtime, best_cost;
    run_parallel_ga(tsp, rank, num_procs, &runtime, &best_cost);
    
    // Cleanup
    free_tsp_problem(tsp);
    
    MPI_Finalize();
    return 0;
}