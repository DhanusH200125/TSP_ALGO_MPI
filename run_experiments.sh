#!/bin/bash

# Benchmark script for TSP Parallel GA
# This script runs experiments on all datasets with different process counts

# Create results directory
mkdir -p results

# TSP datasets
DATASETS=("data/berlin52.tsp" "data/d198.tsp" "data/pr439.tsp")
PROCESS_COUNTS=(2 4 8 16 32)

# Number of runs per configuration (for averaging)
NUM_RUNS=3

echo "=========================================="
echo "TSP Parallel GA Benchmarking Suite"
echo "=========================================="
echo ""

# Check if executables exist
if [ ! -f "tsp_serial" ]; then
    echo "Error: tsp_serial not found. Run 'make' first."
    exit 1
fi

if [ ! -f "tsp_parallel" ]; then
    echo "Error: tsp_parallel not found. Run 'make' first."
    exit 1
fi

# Results file
RESULTS_FILE="results/benchmark_results.csv"
echo "Dataset,Processes,Run,Runtime,BestCost,Speedup,Efficiency" > $RESULTS_FILE

# Function to extract runtime and cost from output
extract_results() {
    local output_file=$1
    local runtime=$(grep "Runtime:" $output_file | awk '{print $2}')
    local cost=$(grep "Best tour length:" $output_file | awk '{print $4}')
    echo "$runtime $cost"
}

# Run serial baseline for each dataset
echo "Running Serial Baseline..."
echo "--------------------"

declare -A SERIAL_TIMES

for dataset in "${DATASETS[@]}"; do
    dataset_name=$(basename $dataset .tsp)
    echo "Dataset: $dataset_name"
    
    total_time=0
    total_cost=0
    
    for run in $(seq 1 $NUM_RUNS); do
        echo "  Run $run/$NUM_RUNS..."
        output_file="results/serial_${dataset_name}_run${run}.txt"
        
        ./tsp_serial $dataset > $output_file 2>&1
        
        results=$(extract_results $output_file)
        runtime=$(echo $results | awk '{print $1}')
        cost=$(echo $results | awk '{print $2}')
        
        total_time=$(echo "$total_time + $runtime" | bc)
        total_cost=$(echo "$total_cost + $cost" | bc)
        
        echo "$dataset_name,1,$run,$runtime,$cost,1.0,1.0" >> $RESULTS_FILE
    done
    
    avg_time=$(echo "scale=2; $total_time / $NUM_RUNS" | bc)
    avg_cost=$(echo "scale=2; $total_cost / $NUM_RUNS" | bc)
    
    SERIAL_TIMES[$dataset_name]=$avg_time
    
    echo "  Average: Runtime=${avg_time}s, Cost=${avg_cost}"
    echo ""
done

# Run parallel experiments
echo ""
echo "Running Parallel Experiments..."
echo "--------------------"

for dataset in "${DATASETS[@]}"; do
    dataset_name=$(basename $dataset .tsp)
    echo "Dataset: $dataset_name"
    
    serial_time=${SERIAL_TIMES[$dataset_name]}
    
    for procs in "${PROCESS_COUNTS[@]}"; do
        echo "  Processes: $procs"
        
        total_time=0
        total_cost=0
        
        for run in $(seq 1 $NUM_RUNS); do
            echo "    Run $run/$NUM_RUNS..."
            output_file="results/parallel_${dataset_name}_p${procs}_run${run}.txt"
            
            mpirun -np $procs ./tsp_parallel $dataset > $output_file 2>&1
            
            results=$(extract_results $output_file)
            runtime=$(echo $results | awk '{print $1}')
            cost=$(echo $results | awk '{print $2}')
            
            speedup=$(echo "scale=3; $serial_time / $runtime" | bc)
            efficiency=$(echo "scale=3; $speedup / $procs" | bc)
            
            total_time=$(echo "$total_time + $runtime" | bc)
            total_cost=$(echo "$total_cost + $cost" | bc)
            
            echo "$dataset_name,$procs,$run,$runtime,$cost,$speedup,$efficiency" >> $RESULTS_FILE
        done
        
        avg_time=$(echo "scale=2; $total_time / $NUM_RUNS" | bc)
        avg_cost=$(echo "scale=2; $total_cost / $NUM_RUNS" | bc)
        avg_speedup=$(echo "scale=3; $serial_time / $avg_time" | bc)
        avg_efficiency=$(echo "scale=3; $avg_speedup / $procs" | bc)
        
        echo "    Average: Runtime=${avg_time}s, Cost=${avg_cost}, Speedup=${avg_speedup}, Efficiency=${avg_efficiency}"
    done
    echo ""
done

echo "=========================================="
echo "Benchmarking Complete!"
echo "Results saved to: $RESULTS_FILE"
echo "Individual run outputs in: results/"
echo "=========================================="

# Generate summary report
echo ""
echo "Summary Report:"
echo "--------------------"
python3 - << EOF
import csv
import sys
from collections import defaultdict

# Read results
results = defaultdict(lambda: defaultdict(list))

with open('$RESULTS_FILE', 'r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        dataset = row['Dataset']
        procs = int(row['Processes'])
        results[dataset][procs].append({
            'runtime': float(row['Runtime']),
            'cost': float(row['BestCost']),
            'speedup': float(row['Speedup']),
            'efficiency': float(row['Efficiency'])
        })

# Print summary
for dataset in sorted(results.keys()):
    print(f"\n{dataset.upper()}:")
    print(f"{'Processes':<12} {'Avg Runtime':<15} {'Avg Cost':<12} {'Speedup':<10} {'Efficiency':<10}")
    print("-" * 65)
    
    for procs in sorted(results[dataset].keys()):
        runs = results[dataset][procs]
        avg_runtime = sum(r['runtime'] for r in runs) / len(runs)
        avg_cost = sum(r['cost'] for r in runs) / len(runs)
        avg_speedup = sum(r['speedup'] for r in runs) / len(runs)
        avg_efficiency = sum(r['efficiency'] for r in runs) / len(runs)
        
        print(f"{procs:<12} {avg_runtime:<15.2f} {avg_cost:<12.2f} {avg_speedup:<10.3f} {avg_efficiency:<10.3f}")

EOF

echo ""
echo "To visualize results, run: python3 visualize_results.py"