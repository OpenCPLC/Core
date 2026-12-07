// .tests/g474/fpu.c

/**
 * Assembly of the FPU checks of `cases_vrts`: registers of the FPU loaded, left to sit
 * and the ones that changed counted. A unit of its own, since the analyzer reads
 * the result of a naked function as never set, `r0` being set by the assembly alone.
 */
#include <stdint.h>

#include "tests.h"

//--------------------------------------------------------------------------------------------- API

// `s16-s31` loaded with `base`, `base + 1`, ..., `let` called `rounds` times,
// the registers that changed on the way counted in `r0`.
__attribute__((naked)) uint32_t fpu_hold(uint32_t base, uint32_t rounds)
{
  __asm volatile(
    "push {r4, r5, r6, lr}\n"
    "vpush {s16-s31}\n"
    "mov r6, r0\n"
    "mov r4, r1\n"
    "mov r5, r6\n"
    "vmov s16, r5\n adds r5, #1\n vmov s17, r5\n adds r5, #1\n"
    "vmov s18, r5\n adds r5, #1\n vmov s19, r5\n adds r5, #1\n"
    "vmov s20, r5\n adds r5, #1\n vmov s21, r5\n adds r5, #1\n"
    "vmov s22, r5\n adds r5, #1\n vmov s23, r5\n adds r5, #1\n"
    "vmov s24, r5\n adds r5, #1\n vmov s25, r5\n adds r5, #1\n"
    "vmov s26, r5\n adds r5, #1\n vmov s27, r5\n adds r5, #1\n"
    "vmov s28, r5\n adds r5, #1\n vmov s29, r5\n adds r5, #1\n"
    "vmov s30, r5\n adds r5, #1\n vmov s31, r5\n"
    "1:\n"
    "bl let\n"
    "subs r4, #1\n"
    "bne 1b\n"
    "movs r0, #0\n"
    "mov r5, r6\n"
    "vmov r1, s16\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s17\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s18\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s19\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s20\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s21\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s22\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s23\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s24\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s25\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s26\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s27\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s28\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s29\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s30\n cmp r1, r5\n it ne\n addne r0, #1\n adds r5, #1\n"
    "vmov r1, s31\n cmp r1, r5\n it ne\n addne r0, #1\n"
    "vpop {s16-s31}\n"
    "pop {r4, r5, r6, pc}\n"
  );
}

// `s0-s15` loaded with `base` onwards, `loops` rounds of an empty loop for interrupts
// to land in, the registers that changed counted in `r0`.
__attribute__((naked)) uint32_t fpu_spin(uint32_t base, uint32_t loops)
{
  __asm volatile(
    "mov r2, r0\n"
    "vmov s0, r2\n adds r2, #1\n vmov s1, r2\n adds r2, #1\n"
    "vmov s2, r2\n adds r2, #1\n vmov s3, r2\n adds r2, #1\n"
    "vmov s4, r2\n adds r2, #1\n vmov s5, r2\n adds r2, #1\n"
    "vmov s6, r2\n adds r2, #1\n vmov s7, r2\n adds r2, #1\n"
    "vmov s8, r2\n adds r2, #1\n vmov s9, r2\n adds r2, #1\n"
    "vmov s10, r2\n adds r2, #1\n vmov s11, r2\n adds r2, #1\n"
    "vmov s12, r2\n adds r2, #1\n vmov s13, r2\n adds r2, #1\n"
    "vmov s14, r2\n adds r2, #1\n vmov s15, r2\n"
    "1:\n"
    "subs r1, #1\n"
    "bne 1b\n"
    "mov r2, r0\n"
    "movs r0, #0\n"
    "vmov r1, s0\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s1\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s2\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s3\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s4\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s5\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s6\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s7\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s8\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s9\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s10\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s11\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s12\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s13\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s14\n cmp r1, r2\n it ne\n addne r0, #1\n adds r2, #1\n"
    "vmov r1, s15\n cmp r1, r2\n it ne\n addne r0, #1\n"
    "bx lr\n"
  );
}

//-------------------------------------------------------------------------------------------------
