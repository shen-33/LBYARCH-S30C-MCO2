section .data
    divisor dq 255.0

section .text
    bits 64
    default rel
    global imgCvtGrayIntToDouble

; void imgCvtGrayIntToDouble(int height, int width, const uint8_t *in, double *out)
; Windows x64 ABI: ecx = height, edx = width, r8 = in, r9 = out
imgCvtGrayIntToDouble:
    ; Guard against non-positive dimensions
    test ecx, ecx
    jle .done
    test edx, edx
    jle .done

    ; Compute total pixel count (rax = height * width)
    movsxd rax, ecx
    movsxd r10, edx
    imul rax, r10

    ; Load divisor (255.0) and initialize pixel index
    movsd xmm1, [divisor]
    xor r10, r10

.loop:
    ; Convert uint8 pixel to double and normalize: out[i] = (double)in[i] / 255.0
    movzx r11d, byte [r8 + r10]
    cvtsi2sd xmm0, r11d
    divsd xmm0, xmm1
    movsd [r9 + r10 * 8], xmm0

    inc r10
    cmp r10, rax
    jl .loop

.done:
    ret