
import sys
import time
from datetime import datetime
from collections import defaultdict

def normalize_node_id(node_id):
    """Normalize process/resource ID to have consistent padding (e.g., P001, R0001)
    Extracts prefix (P/R) and number, then pads number to 4 digits."""
    if not node_id:
        return node_id
    # Extract prefix (letter) and numeric part
    prefix = node_id[0]  # 'P' or 'R'
    number_str = node_id[1:]  # numeric part
    if number_str.isdigit():
        # Pad to 4 digits
        return f"{prefix}{number_str.zfill(4)}"
    return node_id  # Return as-is if not in expected format

def parse_log_line(line):
    """Parse a single log line and return (timestamp, level, process, resource)"""
    parts = line.strip().split()
    if len(parts) >= 4:
        timestamp = f"{parts[0]} {parts[1]}"
        level = parts[2]
        process = normalize_node_id(parts[3])
        resource = normalize_node_id(parts[4])
        return (timestamp, level, process, resource)
    return None

def create_edge(log_entry):
    """Create directed edge based on WAIT/HOLD event"""
    timestamp, level, process, resource = log_entry
    if level == "WAIT":
        # Request Edge: Process -> Resource
        return ((process, resource), timestamp)
    elif level == "HOLD":
        # Allocation Edge: Resource -> Process
        return ((resource, process), timestamp)
    return None

def build_adjacency_list(edges):
    """Build adjacency list from edges"""
    adj_list = defaultdict(list)
    for src, dst in edges:
        if dst not in adj_list[src]:
            adj_list[src].append(dst)
    return dict(adj_list)

def detect_cycles_dfs(adj_list, max_cycle_length=25):
    """Detect all cycles in the graph using DFS"""
    cycles = []
    
    def dfs(node, path, visited_in_path):
        if len(path) > max_cycle_length:
            return
        
        if node in visited_in_path:
            # Found a cycle
            cycle_start = path.index(node)
            cycle = path[cycle_start:]
            if len(cycle) > 1:  # Valid cycle
                cycles.append(cycle[:])
            return
        
        if node not in adj_list:
            return
        
        visited_in_path.add(node)
        path.append(node)
        
        for neighbor in adj_list[node]:
            dfs(neighbor, path, visited_in_path)
        
        path.pop()
        visited_in_path.remove(node)
    
    # Start DFS from each node
    for start_node in adj_list:
        dfs(start_node, [], set())
    
    return cycles

def spark_cycle_detection(unique_edges_rdd, max_cycle_length=25, sc=None):
    """Detect cycles using an RDD-based iterative path propagation (MapReduce) approach.
    unique_edges_rdd: RDD of ((src,dst), timestamp)
    Returns list of cycles (each as list of nodes)
    """
    # Build adjacency RDD: (node, [neighbors])
    edges_rdd = unique_edges_rdd.map(lambda kv: kv[0])  # (src, dst)
    adj_rdd = edges_rdd.groupByKey().mapValues(lambda it: list(set(it))).cache()

    # Initialize paths as RDD of (last_node, (start_node, path_tuple))
    paths = edges_rdd.map(lambda e: (e[1], (e[0], (e[0], e[1]))))  # keyed by last node

    cycles_rdd = sc.emptyRDD()

    for length in range(2, max_cycle_length + 1):
        # Join paths on last node with adjacency to extend paths
        joined = paths.join(adj_rdd)  # (last_node, ((start, path_tuple), [neighbors]))

        # For each neighbor, either emit a cycle (if neighbor == start) or extend path
        def expand(kv):
            last_node, (start_path, neighbors) = kv
            start, path = start_path
            results = []
            for nbr in neighbors:
                if nbr == start:
                    # Found a cycle: yield normalized path (start ... last_node)
                    # cycle path is path (tuple)
                    results.append((tuple(path), True))  # True marks cycle
                elif nbr not in path:
                    # Extend path
                    new_path = path + (nbr,)
                    results.append(((nbr, (start, new_path)), False))
            return results

        expanded = joined.flatMap(expand)

        # Separate cycles and new paths
        cycles_part = expanded.filter(lambda x: x[1] is True).map(lambda x: x[0])
        paths_part = expanded.filter(lambda x: x[1] is False).map(lambda x: x[0])

        # Accumulate cycles
        cycles_rdd = cycles_rdd.union(cycles_part).distinct()

        # Prepare paths for next iteration: key by last node
        if paths_part.isEmpty():
            break
        paths = paths_part.map(lambda kv: (kv[0], (kv[1][0], kv[1][1])))
        paths = paths.distinct()

    # Collect cycles to driver
    cycles = cycles_rdd.map(lambda t: list(t)).collect()

    # Normalize cycles to start from lexicographically smallest node and remove duplicates
    unique = {}
    result = []
    for cycle in cycles:
        # ensure cycle representation without final repeated node
        # cycle is tuple like (P1, R1, P2, R2, ...)
        norm = normalize_cycle(cycle)
        key = tuple(norm)
        if key not in unique:
            unique[key] = True
            result.append(norm)
    return result

def normalize_cycle(cycle):
    """Normalize cycle to canonical form: start from lexicographically smallest node,
    then choose the direction (forward or reversed) that is lexicographically smaller."""
    if not cycle:
        return cycle
    
    # Find all rotations starting from the minimum node
    min_node = min(cycle)
    min_indices = [i for i, node in enumerate(cycle) if node == min_node]
    
    candidates = []
    for idx in min_indices:
        # Forward rotation
        forward = cycle[idx:] + cycle[:idx]
        candidates.append(forward)
        # Reversed rotation (reverse then rotate)
        reversed_cycle = cycle[::-1]
        rev_idx = len(cycle) - idx - 1
        reversed_rot = reversed_cycle[rev_idx:] + reversed_cycle[:rev_idx]
        candidates.append(reversed_rot)
    
    # Return the lexicographically smallest candidate
    return min(candidates)

def main():
    # Check command line arguments
    # Redirect all output to output.txt (stdout and stderr). Restore on exit.
    output_fp = open('output.txt', 'w', encoding='utf-8')
    _orig_stdout = sys.stdout
    _orig_stderr = sys.stderr
    sys.stdout = output_fp
    sys.stderr = output_fp
    # Register cleanup to restore stdout/stderr and close file on program exit
    import atexit
    def _restore_output():
        # Flush and close the redirected output file first
        try:
            output_fp.flush()
        except Exception:
            pass
        try:
            output_fp.close()
        except Exception:
            pass

        # Remove exactly one trailing newline from the file if present
        try:
            # read as binary to preserve bytes
            with open('output.txt', 'rb') as f:
                data = f.read()
            if data.endswith(b'\r\n'):
                # remove CRLF (2 bytes)
                newdata = data[:-2]
            elif data.endswith(b'\n'):
                # remove single LF
                newdata = data[:-1]
            else:
                newdata = data
            if newdata is not data:
                with open('output.txt', 'wb') as f:
                    f.write(newdata)
        except Exception:
            # best-effort: if trimming fails, leave file as-is
            pass

        # Restore original streams
        try:
            sys.stdout = _orig_stdout
            sys.stderr = _orig_stderr
        except Exception:
            pass
    atexit.register(_restore_output)

    # Check command line arguments
    if len(sys.argv) < 3:
        print("Usage: spark-submit AOS_Assignment4.py <log_file_path> <num_cores>")
        print("   or: python3 AOS_Assignment4.py <log_file_path> <num_cores>")
        sys.exit(1)
    
    log_file_path = sys.argv[1]
    num_cores = sys.argv[2]
    
    # Try to use PySpark if available, otherwise use regular Python
    try:
        from pyspark import SparkContext, SparkConf
        use_spark = True
    except ImportError:
        use_spark = False
    
    if use_spark:
        # Configure Spark
        conf = SparkConf().setAppName("DeadlockDetection")
        conf.set("spark.master", f"local[{num_cores}]")
        conf.set("spark.executor.memory", "4g")
        conf.set("spark.driver.memory", "4g")
        sc = SparkContext(conf=conf)
        sc.setLogLevel("ERROR")
        
        # Read log file
        lines_rdd = sc.textFile(log_file_path)
        
        # Parse lines
        parsed_rdd = lines_rdd.map(parse_log_line).filter(lambda x: x is not None)
        
        # Create edges with timestamps
        edges_with_ts_rdd = parsed_rdd.map(create_edge).filter(lambda x: x is not None)
        
        # Get unique edges (deduplicate)
        unique_edges_rdd = edges_with_ts_rdd.reduceByKey(lambda t1, t2: min(t1, t2))
        
        # Collect edges and timestamps
        edges_with_timestamps = unique_edges_rdd.collect()
        edges = [edge for edge, ts in edges_with_timestamps]
        edge_to_timestamp = {edge: ts for edge, ts in edges_with_timestamps}
        
        # Q1.2: Calculate graph metrics
        all_nodes_rdd = unique_edges_rdd.flatMap(lambda x: [(x[0][0], 'node'), (x[0][1], 'node')])
        unique_nodes = all_nodes_rdd.distinct().map(lambda x: x[0]).collect()
        
        process_nodes = [node for node in unique_nodes if node.startswith('P')]
        resource_nodes = [node for node in unique_nodes if node.startswith('R')]
        
        total_processes = len(process_nodes)
        total_resources = len(resource_nodes)
        total_edges = unique_edges_rdd.count()
        
    else:
        # Fallback to regular Python
        edges = []
        edge_to_timestamp = {}
        
        with open(log_file_path, 'r') as f:
            for line in f:
                parsed = parse_log_line(line)
                if parsed:
                    edge_data = create_edge(parsed)
                    if edge_data:
                        edge, timestamp = edge_data
                        if edge not in edge_to_timestamp or timestamp < edge_to_timestamp[edge]:
                            if edge not in edge_to_timestamp:
                                edges.append(edge)
                            edge_to_timestamp[edge] = timestamp
        
        # Calculate metrics
        all_nodes = set()
        for src, dst in edges:
            all_nodes.add(src)
            all_nodes.add(dst)
        
        process_nodes = [node for node in all_nodes if node.startswith('P')]
        resource_nodes = [node for node in all_nodes if node.startswith('R')]
        
        total_processes = len(process_nodes)
        total_resources = len(resource_nodes)
        total_edges = len(edges)
    
    # Print Q1.2 results
    print(total_processes)
    print(total_resources)
    print(total_edges)
    
    # Q2: Cycle Detection
    # Use Spark-based MapReduce cycle detection when running with Spark
    if use_spark:
        start_time = time.time()
        unique_cycles = spark_cycle_detection(unique_edges_rdd, max_cycle_length=25, sc=sc)
        # Sort cycles: by length (ascending), then lexicographically by joined string for deterministic order
        unique_cycles.sort(key=lambda c: (len(c), ' '.join(c)))
        execution_time = time.time() - start_time
    else:
        start_time = time.time()
        # Build adjacency list
        adj_list = build_adjacency_list(edges)
        # Detect cycles using DFS on driver
        all_cycles = detect_cycles_dfs(adj_list, max_cycle_length=25)

        # Remove duplicate cycles
        unique_cycles = []
        seen_cycles = set()
        for cycle in all_cycles:
            normalized = normalize_cycle(cycle)
            cycle_tuple = tuple(normalized)
            if cycle_tuple not in seen_cycles:
                seen_cycles.add(cycle_tuple)
                unique_cycles.append(normalized)

        # Sort cycles: by length (ascending), then lexicographically by joined string for deterministic order
        unique_cycles.sort(key=lambda c: (len(c), ' '.join(c)))

        execution_time = time.time() - start_time
    
    # Print Q2 results
    print(f"{execution_time:.2f}")
    print(len(unique_cycles))
    
    # Ensure deterministic ordering: sort again by length then lexicographically (joined string)
    unique_cycles = sorted(unique_cycles, key=lambda c: (len(c), ' '.join(c)))
    # Print each cycle
    for cycle in unique_cycles:
        print(' '.join(cycle))
    
    # Q2.3: Extract unique processes involved in deadlocks
    involved_processes = set()
    for cycle in unique_cycles:
        for node in cycle:
            if node.startswith('P'):
                involved_processes.add(node)
    
    involved_processes_list = sorted(list(involved_processes))
    print(len(involved_processes_list))
    print(' '.join(involved_processes_list))
    
    # Q3.1: Deadlock Formation Timeline
    cycle_formation_dates = []
    for cycle in unique_cycles:
        # Find the latest timestamp among all edges in the cycle
        latest_timestamp = None
        for i in range(len(cycle)):
            src = cycle[i]
            dst = cycle[(i + 1) % len(cycle)]
            edge = (src, dst)
            if edge in edge_to_timestamp:
                ts = edge_to_timestamp[edge]
                if latest_timestamp is None or ts > latest_timestamp:
                    latest_timestamp = ts
        
        if latest_timestamp:
            # Extract date from timestamp
            date = latest_timestamp.split()[0]
            cycle_formation_dates.append(date)
    
    # Count deadlocks per date
    date_count = defaultdict(int)
    for date in cycle_formation_dates:
        date_count[date] += 1
    
    # Sort by date
    sorted_dates = sorted(date_count.items())
    for date, count in sorted_dates:
        print(f"{date} {count}")
    
    # Q4: Graph Structure Analysis
    # Calculate in-degree for resources (how many processes request it)
    resource_in_degree = defaultdict(int)
    # Calculate out-degree for processes (how many resources they wait for)
    process_out_degree = defaultdict(int)
    
    for src, dst in edges:
        if src.startswith('P') and dst.startswith('R'):
            # Process -> Resource (Request edge)
            resource_in_degree[dst] += 1
            process_out_degree[src] += 1
    
    # Get top 5 resources with highest in-degree
    top_resources = sorted(resource_in_degree.items(), key=lambda x: (-x[1], x[0]))[:5]
    for resource, degree in top_resources:
        print(f"{resource} {degree}")
    
    # Get top 5 processes with highest out-degree
    top_processes = sorted(process_out_degree.items(), key=lambda x: (-x[1], x[0]))[:5]
    for process, degree in top_processes:
        print(f"{process} {degree}")
    
    # Cleanup Spark context if used
    # Cleanup Spark context if used
    if use_spark:
        sc.stop()
    # cleanup is handled by the registered atexit handler

if __name__ == "__main__":
    main()
