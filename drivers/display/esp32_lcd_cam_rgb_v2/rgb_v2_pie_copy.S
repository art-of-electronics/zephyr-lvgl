/*
 * ESP32-S3 PIE copy, Xtensa windowed ABI.
 *
 * void rgb_v2_pie_copy_aligned16(void *destination, const void *source, size_t size)
 * a2=destination, a3=source, a4=size; all aligned to 16 bytes.
 *
 * The C wrapper temporarily enables CPENABLE[3]. Preserve QR registers q0
 * and q1, including when the caller (e.g. an ISR) interrupted PIE-using code.
 * No memory is accessed outside the requested transfer range.
 */
    .text
    .balign 4
    .global rgb_v2_pie_copy_aligned16
    .type rgb_v2_pie_copy_aligned16, @function
rgb_v2_pie_copy_aligned16:
    entry a1, 64

    /* 32 bytes of 16-byte aligned QR save space at [sp+16, sp+48). */
    addi a6, a1, 16
    ee.vst.128.ip q0, a6, 16
    ee.vst.128.ip q1, a6, 16

    /* Order the subsequent PIE accesses after preceding scalar writes. */
    memw

    /* 32-byte vector loop. */
    srli a5, a4, 5
    loopgtz a5, .Lrgb_pie_tail
    ee.vld.128.ip q0, a3, 16
    ee.vld.128.ip q1, a3, 16
    ee.vst.128.ip q0, a2, 16
    ee.vst.128.ip q1, a2, 16

.Lrgb_pie_tail:
    /* 16-byte remainder (size is a multiple of 16). */
    bbci a4, 4, .Lrgb_pie_restore
    ee.vld.128.ip q0, a3, 16
    ee.vst.128.ip q0, a2, 16

.Lrgb_pie_restore:
    addi a6, a1, 16
    ee.vld.128.ip q0, a6, 16
    ee.vld.128.ip q1, a6, 16
    /* Make vector stores visible before GDMA reads the bounce buffer. */
    memw
    retw.n
    .size rgb_v2_pie_copy_aligned16, .-rgb_v2_pie_copy_aligned16
