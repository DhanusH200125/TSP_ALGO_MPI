# #!/usr/bin/env python3
# """
# Visualization script for TSP Parallel GA results
# Generates plots for speedup, efficiency, and solution quality
# """

# import csv
# import matplotlib.pyplot as plt
# import numpy as np
# from collections import defaultdict

# def load_results(filename='results/benchmark_results.csv'):
#     """Load benchmark results from CSV file""" 
#     results = defaultdict(lambda: defaultdict(list))
    
#     with open(filename, 'r') as f:
#         reader = csv.DictReader(f)
#         for row in reader:
#             dataset = row['Dataset']
#             procs = int(row['Processes'])
#             results[dataset][procs].append({
#                 'runtime': float(row['Runtime']),
#                 'cost': float(row['BestCost']),
#                 'speedup': float(row['Speedup']),
#                 'efficiency': float(row['Efficiency'])
#             })
    
#     return results

# def plot_speedup(results, output_file='results/speedup_plot.png'):
#     """Generate speedup plot"""
#     fig, ax = plt.subplots(figsize=(10, 6))
    
#     markers = ['o', 's', '^']
#     colors = ['#2E86AB', '#A23B72', '#F18F01']
    
#     for idx, dataset in enumerate(sorted(results.keys())):
#         process_counts = sorted([p for p in results[dataset].keys() if p > 1])
#         speedups = []
        
#         for procs in process_counts:
#             runs = results[dataset][procs]
#             avg_speedup = sum(r['speedup'] for r in runs) / len(runs)
#             speedups.append(avg_speedup)
        
#         ax.plot(process_counts, speedups, 
#                 marker=markers[idx], markersize=8, linewidth=2,
#                 label=dataset, color=colors[idx])
    
#     # Add ideal speedup line
#     max_procs = max(max(results[d].keys()) for d in results.keys())
#     ideal_procs = [p for p in [2, 4, 8, 16, 32] if p <= max_procs]
#     ax.plot(ideal_procs, ideal_procs, 'k--', linewidth=1.5, 
#             label='Ideal Speedup', alpha=0.5)
    
#     ax.set_xlabel('Number of Processes', fontsize=12)
#     ax.set_ylabel('Speedup', fontsize=12)
#     ax.set_title('Parallel Speedup vs Number of Processes', fontsize=14, fontweight='bold')
#     ax.legend(fontsize=10)
#     ax.grid(True, alpha=0.3)
#     ax.set_xscale('log', base=2)
#     ax.set_yscale('log', base=2)
    
#     plt.tight_layout()
#     plt.savefig(output_file, dpi=300)
#     print(f"Speedup plot saved to {output_file}")
#     plt.close()

# def plot_efficiency(results, output_file='results/efficiency_plot.png'):
#     """Generate efficiency plot"""
#     fig, ax = plt.subplots(figsize=(10, 6))
    
#     markers = ['o', 's', '^']
#     colors = ['#2E86AB', '#A23B72', '#F18F01']
    
#     for idx, dataset in enumerate(sorted(results.keys())):
#         process_counts = sorted([p for p in results[dataset].keys() if p > 1])
#         efficiencies = []
        
#         for procs in process_counts:
#             runs = results[dataset][procs]
#             avg_efficiency = sum(r['efficiency'] for r in runs) / len(runs)
#             efficiencies.append(avg_efficiency * 100)  # Convert to percentage
        
#         ax.plot(process_counts, efficiencies,
#                 marker=markers[idx], markersize=8, linewidth=2,
#                 label=dataset, color=colors[idx])
    
#     # Add 100% efficiency line
#     max_procs = max(max(results[d].keys()) for d in results.keys())
#     ideal_procs = [p for p in [2, 4, 8, 16, 32] if p <= max_procs]
#     ax.plot(ideal_procs, [100] * len(ideal_procs), 'k--', 
#             linewidth=1.5, label='100% Efficiency', alpha=0.5)
    
#     ax.set_xlabel('Number of Processes', fontsize=12)
#     ax.set_ylabel('Efficiency (%)', fontsize=12)
#     ax.set_title('Parallel Efficiency vs Number of Processes', fontsize=14, fontweight='bold')
#     ax.legend(fontsize=10)
#     ax.grid(True, alpha=0.3)
#     ax.set_xscale('log', base=2)
#     ax.set_ylim([0, 110])
    
#     plt.tight_layout()
#     plt.savefig(output_file, dpi=300)
#     print(f"Efficiency plot saved to {output_file}")
#     plt.close()

# def plot_solution_quality(results, output_file='results/quality_plot.png'):
#     """Generate solution quality comparison plot"""
#     # Known optimal values
#     optimal_costs = {
#         'berlin52': 7542,
#         'd198': 15780,
#         'pr439': 107217
#     }
    
#     fig, axes = plt.subplots(1, 3, figsize=(15, 5))
    
#     for idx, dataset in enumerate(sorted(results.keys())):
#         ax = axes[idx]
        
#         process_counts = sorted(results[dataset].keys())
#         avg_costs = []
#         errors = []
        
#         for procs in process_counts:
#             runs = results[dataset][procs]
#             costs = [r['cost'] for r in runs]
#             avg_cost = np.mean(costs)
#             std_cost = np.std(costs)
            
#             avg_costs.append(avg_cost)
#             errors.append(std_cost)
        
#         # Plot bars
#         bars = ax.bar(range(len(process_counts)), avg_costs, 
#                       yerr=errors, capsize=5, color='#2E86AB', alpha=0.7)
        
#         # Add optimal line
#         optimal = optimal_costs.get(dataset, 0)
#         if optimal > 0:
#             ax.axhline(y=optimal, color='red', linestyle='--', 
#                       linewidth=2, label=f'Optimal: {optimal}')
            
#             # Add 5% target line
#             target_5pct = optimal * 1.05
#             ax.axhline(y=target_5pct, color='orange', linestyle=':', 
#                       linewidth=2, label='5% Target')
        
#         ax.set_xlabel('Number of Processes', fontsize=11)
#         ax.set_ylabel('Tour Cost', fontsize=11)
#         ax.set_title(f'{dataset}', fontsize=12, fontweight='bold')
#         ax.set_xticks(range(len(process_counts)))
#         ax.set_xticklabels(process_counts)
#         ax.legend(fontsize=9)
#         ax.grid(True, alpha=0.3, axis='y')
    
#     plt.tight_layout()
#     plt.savefig(output_file, dpi=300)
#     print(f"Solution quality plot saved to {output_file}")
#     plt.close()

# def plot_runtime_comparison(results, output_file='results/runtime_plot.png'):
#     """Generate runtime comparison plot"""
#     fig, ax = plt.subplots(figsize=(10, 6))
    
#     markers = ['o', 's', '^']
#     colors = ['#2E86AB', '#A23B72', '#F18F01']
    
#     for idx, dataset in enumerate(sorted(results.keys())):
#         process_counts = sorted(results[dataset].keys())
#         runtimes = []
        
#         for procs in process_counts:
#             runs = results[dataset][procs]
#             avg_runtime = sum(r['runtime'] for r in runs) / len(runs)
#             runtimes.append(avg_runtime)
        
#         ax.plot(process_counts, runtimes,
#                 marker=markers[idx], markersize=8, linewidth=2,
#                 label=dataset, color=colors[idx])
    
#     ax.set_xlabel('Number of Processes', fontsize=12)
#     ax.set_ylabel('Runtime (seconds)', fontsize=12)
#     ax.set_title('Runtime vs Number of Processes', fontsize=14, fontweight='bold')
#     ax.legend(fontsize=10)
#     ax.grid(True, alpha=0.3)
#     ax.set_xscale('log', base=2)
    
#     plt.tight_layout()
#     plt.savefig(output_file, dpi=300)
#     print(f"Runtime plot saved to {output_file}")
#     plt.close()

# def generate_summary_table(results, output_file='results/summary_table.txt'):
#     """Generate text summary table"""
#     with open(output_file, 'w') as f:
#         f.write("=" * 80 + "\n")
#         f.write("PARALLEL TSP GENETIC ALGORITHM - RESULTS SUMMARY\n")
#         f.write("=" * 80 + "\n\n")
        
#         for dataset in sorted(results.keys()):
#             f.write(f"\n{dataset.upper()}\n")
#             f.write("-" * 80 + "\n")
#             f.write(f"{'Procs':<8} {'Avg Runtime':<15} {'Avg Cost':<12} "
#                    f"{'Speedup':<10} {'Efficiency':<12} {'Std Dev':<10}\n")
#             f.write("-" * 80 + "\n")
            
#             for procs in sorted(results[dataset].keys()):
#                 runs = results[dataset][procs]
#                 avg_runtime = np.mean([r['runtime'] for r in runs])
#                 avg_cost = np.mean([r['cost'] for r in runs])
#                 std_cost = np.std([r['cost'] for r in runs])
#                 avg_speedup = np.mean([r['speedup'] for r in runs])
#                 avg_efficiency = np.mean([r['efficiency'] for r in runs])
                
#                 f.write(f"{procs:<8} {avg_runtime:<15.2f} {avg_cost:<12.2f} "
#                        f"{avg_speedup:<10.3f} {avg_efficiency:<12.3f} {std_cost:<10.2f}\n")
    
#     print(f"Summary table saved to {output_file}")

# def main():
#     """Main function to generate all visualizations"""
#     print("Loading results...")
#     results = load_results()
    
#     if not results:
#         print("Error: No results found. Run experiments first!")
#         return
    
#     print("\nGenerating visualizations...")
#     plot_speedup(results)
#     plot_efficiency(results)
#     plot_solution_quality(results)
#     plot_runtime_comparison(results)
#     generate_summary_table(results)
    
#     print("\n" + "=" * 60)
#     print("All visualizations generated successfully!")
#     print("Check the results/ directory for output files")
#     print("=" * 60)

# if __name__ == '__main__':
#     main()