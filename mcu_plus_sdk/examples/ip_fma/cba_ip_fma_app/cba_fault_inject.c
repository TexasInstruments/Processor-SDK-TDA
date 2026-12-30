/*
 *  Copyright (C) 2026 Texas Instruments Incorporated
 *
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
 */

/**
 *  \file     cba_fault_inject.c
 *
 *  \brief    Fault-injection helper for the CBA example. Models an inadvertent
 *            write/disturb of a CBASS static configuration register so the
 *            periodic readback flags a mismatch and the diagnostic is exercised.
 */

/* ========================================================================== */
/*                             Include Files                                  */
/* ========================================================================== */

#include <stdint.h>
#include <drivers/hw_include/cslr_soc.h>
#include "ip_fma_common.h"
#include "ip_fma_cba.h"
#include "cba_fault_inject.h"

/* ========================================================================== */
/*                           Macros & Typedefs                                */
/* ========================================================================== */

/* Target register: ERR DESTINATION_ID (R/W, DEST_ID[7:0]). The offset comes
 * from ip_fma_cba.h so the disturb and the library's ERR readback share one
 * definition and cannot drift onto different registers. */
#define CBA_FI_REG_ADDR             (CSL_CBASS0_ERR_BASE + IPFMA_CBA_ERR_DESTINATION_ID)
/* Bit flipped to force a value change within the writable DEST_ID field. */
#define CBA_FI_FLIP_BIT             (0x00000001U)

/* ========================================================================== */
/*                            Global Variables                                */
/* ========================================================================== */

/* Original value of the target register, saved by CbaApp_FaultInject(). */
static uint32_t gCbaFiSavedVal = 0U;

/* ========================================================================== */
/*                          Function Definitions                              */
/* ========================================================================== */

IpFma_Status CbaApp_FaultInject(void)
{
    volatile uint32_t *reg = (volatile uint32_t *)CBA_FI_REG_ADDR;
    IpFma_Status       status = IPFMA_OK;
    uint32_t           injected;

    gCbaFiSavedVal = CSL_REG32_RD(reg);
    injected       = gCbaFiSavedVal ^ CBA_FI_FLIP_BIT;
    CSL_REG32_WR(reg, injected);

    /* Verify the disturb actually took effect. If the target proved read-only
     * or write-protected the value would not change, so the periodic readback
     * would never see a mismatch and the diagnostic test would silently pass
     * without exercising detection. Surface that as a read/write error. */
    if (CSL_REG32_RD(reg) != injected)
    {
        status = IPFMA_E_IO;
    }

    return status;
}

IpFma_Status CbaApp_FaultRestore(void)
{
    volatile uint32_t *reg = (volatile uint32_t *)CBA_FI_REG_ADDR;
    IpFma_Status       status = IPFMA_OK;

    CSL_REG32_WR(reg, gCbaFiSavedVal);

    /* Verify the restore took effect, mirroring CbaApp_FaultInject(). If the
     * write-back silently failed the register would be left in the disturbed
     * state; surface that as a read/write error. */
    if (CSL_REG32_RD(reg) != gCbaFiSavedVal)
    {
        status = IPFMA_E_IO;
    }

    return status;
}
