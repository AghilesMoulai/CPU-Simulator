# CPU Simulator  

## LU2IN006 – Project Report

**Contributors:**  

- Aghiles MOULAI - <Aghiles.Moulai.pro@gmail.com>  
- Long KEO  

---

## 1. Introduction

The objective of this project is to design a **CPU simulator** capable of:

- Reading a program written in pseudo-assembly
- Decoding instructions
- Executing the program

The simulator reproduces:

- Register management
- Memory segment handling
- Stack operations
- Different addressing modes

---

## 2. Structures and Organization

### 2.1 Data Structures

- **CPU**: main structure containing registers, segments, and memory  
- **MemoryHandler**: manages segment allocation  
- **HashMap**: key-value dictionary used for registers, labels, and variables  
- **Segment**: allocated memory block identified by a name and range  
- **Instruction**: structure representing a line of assembly code  
- **ParserResult**: contains the `.DATA`, `.CODE` sections and symbol tables  

---

### 2.2 File Organization

```.
├── main.c # Main program
├── cpu.c/h # CPU logic
├── memory.c/h # Memory management
├── parser.c/h # Assembly file parsing
├── hashmap.c/h # Hash table implementation
├── test_*.c # Unit tests
├── program.asm # Example assembly program
└── Makefile # Build configuration
```

- `main.c`: interactive execution  
- `cpu.c/h`: processor logic  
- `memory.c/h`: memory management  
- `parser.c/h`: assembly file parsing (.asm)  
- `hashmap.c/h`: hash table implementation  
- `test_*.c`: unit tests  

---

## 3. Algorithms

- Implementation of the **djb2** hash function in `simpl_hash`  
- `free_memory` function to properly release allocated segments  
- `search_and_replace_with_brackets` function to handle operands and labels  

---

## 4. Compilation and Execution

### Main Program

```bash
make main
./main program.asm
```

### Unit Tests

#### HashMap

```bash
make hash
./hash
```

#### Memory

```bash
make memo
./memo
```

#### Parser

```bash
make pars
./pars
```

#### CPU

```bash
make cput
./cput
```
