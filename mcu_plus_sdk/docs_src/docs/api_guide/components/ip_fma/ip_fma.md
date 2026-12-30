# IP FMA {#IP_FMA_PAGE}
​
[TOC]
​
# Introduction
​
This user guide provides an overview and usage information for the safety
mechanisms implemented within IP FMA (Field Monitoring Application).
​
The IP FMA safety mechanism documentation covers the following:
​
* Overview of each mechanism
* Preconditions and assumptions
* Build steps and integration details
* Execution flow
* Limitations and notes
* Fault-injection scenarios (when applicable)
​
The source code of IP FMA is located under
`$(MCU_PLUS_SDK_PATH)/source/ip_fma` directory.
​
# List of Examples for Safety Mechanisms
​
The following examples for safety mechanisms are supported and documented
in this guide. Select a mechanism below to navigate to its dedicated user
guide.
​
* \subpage IP_FMA_DRU_REGS_PERIODIC_READBACK_PAGE - DRU – Periodic Software Readback of Static
  Configuration Registers
* \subpage IP_FMA_DRU_TR_OVERFLOW_PAGE - DRU – UTC Active TR event overflow detection check
* \subpage IP_FMA_DRU_BASIC_TESTS_WITH_CRC_CHECK - DRU – Basic Tests with CRC Check
* \subpage IP_FMA_DSS_LOOKUP_TABLE_PAGE - DSS – Software Refresh of Look-Up Table Memories Every Frame
* \subpage IP_FMA_CSIRX_PAGE - CSI RX – Periodic Software Readback of Static
  Configuration Registers
* \subpage IP_FMA_RL_PAGE - Rate Limit – Periodic Software Readback of Static
  Configuration Registers
* \subpage IP_FMA_SA3UL_STATIC_REGS_READBACK_PAGE - SA3UL – Periodic Software Readback of Static
  Configuration Registers
* \subpage IP_FMA_SA3UL_REGS_READBACK_PAGE - SA3UL Software Read-back of Written
  Configuration
* \subpage IP_FMA_CLK_PAGE - CLK – Periodic Software Read-back of Static
  Configuration Registers
* \subpage SDL_DCC_RB_WRITTEN_CONFIG_PAGE - CLK - Software Readback of Written Configuration
  Test
* \subpage IP_FMA_UTC_LEGAL_TR_CHECK_PAGE - UTC Legal TR Check - DRU unsupported/illegal TR detection Test
* \subpage IP_FMA_DSS_RB_WRITTEN_CONFIG_PAGE - DSS - Software Readback of Written Configuration
* \subpage IP_FMA_DDR_RB_WRITTEN_CONFIG_PAGE - DDR - Software Readback of Written Configuration
* \subpage IP_FMA_DSS_UNDERFLOW_LEADING_TO_SYNCLOST_PAGE - DSS – Hardware Underflow leading to SYNCLOST
* \subpage IP_FMA_DDR_PAGE - DDR Periodic Register Readback with parallel
  inline-ECC SEC/DED injection
* \subpage IP_FMA_SMS_PAGE - SMS – TIFS Firmware, Firewall and MMR Readback
  Diagnostics
* \subpage IP_FMA_UDMA_BASIC_FUNCTIONALITY - UDMA – Software test of basic functionality including
  error tests and Information Redundancy Techniques
* \subpage IP_FMA_CBA_PAGE - CBA – Periodic Software Readback of Static Configuration Registers
* \subpage IP_FMA_CBA_FIREWALL_ACCESS_MANAGEMENT_PAGE - CBA –  Software Test of Access Management Using Firewall
* \subpage IP_FMA_CBA_INVALID_TRANSACTION_ERROR_PAGE - CBA – Software Test for Hardware Detection of
  Transactions to Undefined Target
