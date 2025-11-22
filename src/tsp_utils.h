#ifndef TSP_UTILS_H
#define TSP_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

// City structure
typedef struct {
    int id;
    double x;
    double y;
} City;

// Tour structure
typedef struct {
    int *cities;      // Array of city indices
    double fitness;   // Tour length (lower is better)
    int size;         // Number of cities
} Tour;

// TSP problem structure
typedef struct {
    City *cities;
    int num_cities;
    char name[100];
    double **distance_matrix;
    double optimal_cost;  // Known optimal for comparison
} TSPProblem;

// Function prototypes
TSPProblem* load_tsp_file(const char *filename);
void free_tsp_problem(TSPProblem *tsp);
double calculate_distance(City *c1, City *c2);
void build_distance_matrix(TSPProblem *tsp);
double calculate_tour_length(Tour *tour, TSPProblem *tsp);
Tour* create_tour(int size);
void free_tour(Tour *tour);
void copy_tour(Tour *dest, Tour *src);
void print_tour(Tour *tour, TSPProblem *tsp);
void shuffle_array(int *array, int n);

#endif