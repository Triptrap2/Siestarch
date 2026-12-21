# Siesta Archive

**Author: Siesta**

`siestarch` is a small, dependency-free command-line utility that compresses one file into a portable `.sarc` archive and extracts it safely. It uses canonical Huffman coding, a parallel analysis stage, and CRC-32 integrity verification.

> **Note:** `siestarch` is a CLI application — run it from PowerShell or Command Prompt. Double-clicking `siestarch.exe` closes the window immediately after displaying help; use `run-cli.bat` if you want a persistent help window.

## Build

Requires CMake and a C++ compiler

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## CLI

```text
siestarch compress <input-file> <archive.sarc> [--threads N]
siestarch extract  <archive.sarc> <output-file>
siestarch verify   <archive.sarc>
siestarch help
```

Examples:

```powershell
.\build\Release\siestarch compress report.txt report.sarc --threads 4
.\build\Release\siestarch verify report.sarc
.\build\Release\siestarch extract report.sarc restored-report.txt
```

The extractor writes to a temporary sibling file and renames it only after a complete CRC-32 verification succeeds. A damaged archive therefore cannot replace an existing output file.
It works losslessly on any single regular file (text, UTF-8, CSV/JSON, source code, binaries, and empty files). Directories and file metadata are not supported, and tiny or already-compressed files will grow slightly due to the fixed 2,074-byte `.sarc` header.

## Format and limits

The `.sarc` format stores magic/version metadata, original size, CRC-32, a 256-entry frequency table, and packed Huffman payload bits. It is deliberately single-file and does not traverse archive paths, so extraction cannot write outside the output path explicitly supplied by the user. This implementation rejects archives larger than 16 GiB. See `BENCHMARKS.txt` for sample compression ratios and timings.
