#!/usr/bin/env python3
"""Test node ID normalization"""

def normalize_node_id(node_id):
    """Normalize process/resource ID to have consistent padding (e.g., P0001, R0001)"""
    if not node_id:
        return node_id
    prefix = node_id[0]  # 'P' or 'R'
    number_str = node_id[1:]  # numeric part
    if number_str.isdigit():
        return f"{prefix}{number_str.zfill(4)}"
    return node_id

# Test cases
test_cases = [
    "P1", "P01", "P001", "P0001", "P10", "P100", "P1000", "P10000",
    "R0", "R00", "R000", "R0000", "R5", "R50", "R500", "R5000",
    "P481", "P4801",
]

print("Original → Normalized")
print("-" * 30)
for node in test_cases:
    normalized = normalize_node_id(node)
    print(f"{node:8s} → {normalized}")

print("\n" + "=" * 50)
print("Example sorting comparison:")
print("=" * 50)

# Your example cycles
cycles = [
    "P4801 R4800 P4810 R4809 P4809 R4808 P4808 R4807 P4807 R4806 P4806 R4805 P4805 R4804 P4804 R4803 P4803 R4802 P4802 R4801",
    "P481 R480 P490 R489 P489 R488 P488 R487 P487 R486 P486 R485 P485 R484 P484 R483 P483 R482 P482 R481"
]

print("\nBEFORE normalization:")
for i, c in enumerate(cycles, 1):
    print(f"{i}. {c[:50]}...")

# Normalize
normalized_cycles = []
for cycle_str in cycles:
    nodes = cycle_str.split()
    normalized = [normalize_node_id(n) for n in nodes]
    normalized_cycles.append(' '.join(normalized))

print("\nAFTER normalization:")
for i, c in enumerate(normalized_cycles, 1):
    print(f"{i}. {c[:50]}...")

# Sort
sorted_cycles = sorted(normalized_cycles)
print("\nAFTER sorting:")
for i, c in enumerate(sorted_cycles, 1):
    print(f"{i}. {c[:50]}...")
