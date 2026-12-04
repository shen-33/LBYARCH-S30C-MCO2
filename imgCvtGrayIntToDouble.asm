section .data
    divisor dq 255.0

section .text
    bits 64
    default rel
    global imgCvtGrayIntToDouble

; void imgCvtGrayIntToDouble(int height, int width, const uint8_t *in, double *out)
; ecx = height, edx = width, r8 = in, r9 = out
imgCvtGrayIntToDouble:
    movsxd rax, ecx
    movsxd r10, edx
    imul rax, r10
    test rax, rax
    jle .done

    movsd xmm1, [divisor]
    xor r10, r10

.loop:
    movzx r11d, byte [r8 + r10]
    cvtsi2sd xmm0, r11d
    divsd xmm0, xmm1
    movsd [r9 + r10 * 8], xmm0

    inc r10
    cmp r10, rax
    jl .loop

.done:
    ret