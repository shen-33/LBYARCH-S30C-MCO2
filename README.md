# Grayscale Image Conversion (`uint8` to `double`) — C & x86-64 Assembly by Lance Dimalanta and Shen Tang

This project converts an 8-bit unsigned integer grayscale image (`0–255`) into a double-precision floating-point representation (`0.0–1.0`) using the mapping:

$$f = \frac{i}{255.0}$$

- **C (`main.c`)**: Handles input collection, dynamic memory allocation, output display, correctness verification via a C reference function (`imgCvtGrayIntToDouble_C`), and high-resolution timing (`QueryPerformanceCounter`).
- **x86-64 Assembly (`imgCvtGrayIntToDouble.asm`)**: Performs the pixel conversion using functional scalar SIMD registers (`xmm0`, `xmm1`) and scalar SIMD floating-point instructions (`movsd`, `cvtsi2sd`, `divsd`).

## Build & Run

Requires **NASM** and **MinGW-w64 GCC** on Windows x64:

```bat
nasm -f win64 imgCvtGrayIntToDouble.asm -o imgCvtGrayIntToDouble.obj
gcc -std=c99 main.c imgCvtGrayIntToDouble.obj -o main.exe -lm
main.exe
```

Or run `build.bat`.

---

## 1. Execution Time & Performance Analysis

Each image size was benchmarked over **30 iterations**, timing only the conversion function call (excluding memory allocation, random pixel generation, and printing).

| Image Size | Total Pixels | Avg Execution Time — C (ms) | Avg Execution Time — x86-64 (ms) | Correctness |
| :--- | :---: | :---: | :---: | :---: |
| 10 × 10 | 100 | 0.000200 | 0.000447 | PASSED |
| 100 × 100 | 10,000 | 0.022757 | 0.045150 | PASSED |
| 1000 × 1000 | 1,000,000 | 1.922007 | 4.377107 | PASSED |

### Performance Analysis

1. **Linear Scaling with Pixel Count (O(W X H)):**
   Both implementations make a single pass over all $W \times H$ pixels. Increasing the image size by $100\times$ from `10×10` (100 pixels) to `100×100` (10,000 pixels) and `1000×1000` (1,000,000 pixels) scales execution time almost proportionally by $\sim 100\times$ at each step for both C (`0.000200 ms` $\rightarrow$ `0.022757 ms` $\rightarrow$ `1.922007 ms`) and x86-64 (`0.000447 ms` $\rightarrow$ `0.045150 ms` $\rightarrow$ `4.377107 ms`).

2. **C vs. x86-64 Assembly Performance (~2.1× Difference):**
   Across all three image sizes, the GCC-compiled C version consistently ran roughly $2.1\times$ faster than the hand-written x86-64 routine. This is caused by a **partial-register false dependency** in the x86-64 loop: `cvtsi2sd xmm0, r11d` modifies only the lower 64 bits of `xmm0` while preserving the upper 64 bits from the previous iteration's `divsd xmm0, xmm1`. Because of this dependency, the CPU cannot overlap `divsd` instructions across iterations and is bound by full `divsd` latency per pixel. GCC automatically inserts a zeroing instruction (`pxor xmm0, xmm0`) before `cvtsi2sd`, breaking the false dependency so the CPU's out-of-order pipeline can overlap multiple divisions concurrently.

3. **Scalar SIMD Cost & Memory Footprint:**
   The main per-pixel bottleneck is scalar double-precision division (`divsd`). At `10×10` and `100×100`, both arrays fit comfortably in L1/L2 cache (~90 KB total for `100×100`), whereas `1000×1000` requires ~9 MB (1 MB `uint8_t` input + 8 MB `double` output), which fits in L3 cache on modern CPUs and keeps scaling close to linear.

4. **Correctness:**
   Both the C and x86-64 implementations perform standard IEEE-754 double-precision division by `255.0`, passing the element-by-element correctness check (`fabs(c_out[i] - asm_out[i]) <= 1e-9`) across the 3×4 specification sample and all randomized benchmark sizes.

---

## 2. Program Output & Correctness Check Screenshots

### Sample 3×4 Input & Manual Test
![Manual Test Output](screenshots/manual_output.png)

### 30-Run Benchmark & Correctness Check (10×10, 100×100, 1000×1000)
![Benchmark Output](screenshots/benchmark_output.png)

---

## 3. Video Walkthrough

- **Demo Video (5–10 mins):** (https://drive.google.com/file/d/1IOey7WRqSGqKkqb96quHc1bnN2udK1NJ/view?usp=sharing)
