#!/bin/bash

echo "=========================================="
echo "Checking Project Structure"
echo "=========================================="
echo ""

# Color codes
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

check_file() {
    if [ -f "$1" ]; then
        echo -e "${GREEN}✓${NC} $1"
        return 0
    else
        echo -e "${RED}✗${NC} $1 ${RED}(MISSING)${NC}"
        return 1
    fi
}

check_dir() {
    if [ -d "$1" ]; then
        echo -e "${GREEN}✓${NC} $1/"
        return 0
    else
        echo -e "${RED}✗${NC} $1/ ${RED}(MISSING)${NC}"
        return 1
    fi
}

missing=0

echo "Directories:"
check_dir "src" || ((missing++))
check_dir "data" || ((missing++))
check_dir "results" || ((missing++))
check_dir ".vscode" || ((missing++))
echo ""

echo "Source Files (src/):"
check_file "src/tsp_utils.h" || ((missing++))
check_file "src/tsp_utils.c" || ((missing++))
check_file "src/ga.h" || ((missing++))
check_file "src/ga.c" || ((missing++))
check_file "src/parallel_ga.h" || ((missing++))
check_file "src/parallel_ga.c" || ((missing++))
check_file "src/main_serial.c" || ((missing++))
check_file "src/main.c" || ((missing++))
echo ""

echo "Data Files (data/):"
check_file "data/berlin52.tsp" || ((missing++))
check_file "data/d198.tsp" || ((missing++))
check_file "data/pr439.tsp" || ((missing++))
echo ""

echo "Build Files (root):"
check_file "Makefile" || ((missing++))
echo ""

echo "VS Code Config (.vscode/):"
check_file ".vscode/tasks.json" || ((missing++))
check_file ".vscode/c_cpp_properties.json" || ((missing++))
echo ""

echo "Optional Files:"
check_file "README.txt" && echo "  (Good for documentation)" || echo -e "${YELLOW}⚠${NC} README.txt (recommended)"
check_file "run_experiments.sh" && echo "  (Good for benchmarking)" || echo -e "${YELLOW}⚠${NC} run_experiments.sh (recommended)"
check_file "visualize_results.py" && echo "  (Good for visualizations)" || echo -e "${YELLOW}⚠${NC} visualize_results.py (recommended)"
echo ""

echo "=========================================="
if [ $missing -eq 0 ]; then
    echo -e "${GREEN}All required files present!${NC}"
    echo ""
    echo "Next steps:"
    echo "  1. make              # Build the project"
    echo "  2. make test-serial  # Test serial version"
    echo "  3. make test-parallel# Test parallel version"
else
    echo -e "${RED}Missing $missing required file(s)!${NC}"
    echo ""
    echo "Please create the missing files before building."
fi
echo "=========================================="