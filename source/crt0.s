// SPDX-License-Identifier: GPL-2.0-only
.section ".text.crt0", "ax"
.global __module_start
.hidden __module_start
__module_start:
    b 1f
    .word __nx_mod0 - __module_start
1:
    b .

.section ".text.refresh", "ax"
.global _ZN2nn2vi30QueryDisplayCurrentRefreshRateEPNS0_11RefreshRateEPKNS0_7DisplayE
.type _ZN2nn2vi30QueryDisplayCurrentRefreshRateEPNS0_11RefreshRateEPKNS0_7DisplayE, %function
.balign 4
_ZN2nn2vi30QueryDisplayCurrentRefreshRateEPNS0_11RefreshRateEPKNS0_7DisplayE:
    mov x2, x20
    mov x3, x30
    b queryRefreshRate

.section ".rodata.mod0", "a"
.align 2
__nx_mod0:
    .ascii "MOD0"
    .word __dynamic_start__ - __nx_mod0
    .word __bss_start__ - __nx_mod0
    .word __bss_end__ - __nx_mod0
    .word __eh_frame_hdr_start__ - __nx_mod0
    .word __eh_frame_hdr_end__ - __nx_mod0
    .word moduleObject - __nx_mod0
