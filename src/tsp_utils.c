#include "tsp_utils.h"

// Load TSP file in TSPLIB format
TSPProblem* load_tsp_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return NULL;
    }
    
    TSPProblem *tsp = (TSPProblem*)malloc(sizeof(TSPProblem));
    char line[256];
    
    // Parse header
    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, "NAME")) {
            sscanf(line, "NAME : %s", tsp->name);
        } else if (strstr(line, "DIMENSION")) {
            sscanf(line, "DIMENSION : %d", &tsp->num_cities);
        } else if (strstr(line, "NODE_COORD_SECTION")) {
            break;
        }
    }
    
    // Allocate memory for cities
    tsp->cities = (City*)malloc(tsp->num_cities * sizeof(City));
    
    // Read city coordinates
    for (int i = 0; i < tsp->num_cities; i++) {
        if (!fgets(line, sizeof(line), file)) break;
        if (strstr(line, "EOF")) break;
        
        sscanf(line, "%d %lf %lf", &tsp->cities[i].id, 
               &tsp->cities[i].x, &tsp->cities[i].y);
    }
    
    fclose(file);
    
    // Build distance matrix
    build_distance_matrix(tsp);
    
    // Set known optimal values
    if (strcmp(tsp->name, "berlin52") == 0) {
        tsp->optimal_cost = 7542.0;
    } else if (strcmp(tsp->name, "d198") == 0) {
        tsp->optimal_cost = 15780.0;
    } else if (strcmp(tsp->name, "pr439") == 0) {
        tsp->optimal_cost = 107217.0;
    } else {
        tsp->optimal_cost = -1.0;  // Unknown
    }
    
    printf("Loaded TSP: %s with %d cities (Optimal: %.0f)\n", 
           tsp->name, tsp->num_cities, tsp->optimal_cost);
    
    return tsp;
}

// Calculate Euclidean distance between two cities
double calculate_distance(City *c1, City *c2) {
    double dx = c1->x - c2->x;
    double dy = c1->y - c2->y;
    return sqrt(dx * dx + dy * dy);
}

// Build distance matrix for faster lookup
void build_distance_matrix(TSPProblem *tsp) {
    int n = tsp->num_cities;
    tsp->distance_matrix = (double**)malloc(n * sizeof(double*));
    
    for (int i = 0; i < n; i++) {
        tsp->distance_matrix[i] = (double*)malloc(n * sizeof(double));
        for (int j = 0; j < n; j++) {
            if (i == j) {
                tsp->distance_matrix[i][j] = 0.0;
            } else {
                tsp->distance_matrix[i][j] = 
                    calculate_distance(&tsp->cities[i], &tsp->cities[j]);
            }
        }
    }
}

// Calculate total tour length
double calculate_tour_length(Tour *tour, TSPProblem *tsp) {
    double length = 0.0;
    int n = tour->size;
    
    for (int i = 0; i < n - 1; i++) {
        int city1 = tour->cities[i];
        int city2 = tour->cities[i + 1];
        length += tsp->distance_matrix[city1][city2];
    }
    
    // Add distance from last city back to first
    length += tsp->distance_matrix[tour->cities[n-1]][tour->cities[0]];
    
    return length;
}

// Create a new tour
Tour* create_tour(int size) {
    Tour *tour = (Tour*)malloc(sizeof(Tour));
    tour->cities = (int*)malloc(size * sizeof(int));
    tour->size = size;
    tour->fitness = 0.0;
    
    // Initialize with sequential cities
    for (int i = 0; i < size; i++) {
        tour->cities[i] = i;
    }
    
    return tour;
}

// Free tour memory
void free_tour(Tour *tour) {
    if (tour) {
        free(tour->cities);
        free(tour);
    }
}

// Copy tour
void copy_tour(Tour *dest, Tour *src) {
    memcpy(dest->cities, src->cities, src->size * sizeof(int));
    dest->fitness = src->fitness;
    dest->size = src->size;
}

// Print tour information
void print_tour(Tour *tour, TSPProblem *tsp) {
    printf("Tour length: %.2f", tour->fitness);
    if (tsp->optimal_cost > 0) {
        double error = ((tour->fitness - tsp->optimal_cost) / tsp->optimal_cost) * 100.0;
        printf(" (%.2f%% from optimal)", error);
    }
    printf("\nCities: ");
    for (int i = 0; i < tour->size && i < 10; i++) {
        printf("%d ", tour->cities[i] + 1);  // +1 for 1-based indexing
    }
    if (tour->size > 10) printf("...");
    printf("\n");
}

// Shuffle array (Fisher-Yates algorithm)
void shuffle_array(int *array, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;
    }
}

// Free TSP problem
void free_tsp_problem(TSPProblem *tsp) {
    if (tsp) {
        if (tsp->cities) free(tsp->cities);
        if (tsp->distance_matrix) {
            for (int i = 0; i < tsp->num_cities; i++) {
                free(tsp->distance_matrix[i]);
            }
            free(tsp->distance_matrix);
        }
        free(tsp);
    }
}