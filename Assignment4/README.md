# CS3.304 - Advanced Operating Systems: Assignment 4
## Deadlock Detection using MapReduce (PySpark)

## Author
Roll Number: [2025201079]

## Description
This project implements a scalable deadlock detection algorithm for distributed systems using PySpark. It analyzes resource allocation logs to construct a Resource Allocation Graph (RAG) and detect cycles indicating deadlocks.

## Prerequisites
- Python 3.10.12
- Apache Spark 3.4.1
- Java 11.0.27

All dependencies are pre-configured in the evaluation environment.

## Project Structure
```
<rollnumber>_Assignment4/
├── AOS_Assignment4.py    # Main implementation file
├── Report.pdf            # Performance analysis and observations
└── README.md             # This file
```

## Execution Instructions

### Using Spark Submit (For Cluster Execution)
```bash
spark-submit AOS_Assignment4.py ../test_files/hpc_rag.log <num_cores>
```

### Using Python (For Local Testing)
```bash
python3 AOS_Assignment4.py ../test_files/hpc_rag.log <num_cores>
```


### Command Line Arguments
1. **log_file_path**: Path to the log file (e.g., `../test_files/hpc_rag.log`)
2. **num_cores**: Number of cores to use for Spark processing (e.g., `4`)

## Implementation Details

### Q1: RAG Construction and Graph Metrics
- **Q1.1**: Parses log file and generates unique directed edges based on WAIT/HOLD events
  - WAIT events: Process → Resource (Request Edge)
  - HOLD events: Resource → Process (Allocation Edge)
- **Q1.2**: Reports:
  - Total unique Process nodes
  - Total unique Resource nodes
  - Total unique directed edges

### Q2: Cycle Detection (Deadlock Detection)
- **Q2.1**: Implements DFS-based cycle detection algorithm with maximum cycle length of 25
- **Q2.2**: Outputs detected deadlock cycles sorted by:
  1. Cycle length (ascending)
  2. Lexicographically (for equal lengths)
- **Q2.3**: Extracts and lists all unique Process IDs involved in deadlocks

### Q3: Performance and Time-Series Analysis
- **Q3.1**: Determines deadlock formation timeline by tracking when the last edge of each cycle appeared
- **Q3.2**: Measures total execution time for cycle detection
- **Q3.3**: (Report) Analyzes speedup vs. number of cores

### Q4: Graph Structure Analysis
- Computes top 5 resources with highest in-degree (most requested)
- Computes top 5 processes with highest out-degree (most resource requests)

## Output Format
The program outputs results directly to stdout in the following order:
1. Total unique Process nodes (Q1.2a)
2. Total unique Resource nodes (Q1.2b)
3. Total unique directed edges (Q1.2c)
4. Execution time in seconds (Q2.1 & Q3.2)
5. Total number of deadlock cycles (Q2.2)
6. List of deadlock cycles (space-separated node sequences) (Q2.2)
7. Total unique processes in deadlocks (Q2.3)
8. List of process IDs involved in deadlocks (Q2.3)
9. Deadlock formation timeline (date and count) (Q3.1)
10. Top 5 resources by in-degree (Q4)
11. Top 5 processes by out-degree (Q4)

## Algorithm Overview

### Edge Construction
- Parse each log line to extract timestamp, level (WAIT/HOLD), process ID, and resource ID
- Create directed edges based on event type
- Track earliest timestamp for each edge

### Cycle Detection
- Build adjacency list representation of the RAG
- Use Depth-First Search (DFS) to detect cycles
- Normalize cycles to canonical form (starting from least cycle length, if same then lexicographically smallest node)
- Remove duplicate cycles

### Performance Optimization
- Leverages PySpark RDDs for parallel processing
- Configurable number of cores for scalability testing
- Falls back to regular Python if PySpark is unavailable

## Notes
- The implementation handles both PySpark and standalone Python execution
- No hardcoded file paths - all inputs via command-line arguments
- Follows the exact output format specified in the assignment
- Supports up to 50,000 log records
- Maximum cycle length: 25 nodes


## Performance Analysis
Detailed performance metrics, graphs, and observations are provided in `Report.pdf`.
