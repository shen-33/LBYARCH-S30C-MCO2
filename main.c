#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <windows.h>

#define RUNS 30

// x86-64 assembly implementation (scalar SIMD)
extern void imgCvtGrayIntToDouble(int height, int width, const uint8_t *in, double *out);

// C reference implementation: f = i / 255.0
void imgCvtGrayIntToDouble_C(int height, int width, const uint8_t *in, double *out) {
    size_t total = (size_t)height * (size_t)width;
    for (size_t i = 0; i < total; i++) {
        out[i] = (double)in[i] / 255.0;
    }
}

// Convert QPC tick delta to milliseconds (integer subtraction avoids precision loss)
double elapsed_ms(LARGE_INTEGER start, LARGE_INTEGER end, LARGE_INTEGER freq) {
    return (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)freq.QuadPart;
}

// Verify C and x86-64 outputs match within tolerance
int check_correctness(size_t total, const double *c_out, const double *asm_out) {
    for (size_t i = 0; i < total; i++) {
        if (fabs(c_out[i] - asm_out[i]) > 1e-9) {
            return 0;
        }
    }
    return 1;
}

// Print converted 2D grayscale matrix (2 decimal places)
void print_matrix(int height, int width, const double *img) {
    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++) {
            printf("%.2f", img[r * width + c]);
            if (c < width - 1) printf(" ");
        }
        printf("\n");
    }
}

// Option 1: collect dimensions and pixel values from user, then convert and verify
void run_manual(void) {
    int height, width;
    printf("Enter height and width: ");
    if (scanf("%d %d", &height, &width) != 2 || height <= 0 || width <= 0) {
        printf("Invalid dimensions.\n");
        return;
    }

    size_t total = (size_t)height * (size_t)width;
    uint8_t *in = (uint8_t *)malloc(total * sizeof(uint8_t));
    double *out_c = (double *)malloc(total * sizeof(double));
    double *out_asm = (double *)malloc(total * sizeof(double));
    if (!in || !out_c || !out_asm) {
        printf("Memory allocation failed.\n");
        free(in);
        free(out_c);
        free(out_asm);
        return;
    }

    printf("Enter %zu pixel values (0-255):\n", total);
    for (size_t i = 0; i < total; i++) {
        int val;
        if (scanf("%d", &val) != 1) {
            printf("Invalid input.\n");
            free(in);
            free(out_c);
            free(out_asm);
            return;
        }
        // Consume optional comma/whitespace separator and clamp to uint8 range
        if (i + 1 < total) {
            scanf(" ,");
        }
        if (val < 0) val = 0;
        if (val > 255) val = 255;
        in[i] = (uint8_t)val;
    }

    imgCvtGrayIntToDouble_C(height, width, in, out_c);
    imgCvtGrayIntToDouble(height, width, in, out_asm);

    printf("\nOutput (x86-64):\n");
    print_matrix(height, width, out_asm);

    int ok = check_correctness(total, out_c, out_asm);
    printf("\nCorrectness Check (C vs x86-64): %s\n", ok ? "PASSED" : "FAILED");

    free(in);
    free(out_c);
    free(out_asm);
}

// Option 2: run 3x4 spec sample and 30-run benchmarks (10x10, 100x100, 1000x1000)
void run_benchmarks(void) {
    printf("=== Sample 3x4 Specification Test ===\n");
    uint8_t sample_in[12] = {
        64,  89, 114, 84,
        140, 166, 191, 84,
        216, 242,  38, 84
    };
    double sample_c[12], sample_asm[12];

    imgCvtGrayIntToDouble_C(3, 4, sample_in, sample_c);
    imgCvtGrayIntToDouble(3, 4, sample_in, sample_asm);

    print_matrix(3, 4, sample_asm);
    printf("Correctness Check: %s\n\n",
           check_correctness(12, sample_c, sample_asm) ? "PASSED" : "FAILED");

    printf("=== Performance Benchmark (%d runs each) ===\n", RUNS);
    int sizes[3] = {10, 100, 1000};
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    srand((unsigned int)time(NULL));

    for (int s = 0; s < 3; s++) {
        int h = sizes[s];
        int w = sizes[s];
        size_t total = (size_t)h * (size_t)w;

        uint8_t *in = (uint8_t *)malloc(total * sizeof(uint8_t));
        double *out_c = (double *)malloc(total * sizeof(double));
        double *out_asm = (double *)malloc(total * sizeof(double));
        if (!in || !out_c || !out_asm) {
            printf("Memory allocation failed for %dx%d.\n", h, w);
            free(in);
            free(out_c);
            free(out_asm);
            continue;
        }

        // Initialize random input pixels (excluded from timing)
        for (size_t i = 0; i < total; i++) {
            in[i] = (uint8_t)(rand() % 256);
        }

        // Time C reference function over RUNS iterations
        double total_c_ms = 0.0, min_c_ms = 1e30, max_c_ms = 0.0;
        int c_runs = 0;
        for (int r = 0; r < RUNS; r++) {
            LARGE_INTEGER start, end;
            QueryPerformanceCounter(&start);
            imgCvtGrayIntToDouble_C(h, w, in, out_c);
            QueryPerformanceCounter(&end);
            double dt = elapsed_ms(start, end, freq);
            total_c_ms += dt;
            if (dt < min_c_ms) min_c_ms = dt;
            if (dt > max_c_ms) max_c_ms = dt;
            c_runs++;
        }

        // Time x86-64 assembly function over RUNS iterations
        double total_asm_ms = 0.0, min_asm_ms = 1e30, max_asm_ms = 0.0;
        int asm_runs = 0;
        for (int r = 0; r < RUNS; r++) {
            LARGE_INTEGER start, end;
            QueryPerformanceCounter(&start);
            imgCvtGrayIntToDouble(h, w, in, out_asm);
            QueryPerformanceCounter(&end);
            double dt = elapsed_ms(start, end, freq);
            total_asm_ms += dt;
            if (dt < min_asm_ms) min_asm_ms = dt;
            if (dt > max_asm_ms) max_asm_ms = dt;
            asm_runs++;
        }

        int ok = check_correctness(total, out_c, out_asm);
        printf("Size: %dx%d (%zu pixels)\n", h, w, total);
        printf("  C      (%d runs) : Avg = %.6f ms | Min = %.6f ms | Max = %.6f ms | Total = %.6f ms\n",
               c_runs, total_c_ms / c_runs, min_c_ms, max_c_ms, total_c_ms);
        printf("  x86-64 (%d runs) : Avg = %.6f ms | Min = %.6f ms | Max = %.6f ms | Total = %.6f ms\n",
               asm_runs, total_asm_ms / asm_runs, min_asm_ms, max_asm_ms, total_asm_ms);
        printf("  Sample Pixels    : in[0]=%u -> C=%.4f, ASM=%.4f\n", in[0], out_c[0], out_asm[0]);
        printf("  Correctness      : %s\n\n", ok ? "PASSED" : "FAILED");

        free(in);
        free(out_c);
        free(out_asm);
    }
}

int main(void) {
    int choice;
    do {
        printf("\nGrayscale Int to Double Converter\n");
        printf("1. Manual Input\n");
        printf("2. Run Sample Test & Benchmarks (10x10, 100x100, 1000x1000)\n");
        printf("0. Exit\n");
        printf("Select option: ");

        if (scanf("%d", &choice) != 1) break;

        if (choice == 1) {
            run_manual();
        } else if (choice == 2) {
            run_benchmarks();
        } else if (choice != 0) {
            printf("Invalid option.\n");
        }
    } while (choice != 0);

    return 0;
}