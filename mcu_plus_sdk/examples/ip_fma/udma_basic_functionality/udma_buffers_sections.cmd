MEMORY
{
    /* UDMA_BUF_DDR_* regions are part of SDRAM
     *
     * Complementary address patterns (0101... and 1010...) in SDRAM,
     * so that a transfer between them toggles every address line.
     */
    UDMA_BUF_DDR_55 (RW) : ORIGIN = 0x95555555, LENGTH = 0x1000
    UDMA_BUF_DDR_AA (RW) : ORIGIN = 0xAAAAAAAA, LENGTH = 0x1000

    /* UDMA_BUF_MSRAM region is part of on-chip SRAM
     * On-chip MCU SRAM, to cover a second memory type besides SDRAM
     */
    UDMA_BUF_MSRAM  (RW) : ORIGIN = 0x79100000, LENGTH = 0x1000
}

SECTIONS
{
    /* Output section .udma_ddr_55 goes to UDMA_BUF_DDR_55 memory region */
    .udma_ddr_55 (NOLOAD) : {} > UDMA_BUF_DDR_55

    /* Output section .udma_ddr_aa goes to UDMA_BUF_DDR_AA memory region */
    .udma_ddr_aa (NOLOAD) : {} > UDMA_BUF_DDR_AA

    /* Output section .udma_sram goes to UDMA_BUF_MSRAM memory region */
    .udma_sram   (NOLOAD) : {} > UDMA_BUF_MSRAM
}