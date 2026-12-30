/********************************************************************
*
* SOC PBIST PROPERTIES. header file
*
* Copyright (C) 2015-2025 Texas Instruments Incorporated.
*  Redistribution and use in source and binary forms, with or without
*  modification, are permitted provided that the following conditions
*  are met:
*
*    Redistributions of source code must retain the above copyright
*    notice, this list of conditions and the following disclaimer.
*
*    Redistributions in binary form must reproduce the above copyright
*    notice, this list of conditions and the following disclaimer in the
*    documentation and/or other materials provided with the
*    distribution.
*
*    Neither the name of Texas Instruments Incorporated nor the names of
*    its contributors may be used to endorse or promote products derived
*    from this software without specific prior written permission.
*
*  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
*  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
*  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
*  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
*  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
*  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
*  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
*  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
*  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
*  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
*  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
*/
#ifndef CSLR_SOC_PBIST_H_
#define CSLR_SOC_PBIST_H_

#include <ti/csl/cslr.h>
#include <ti/csl/tistdtypes.h>
#ifdef __cplusplus
extern "C"
{
#endif

/*
* Auto-generated CSL definitions for SoC PBIST Instances:
*/


/* Properties of PBIST instances in: C7X256V0 */
#define CSL_C7X256V0_NUM_TEST_VECTORS                                                              (2U)
#define CSL_C7X256V0_ALGO_BITMAP_0                                                                 (0x0000000000000055U)
#define CSL_C7X256V0_MEM_BITMAP_0                                                                  (0x00000000000E2366U)
#define CSL_C7X256V0_ALGO_BITMAP_1                                                                 (0x00000000000000AAU)
#define CSL_C7X256V0_MEM_BITMAP_1                                                                  (0x0000000002C00000U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CA0                                                (0x00000000U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CA1                                                (0x000000ffU)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CA2                                                (0x000000ffU)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CA3                                                (0x00000000U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CL0                                                (0x0000003fU)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CL1                                                (0x00000003U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CL2                                                (0x00000007U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CL3                                                (0x000000ffU)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CMS                                                (0x00000000U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_CSR                                                (0x00000008U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_I0                                                 (0x00000001U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_I1                                                 (0x00000004U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_I2                                                 (0x00000007U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_I3                                                 (0x00000000U)
#define CSL_C7X256V0_FAIL_INSERTION_TEST_VECTOR_RAMT                                               (0x09094014U)

/* Properties of PBIST instances in: PBIST0 */
#define CSL_PBIST0_NUM_TEST_VECTORS                                                                (2U)
#define CSL_PBIST0_ALGO_BITMAP_0                                                                   (0x0000000000000055U)
#define CSL_PBIST0_MEM_BITMAP_0                                                                    (0x00000000002AB509U)
#define CSL_PBIST0_ALGO_BITMAP_1                                                                   (0x00000000000000AAU)
#define CSL_PBIST0_MEM_BITMAP_1                                                                    (0x0000525104800000U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00000047U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00000047U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000007U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x00000023U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x00000001U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x00000006U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x0000003fU)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000003U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00007f00U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000002U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x00000005U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000002U)
#define CSL_PBIST0_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x240d2028U)

/* Properties of PBIST instances in: PBIST1 */
#define CSL_PBIST1_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST1_ALGO_BITMAP_0                                                                   (0x000000000000000FU)
#define CSL_PBIST1_MEM_BITMAP_0                                                                    (0x0000000000094824U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x000003ffU)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x000003ffU)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000000ffU)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x00000003U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x00000009U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x000003ffU)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00030000U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000004U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x00000009U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST1_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x01104028U)

/* Properties of PBIST instances in: PBIST2 */
#define CSL_PBIST2_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST2_ALGO_BITMAP_0                                                                   (0x000000000000000FU)
#define CSL_PBIST2_MEM_BITMAP_0                                                                    (0x0000000000094824U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x000003ffU)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x000003ffU)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000000ffU)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x00000003U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x00000009U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x000003ffU)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x000c0000U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000004U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x00000009U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST2_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x06124028U)

/* Properties of PBIST instances in: PBIST4 */
#define CSL_PBIST4_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST4_ALGO_BITMAP_0                                                                   (0x000000000000001EU)
#define CSL_PBIST4_MEM_BITMAP_0                                                                    (0x0000000000000004U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00003fffU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00003fffU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000003ffU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x0000000fU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x0000000dU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x00003fffU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00000001U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000010U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x0000000dU)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST4_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x01002628U)

/* Properties of PBIST instances in: PBIST5 */
#define CSL_PBIST5_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST5_ALGO_BITMAP_0                                                                   (0x000000000000001EU)
#define CSL_PBIST5_MEM_BITMAP_0                                                                    (0x0000000000000004U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00003fffU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00003fffU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000003ffU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x0000000fU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x0000000dU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x00003fffU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00000100U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000010U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x0000000dU)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST5_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x01082628U)

/* Properties of PBIST instances in: PBIST6 */
#define CSL_PBIST6_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST6_ALGO_BITMAP_0                                                                   (0x000000000000001EU)
#define CSL_PBIST6_MEM_BITMAP_0                                                                    (0x0000000000000004U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00003fffU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00003fffU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000003ffU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x0000000fU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x0000000dU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x00003fffU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00000100U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000010U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x0000000dU)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST6_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x01082628U)

/* Properties of PBIST instances in: PBIST7 */
#define CSL_PBIST7_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST7_ALGO_BITMAP_0                                                                   (0x000000000000001EU)
#define CSL_PBIST7_MEM_BITMAP_0                                                                    (0x0000000000000004U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00003fffU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00003fffU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000003ffU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x0000000fU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x0000000dU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x00003fffU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00000010U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000010U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x0000000dU)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST7_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x02042628U)

/* Properties of PBIST instances in: PBIST8 */
#define CSL_PBIST8_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST8_ALGO_BITMAP_0                                                                   (0x000000000000001EU)
#define CSL_PBIST8_MEM_BITMAP_0                                                                    (0x0000000000000004U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00003fffU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00003fffU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000003ffU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x0000000fU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x0000000dU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x00003fffU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00000100U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000010U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x0000000dU)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST8_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x01082628U)

/* Properties of PBIST instances in: PBIST9 */
#define CSL_PBIST9_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST9_ALGO_BITMAP_0                                                                   (0x000000000000001EU)
#define CSL_PBIST9_MEM_BITMAP_0                                                                    (0x0000000000000004U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x00003fffU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x00003fffU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000003ffU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x0000000fU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x0000000dU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x00003fffU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x00000010U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000010U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x0000000dU)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST9_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x02042628U)

/* Properties of PBIST instances in: PBIST10 */
#define CSL_PBIST10_NUM_TEST_VECTORS                                                               (1U)
#define CSL_PBIST10_ALGO_BITMAP_0                                                                  (0x000000000000001EU)
#define CSL_PBIST10_MEM_BITMAP_0                                                                   (0x0000000000000004U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CA0                                                 (0x00000000U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CA1                                                 (0x00003fffU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CA2                                                 (0x00003fffU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CA3                                                 (0x00000000U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CL0                                                 (0x000003ffU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CL1                                                 (0x0000000fU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CL2                                                 (0x0000000dU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CL3                                                 (0x00003fffU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CMS                                                 (0x00000000U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_CSR                                                 (0x00000001U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_I0                                                  (0x00000001U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_I1                                                  (0x00000010U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_I2                                                  (0x0000000dU)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_I3                                                  (0x00000000U)
#define CSL_PBIST10_FAIL_INSERTION_TEST_VECTOR_RAMT                                                (0x02002628U)

/* Properties of PBIST instances in: PBIST11 */
#define CSL_PBIST11_NUM_TEST_VECTORS                                                               (1U)
#define CSL_PBIST11_ALGO_BITMAP_0                                                                  (0x000000000000001EU)
#define CSL_PBIST11_MEM_BITMAP_0                                                                   (0x0000000000000004U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CA0                                                 (0x00000000U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CA1                                                 (0x00003fffU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CA2                                                 (0x00003fffU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CA3                                                 (0x00000000U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CL0                                                 (0x000003ffU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CL1                                                 (0x0000000fU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CL2                                                 (0x0000000dU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CL3                                                 (0x00003fffU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CMS                                                 (0x00000000U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_CSR                                                 (0x00000100U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_I0                                                  (0x00000001U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_I1                                                  (0x00000010U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_I2                                                  (0x0000000dU)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_I3                                                  (0x00000000U)
#define CSL_PBIST11_FAIL_INSERTION_TEST_VECTOR_RAMT                                                (0x01082628U)

/* Properties of PBIST instances in: PBIST12 */
#define CSL_PBIST12_NUM_TEST_VECTORS                                                               (1U)
#define CSL_PBIST12_ALGO_BITMAP_0                                                                  (0x000000000000001EU)
#define CSL_PBIST12_MEM_BITMAP_0                                                                   (0x0000000000000004U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CA0                                                 (0x00000000U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CA1                                                 (0x00003fffU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CA2                                                 (0x00003fffU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CA3                                                 (0x00000000U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CL0                                                 (0x000003ffU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CL1                                                 (0x0000000fU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CL2                                                 (0x0000000dU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CL3                                                 (0x00003fffU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CMS                                                 (0x00000000U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_CSR                                                 (0x00000100U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_I0                                                  (0x00000001U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_I1                                                  (0x00000010U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_I2                                                  (0x0000000dU)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_I3                                                  (0x00000000U)
#define CSL_PBIST12_FAIL_INSERTION_TEST_VECTOR_RAMT                                                (0x01082628U)

/* Properties of PBIST instances in: PBIST13 */
#define CSL_PBIST13_NUM_TEST_VECTORS                                                               (1U)
#define CSL_PBIST13_ALGO_BITMAP_0                                                                  (0x000000000000001EU)
#define CSL_PBIST13_MEM_BITMAP_0                                                                   (0x0000000000000004U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CA0                                                 (0x00000000U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CA1                                                 (0x00003fffU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CA2                                                 (0x00003fffU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CA3                                                 (0x00000000U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CL0                                                 (0x000003ffU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CL1                                                 (0x0000000fU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CL2                                                 (0x0000000dU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CL3                                                 (0x00003fffU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CMS                                                 (0x00000000U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_CSR                                                 (0x00000100U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_I0                                                  (0x00000001U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_I1                                                  (0x00000010U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_I2                                                  (0x0000000dU)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_I3                                                  (0x00000000U)
#define CSL_PBIST13_FAIL_INSERTION_TEST_VECTOR_RAMT                                                (0x01082628U)

/* Properties of PBIST instances in: WKUP_PBIST0 */
#define CSL_WKUP_PBIST0_NUM_TEST_VECTORS                                                           (2U)
#define CSL_WKUP_PBIST0_ALGO_BITMAP_0                                                              (0x00000000000000AAU)
#define CSL_WKUP_PBIST0_MEM_BITMAP_0                                                               (0x000000000020084AU)
#define CSL_WKUP_PBIST0_ALGO_BITMAP_1                                                              (0x0000000000000154U)
#define CSL_WKUP_PBIST0_MEM_BITMAP_1                                                               (0x0000000010000000U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA0                                             (0x00000000U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA1                                             (0x000003ffU)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA2                                             (0x000003ffU)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CA3                                             (0x00000000U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL0                                             (0x000000ffU)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL1                                             (0x00000003U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL2                                             (0x00000009U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CL3                                             (0x000003ffU)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CMS                                             (0x00000000U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_CSR                                             (0x00100000U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_I0                                              (0x00000001U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_I1                                              (0x00000004U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_I2                                              (0x00000009U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_I3                                              (0x00000000U)
#define CSL_WKUP_PBIST0_FAIL_INSERTION_TEST_VECTOR_RAMT                                            (0x1a142728U)

/* Properties of PBIST instances in: PBIST3 */
#define CSL_PBIST3_NUM_TEST_VECTORS                                                                (1U)
#define CSL_PBIST3_ALGO_BITMAP_0                                                                   (0x000000000000000FU)
#define CSL_PBIST3_MEM_BITMAP_0                                                                    (0x00000000000000A5U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CA0                                                  (0x00000000U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CA1                                                  (0x000003ffU)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CA2                                                  (0x000003ffU)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CA3                                                  (0x00000000U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CL0                                                  (0x000000ffU)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CL1                                                  (0x00000003U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CL2                                                  (0x00000009U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CL3                                                  (0x000003ffU)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CMS                                                  (0x00000000U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_CSR                                                  (0x07000000U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_I0                                                   (0x00000001U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_I1                                                   (0x00000004U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_I2                                                   (0x00000009U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_I3                                                   (0x00000000U)
#define CSL_PBIST3_FAIL_INSERTION_TEST_VECTOR_RAMT                                                 (0x08194028U)

#ifdef __cplusplus
}
#endif
#endif /* CSLR_SOC_PBIST_H_ */

