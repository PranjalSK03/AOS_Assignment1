# Assignment1

<br>

## Objective – Question 1

The first task focuses on implementing different file reversal strategies using only low-level system calls in C++.  
The program should take an input file, reverse its contents according to a selected mode (flag), and store the result in a new file within a dedicated directory (`Assignment1`).  
It must handle large files efficiently (sizes possibly exceeding available RAM), display real-time progress during writing, and ensure correct file and directory permissions are applied.

---

## Code Structure and Workflow

The program is organized into a set of modular functions, each with a specific purpose related to file handling and reversal.  
All file operations rely exclusively on low-level Linux system calls (`open`, `read`, `write`, `lseek`, `close`) and POSIX-defined structures (`stat`, `fstat`), without using high-level I/O libraries such as `fstream`.

### 1. Core Helper Functions
- **`flipString(char* str, ssize_t n)`**  
  Reverses the contents of a memory buffer in place. This is used after reading data from a file block before writing it back.

- **`createDir(const char* dirname)`**  
  Checks whether a given directory exists. If not, it creates it with `mkdir` using restricted permissions. If the path exists but is not a directory, it logs an error.

- **`openFile(const char* name, bool read_flag, bool write_flag)`**  
  Opens a file in the specified mode:
  - Read-only
  - Write-only (truncate/create)
  - Read and write combined  
  Performs error handling for missing files or failed open operations.

- **`closeFile(int fd)`**  
  Closes an open file descriptor and exits if closing fails.

- **`checkValidIntegerAndConvert(const char* str, const char* type)`**  
  Verifies that a given string is a valid integer representation and converts it to a `long long`. Reports an error if invalid characters are found.

- **`decideBlockSize(ssize_t file_size)`**  
  Chooses an optimal block size for reading/writing based on the total file size, ensuring efficiency across different file sizes.

- **`getFileSize(int fd)`**  
  Uses `fstat` to obtain a file’s size in bytes.

---

### 2. File Reversal Functions
- **`blockWiseReversal(const char* file_name, long long block_size)`**  
  Reads the file in fixed-size blocks from start to end, reverses each block’s contents individually, and writes them into a new file inside the `Assignment1` directory. Includes a check to prevent using a block size larger than the file itself. Displays progress as a percentage during execution.

- **`fullFileReversal(const char* file_name)`**  
  Reverses the entire file by reading blocks starting from the end of the file and writing them in reverse order to a new file. The block size is chosen dynamically based on file size.

- **`partialRangeReversal(const char* file_name, long long start_index, long long end_index)`**  
  Splits the file into three logical sections:
  1. **Before `start_index`** – reversed block-by-block from back to front.
  2. **Between `start_index` and `end_index`** – copied exactly as in the original file.
  3. **After `end_index`** – reversed from back to front.  
  This allows selective reversal of specific file regions.

---

### 3. Main Function Flow
1. **Argument Parsing**  
   - Validates the number of arguments.  
   - Extracts the reversal mode flag (`0`, `1`, or `2`) from `argv[2]`.
   
2. **Mode Selection**  
   - **Flag 0** – Block-wise reversal (requires block size as extra argument).  
   - **Flag 1** – Full file reversal (no extra parameters).  
   - **Flag 2** – Partial range reversal (requires start and end indexes).

3. **Input Validation**  
   - Confirms numeric parameters are valid and within safe ranges.  
   - Prevents extremely large block sizes to avoid excessive memory use.

4. **Execution**  
   - Calls the appropriate reversal function.  
   - Each function handles file creation inside the `Assignment1` directory, reads data, applies reversal logic where required, and writes the result.

5. **Progress Display**  
   - While processing, percentage completion is calculated and displayed in real time by flushing output buffers immediately after updates.

---

### 4. Output Organization
- Reversed files are saved in the `Assignment1` directory.
- Output filenames are prefixed with the mode number:
  - `0_` for block-wise reversal
  - `1_` for full reversal
  - `2_` for partial range reversal


## How to Run the Program

### 1. Compile
```bash
g++ 2025201079_A1_Q1.cpp -o q1
```

### 2. Run (flag 0)
```bash
./q1 <input_file> 0 <block_size>
```

### 3. Run (flag 1)
```bash
./q1 <input_file> 1
```

### 4. Run (flag 2)
```bash
./q1 <input_file> 2 <start_index> <end_index>
```


---
<br>
<br>



## **Question 2 – File Reversal Validation Utility**

### **Objective**
This program is designed to verify whether different file reversal operations have been performed correctly.  
It supports **three types of validations**:

1. **Block-wise Reversal Validation** – Confirms that each block of the file is reversed properly.
2. **Full File Reversal Validation** – Checks whether the entire file is reversed correctly.
3. **Partial Range Reversal Validation** – Ensures that only the specified range remains unchanged while the rest is reversed.

In addition to content validation, it also:
- Compares file sizes.
- Checks filename and directory consistency.
- Displays read, write, and execute permissions for files and directories.

---

## **Code Structure and Workflow**

The program follows a modular design, split into logical sections:

### **1. File and Directory Utilities**
- **`checkDirExists`** – Confirms whether a directory exists.
- **`openFile` / `closeFile`** – Opens and safely closes files.
- **`getFileSize`** – Retrieves the size of a file.
- **`compareFileSizes`** – Checks if two files are of equal size.

---

### **2. Data and Input Validation**
- **`checkValidIntegerAndConvert`** – Ensures a given string represents a valid integer before converting it.
- **`checkFilenameCorrespondence`** – Validates the naming convention of processed files (`0_`, `1_`, or `2_` prefix).
- **`decideBlockSize`** – Selects block size based on file size for optimal performance.

---

### **3. Permission Handling**
- **`printPermission`** – Displays whether a specific permission (read, write, execute) exists.
- **`displayPermission`** – Lists permissions for users, groups, and others for any file or directory.

---

### **4. Reversal Validation Functions**
- **`blockReversalValidation`** – Reads both files block-by-block, reverses blocks from the processed file in memory, and compares with the original.
- **`fullReversalValidation`** – Reads the processed file backwards, reverses the content, and compares.
- **`partialReversalValidation`** – Divides the file into three segments:
  1. Before the given start index – must be reversed.
  2. Between the start and end indices – must remain unchanged.
  3. After the end index – must be reversed.

---

### **5. Main Program Flow**
1. **Argument Parsing & Validation** – Checks required arguments based on the chosen operation.
2. **Directory & File Checks** – Confirms correct directory name (`Assignment1`) and matching filenames.
3. **File Size Comparison** – Ensures both original and processed files are the same size.
4. **Operation Selection** – Calls the relevant validation function based on input.
5. **Permission Display** – Outputs read/write/execute rights for both files and their directory.
6. **Cleanup** – Releases allocated memory and closes files.

---

## How to Run the Program

### 1. Compile
```bash
g++ 2025201079_A1_Q2.cpp -o q2
```

### 2. Run (flag 0)
```bash
./q2 <new_file_path> <old_file_path> <Directory_path> 0 <block_size>
```

### 3. Run (flag 1)
```bash
./q2 <new_file_path> <old_file_path> <Directory_path> 1
```

### 4. Run (flag 2)
```bash
./q2 <new_file_path> <old_file_path> <Directory_path> 2 <start_index> <end_index>
```
