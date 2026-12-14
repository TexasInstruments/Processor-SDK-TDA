/**
 * @file  csl_rat_asil.c
 *
 * @brief
 *  CSL-FL ASIL-certified function implementation file for the ksbus_rat module.
 *
 *  \par
 *  ============================================================================
 *  @n   (C) Copyright 2026, Texas Instruments, Inc.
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
 *
 */

#include <ti/csl/cslr_rat.h>
#include <ti/csl/csl_rat.h>
#include <ti/csl/csl_types.h>

/*=============================================================================
 *  Internal Functions Declarations
 *===========================================================================*/

static bool isPowerOf2(uint64_t v);
static uint32_t lmo(uint64_t v);
static bool CSL_ratValidateTranslationConfig(const CSL_ratRegs *pRatRegs, uint32_t regionIndex, CSL_RatTranslationCfgInfo *pTranslationCfg );
static bool CSL_ratGetRegionTranslationConfig(const CSL_ratRegs *pRatRegs, uint32_t regionIndex, CSL_RatTranslationCfgInfo *pTranslationCfg);
static bool CSL_ratIsRegionOverlap(const CSL_ratRegs *pRatRegs, uint32_t thisRegionIndex, const CSL_RatTranslationCfgInfo *pTranslationCfg);

/*=============================================================================
 *  Internal Functions
 *===========================================================================*/

static bool isPowerOf2(uint64_t v)
{
    return ((v != 0UL) && ((v & (v - 1UL)) == 0UL))? ((bool)true) : ((bool)false);
}

static uint32_t lmo(uint64_t v)
{
    uint32_t r = 0U;  /* r will be lg(v) */
    uint64_t local_v = v;

    local_v = local_v >> 1UL;
    while (local_v != 0UL)
    {
      r++;
      local_v = local_v >> 1UL;
    }
    return r;
}

static bool CSL_ratGetRegionTranslationConfig(const CSL_ratRegs *pRatRegs, uint32_t regionIndex, CSL_RatTranslationCfgInfo *pTranslationCfg)
{
    bool retVal = (bool)false;

    if( regionIndex < CSL_ratGetMaxRegions(pRatRegs) )
    {
        uint32_t regVal, regVal1;
        /*---------------------------------------------------------------------
         * Read translation configuration parameters from registers into their
         * respective structure elements for this region
         *-------------------------------------------------------------------*/
        pTranslationCfg->sizeInBytes = (uint64_t)1 << CSL_REG32_FEXT( &pRatRegs->REGION[regionIndex].CTRL, RAT_REGION_CTRL_SIZE );
        pTranslationCfg->baseAddress = CSL_REG32_RD( &pRatRegs->REGION[regionIndex].BASE );
        regVal  = CSL_REG32_RD( &pRatRegs->REGION[regionIndex].TRANS_L );
        regVal1 = CSL_REG32_RD( &pRatRegs->REGION[regionIndex].TRANS_U );
        pTranslationCfg->translatedAddress  = (((uint64_t)regVal1 & 0x0000FFFFU) << 32U) | (uint64_t)regVal;
        retVal = (bool)true;
    }
    return retVal;
}

static bool CSL_ratIsRegionOverlap(const CSL_ratRegs *pRatRegs, uint32_t thisRegionIndex, const CSL_RatTranslationCfgInfo *pTranslationCfg)
{
    uint32_t                    regionIndex;
    CSL_RatTranslationCfgInfo   xlatCfg;
    bool                        bGetGetRegionTranslationConfig, retVal = (bool)false;

    for( regionIndex = ((uint32_t)0U); regionIndex < CSL_ratGetMaxRegions(pRatRegs); regionIndex++ )
    {
        if( (regionIndex != thisRegionIndex) && (CSL_ratIsRegionTranslationEnabled( pRatRegs, regionIndex ) == (bool)true) )
        {
            bGetGetRegionTranslationConfig = CSL_ratGetRegionTranslationConfig(pRatRegs, regionIndex, &xlatCfg);
            if( bGetGetRegionTranslationConfig == (bool)true )
            {
                uint64_t r0l, r0h, r1l, r1h;

                r0l = pTranslationCfg->baseAddress;
                r0h = r0l + pTranslationCfg->sizeInBytes;
                r1l = xlatCfg.baseAddress;
                r1h = r1l + xlatCfg.sizeInBytes;
                if( !((r0l >= r1h) || (r1l >= r0h)) )
                {
                    retVal = (bool)true;
                }
            }
        }
    }
    return retVal;
}

static bool CSL_ratValidateTranslationConfig(const CSL_ratRegs *pRatRegs, uint32_t regionIndex, CSL_RatTranslationCfgInfo *pTranslationCfg )
{
    uint64_t    regionSize = pTranslationCfg->sizeInBytes;
    bool        retVal = (bool)true;

    /*-------------------------------------------------------------------------
     * If the region size is not a power-of-2, round-it-up to the next
     * power-of-2 size.
     *-----------------------------------------------------------------------*/
    if( isPowerOf2(regionSize) == (bool)false )
    {
        regionSize = (uint64_t)1 << (lmo(regionSize)+1U);
        pTranslationCfg->sizeInBytes = regionSize;
    }
    /*-------------------------------------------------------------------------
     * The region base address and translated base address must be aligned to
     * the defined region size. So if the region size is defined as 64KB, then
     * the two addresses must be 64KB aligned. The module does not check for
     * this so it is SW's responsibility. Regions that are not aligned will
     * have unpredictable results.
     *
     * Multiple region definitions must not overlap in their covered address
     * space. The module does not check for this so it is SW's responsibility.
     * If they do overlap, then there will be unpredictable results.
     *-----------------------------------------------------------------------*/
    if( (((uint64_t)pTranslationCfg->baseAddress & (regionSize-1UL)) != 0UL)  ||
        ((pTranslationCfg->translatedAddress     & (regionSize-1UL)) != 0UL)  ||
        (CSL_ratIsRegionOverlap(pRatRegs, regionIndex, pTranslationCfg )) )
    {
        retVal = (bool)false;
    }
    return retVal;
}

/*=============================================================================
 *  External CSL-F Functions
 *===========================================================================*/

/**
 * Requirement: REQ_TAG(PDK-6032)  REQ_TAG(PDK-6025)
 * Design: did_csl_core_rat_read
 */
bool CSL_ratIsRegionTranslationEnabled(const CSL_ratRegs *pRatRegs, uint32_t regionIndex)
{
    bool retVal = (bool)false;

    if (pRatRegs != NULL_PTR)
    {
        if( (regionIndex < CSL_ratGetMaxRegions(pRatRegs))  &&
            (CSL_REG32_FEXT(&pRatRegs->REGION[regionIndex].CTRL, RAT_REGION_CTRL_EN) != 0U) )
        {
            retVal = (bool)true;
        }
    }
    return retVal;
}

/**
 * Requirement: REQ_TAG(PDK-6032)  REQ_TAG(PDK-6025)
 * Design: did_csl_core_rat_setup_ctrl
 */
bool CSL_ratConfigRegionTranslation(CSL_ratRegs *pRatRegs, uint32_t regionIndex, CSL_RatTranslationCfgInfo *pTranslationCfg)
{
    bool retVal = (bool)false;

    if ((pRatRegs != NULL_PTR)                         &&
        (regionIndex < CSL_ratGetMaxRegions(pRatRegs)) &&
        (pTranslationCfg != NULL_PTR))
    {
        /*---------------------------------------------------------------------
         * Validate translation configuration parameters
         *-------------------------------------------------------------------*/
        if( CSL_ratValidateTranslationConfig(pRatRegs, regionIndex, pTranslationCfg) == (bool)true )
        {
            /*-----------------------------------------------------------------
             * Write translation configuration parameters into respective
             * registers for this region
             *---------------------------------------------------------------*/
            retVal = CSL_ratDisableRegionTranslation(pRatRegs, regionIndex);
            if (retVal == (bool)true)
            {
                CSL_REG32_WR( &pRatRegs->REGION[regionIndex].CTRL, lmo(pTranslationCfg->sizeInBytes) );
                CSL_REG32_WR( &pRatRegs->REGION[regionIndex].BASE,  pTranslationCfg->baseAddress );
                CSL_REG32_WR( &pRatRegs->REGION[regionIndex].TRANS_L, pTranslationCfg->translatedAddress & 0xFFFFFFFFU );
                CSL_REG32_WR( &pRatRegs->REGION[regionIndex].TRANS_U, (pTranslationCfg->translatedAddress >> 32UL) & 0xFFFFFFFFU );
                /*-----------------------------------------------------------------
                 * Enable the region translation
                 *---------------------------------------------------------------*/
                retVal = CSL_ratEnableRegionTranslation(pRatRegs, regionIndex);
            }
        }
    }
    return retVal;
}

/**
 * Requirement: REQ_TAG(PDK-6032)  REQ_TAG(PDK-6025)
 * Design: did_csl_core_rat_read
 */
uint32_t CSL_ratGetMaxRegions(const CSL_ratRegs *pRatRegs)
{
    uint32_t   rtlRev;
    uint32_t   maxRegions = 0U;

    if (pRatRegs != NULL_PTR)
    {
        rtlRev = CSL_REG32_FEXT( &pRatRegs->PID, RAT_PID_RTL );
        /* Read max regions from CONFIG register only if rtlRev > 1 */
        if( rtlRev > 1U )
        {
            maxRegions = CSL_REG32_FEXT( &pRatRegs->CONFIG, RAT_CONFIG_REGIONS );
        }
        else
        {
            maxRegions = ((uint32_t)16U);
        }
    }
    return maxRegions;
}

/* Nothing past this point */

