CC = gcc
MPICC = mpicc
CFLAGS = -O3 -Wall -std=c99
LDFLAGS = -lm

# Directories
SRC_DIR = src
DATA_DIR = data
RESULTS_DIR = results

# Source files
TSP_UTILS_SRC = $(SRC_DIR)/tsp_utils.c
GA_SRC = $(SRC_DIR)/ga.c
PARALLEL_GA_SRC = $(SRC_DIR)/parallel_ga.c
MAIN_SERIAL_SRC = $(SRC_DIR)/main_serial.c
MAIN_PARALLEL_SRC = $(SRC_DIR)/main.c

# Object files
TSP_UTILS_OBJ = $(SRC_DIR)/tsp_utils.o
GA_OBJ = $(SRC_DIR)/ga.o
PARALLEL_GA_OBJ = $(SRC_DIR)/parallel_ga.o
MAIN_SERIAL_OBJ = $(SRC_DIR)/main_serial.o
MAIN_PARALLEL_OBJ = $(SRC_DIR)/main.o

# Executables
SERIAL_EXEC = tsp_serial
PARALLEL_EXEC = tsp_parallel

# Default target
all: $(SERIAL_EXEC) $(PARALLEL_EXEC)
	@echo ""
	@echo "=========================================="
	@echo "Build complete!"
	@echo "Serial executable: ./$(SERIAL_EXEC)"
	@echo "Parallel executable: ./$(PARALLEL_EXEC)"
	@echo "=========================================="
	@echo ""
	@echo "Quick test:"
	@echo "  ./$(SERIAL_EXEC) $(DATA_DIR)/berlin52.tsp"
	@echo "  mpirun -np 4 ./$(PARALLEL_EXEC) $(DATA_DIR)/berlin52.tsp"
	@echo ""

# Build serial GA executable
$(SERIAL_EXEC): $(MAIN_SERIAL_OBJ) $(TSP_UTILS_OBJ) $(GA_OBJ)
	@echo "Linking serial executable..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Build parallel GA executable
$(PARALLEL_EXEC): $(MAIN_PARALLEL_OBJ) $(TSP_UTILS_OBJ) $(GA_OBJ) $(PARALLEL_GA_OBJ)
	@echo "Linking parallel executable..."
	$(MPICC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Compile individual object files
$(SRC_DIR)/tsp_utils.o: $(TSP_UTILS_SRC) $(SRC_DIR)/tsp_utils.h
	@echo "Compiling tsp_utils.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/ga.o: $(GA_SRC) $(SRC_DIR)/ga.h $(SRC_DIR)/tsp_utils.h
	@echo "Compiling ga.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/parallel_ga.o: $(PARALLEL_GA_SRC) $(SRC_DIR)/parallel_ga.h $(SRC_DIR)/ga.h $(SRC_DIR)/tsp_utils.h
	@echo "Compiling parallel_ga.c..."
	$(MPICC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/main_serial.o: $(MAIN_SERIAL_SRC) $(SRC_DIR)/ga.h $(SRC_DIR)/tsp_utils.h
	@echo "Compiling main_serial.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/main.o: $(MAIN_PARALLEL_SRC) $(SRC_DIR)/parallel_ga.h
	@echo "Compiling main.c..."
	$(MPICC) $(CFLAGS) -c $< -o $@

# Clean build files
clean:
	@echo "Cleaning build files..."
	rm -f $(SRC_DIR)/*.o $(SERIAL_EXEC) $(PARALLEL_EXEC)
	rm -f $(RESULTS_DIR)/*.txt $(RESULTS_DIR)/*.csv $(RESULTS_DIR)/*.png
	@echo "Clean complete!"

# Test targets
test-serial: $(SERIAL_EXEC)
	@echo "Running serial test on berlin52..."
	./$(SERIAL_EXEC) $(DATA_DIR)/berlin52.tsp

test-parallel: $(PARALLEL_EXEC)
	@echo "Running parallel test with 4 processes on berlin52..."
	mpirun -np 4 ./$(PARALLEL_EXEC) $(DATA_DIR)/berlin52.tsp

test-all: test-serial test-parallel

# Run experiments
experiments: $(SERIAL_EXEC) $(PARALLEL_EXEC)
	@chmod +x run_experiments.sh
	./run_experiments.sh

# Help
help:
	@echo "Available targets:"
	@echo "  make              - Build both executables (default)"
	@echo "  make all          - Same as 'make'"
	@echo "  make clean        - Remove build files"
	@echo "  make test-serial  - Build and run serial version"
	@echo "  make test-parallel- Build and run parallel version (4 procs)"
	@echo "  make test-all     - Run both tests"
	@echo "  make experiments  - Run full benchmark suite"
	@echo ""
	@echo "Manual run examples:"
	@echo "  ./$(SERIAL_EXEC) $(DATA_DIR)/berlin52.tsp"
	@echo "  mpirun -np 2 ./$(PARALLEL_EXEC) $(DATA_DIR)/berlin52.tsp"
	@echo "  mpirun -np 4 ./$(PARALLEL_EXEC) $(DATA_DIR)/berlin52.tsp"
	@echo "  mpirun -np 8 ./$(PARALLEL_EXEC) $(DATA_DIR)/d198.tsp"

.PHONY: all clean test-serial test-parallel test-all experiments help