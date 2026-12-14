/*
 * Copyright (c) 2011-2026, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 *  \ingroup DRV_IPC_MODULE
 *  \defgroup DRV_IPC_RSCTBLE_MODULE IPC Driver Resource Table configuration
 *            This is documentation for Resource Table configuratin for
 *            remote core as A72 running Linux.
 *
 *  @{
 */

/*
 *  \file ipc_rsctypes.h
 *
 *  \brief Include common definitions for sizes and type of resources
 *  used by the the resource table in each base image, which is
 *  read from remoteproc on host side.
 *
 */

#ifndef IPC_RSCTYPES_H_
#define IPC_RSCTYPES_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <ti/drv/ipc/include/ipc_types.h>

/* Virtio Ids: keep in sync with the linux "include/linux/virtio_ids.h" */
/** \brief Virtio type console used for Linux remoteproc */
#define VIRTIO_ID_CONSOLE       3

/** \brief Virtio type as Remote Proc Messaging */
#define VIRTIO_ID_RPMSG         7

/* Indices of rpmsg virtio features we support */
/** \brief RP supports name service notifications */
#define VIRTIO_RPMSG_F_NS       0
/** \brief Support symmetric vring */
#define VIRTIO_RING_F_SYMMETRIC 30

/**
 *  \anchor Ipc_RpMboxMessages
 *  \name IPC RP Mailbox Messages
 *
 *  List of various IPC RP messages sent by remote proc kernel driver
 *
 *  @{
 */
#define IPC_RP_MBOX_READY                     ((uint32_t)0xFFFFFF00U)
#define IPC_RP_MBOX_PENDING_MSG               ((uint32_t)0xFFFFFF01U)
#define IPC_RP_MBOX_CRASH                     ((uint32_t)0xFFFFFF02U)
#define IPC_RP_MBOX_ECHO_REQUEST              ((uint32_t)0xFFFFFF03U)
#define IPC_RP_MBOX_ECHO_REPLY                ((uint32_t)0xFFFFFF04U)
#define IPC_RP_MBOX_ABORT_REQUEST             ((uint32_t)0xFFFFFF05U)
#define IPC_RP_MBOX_SUSPEND_AUTO              ((uint32_t)0xFFFFFF10U)
#define IPC_RP_MBOX_SUSPEND_SYSTEM            ((uint32_t)0xFFFFFF11U)
#define IPC_RP_MBOX_SUSPEND_ACK               ((uint32_t)0xFFFFFF12U)
#define IPC_RP_MBOX_SUSPEND_CANCEL            ((uint32_t)0xFFFFFF13U)
#define IPC_RP_MBOX_SHUTDOWN                  ((uint32_t)0xFFFFFF14U)
#define IPC_RP_MBOX_SHUTDOWN_ACK              ((uint32_t)0xFFFFFF15U)
#define IPC_RP_MBOX_END_MSG                   ((uint32_t)0xFFFFFF16U)
/* @} */

/* Resource info: Must match include/linux/remoteproc.h: */
/** \brief carvout type */
#define TYPE_CARVEOUT    0U
/** \brief Devmem type */
#define TYPE_DEVMEM      1U
/** \brief trace type */
#define TYPE_TRACE       2U
/** \brief VDEV type */
#define TYPE_VDEV        3U

/* Linux kernel defines this as (-1), below define avoids compile warnings */
/** \brief Macro to specify memory needs to be dynamically allocated */
#define FW_RSC_ADDR_ANY (~0)

/** \brief Number of entries */
#define NUM_ENTRIES      3

/** \brief Name Length */
#define NAME_LEN         32

/** \brief TI CUSTOM FW type */
#define IPC_TI_FW_FEATS        (0xFE)

#define IPC_TI_RSC_MAGIC		((uint32_t)'t' << 24 |  (uint32_t)'i' << 16 |  \
				            (uint32_t)'t' << 8  | (uint32_t)'i')

#define TRACE_INTS_VER0        (0 << 16)
#define TRACE_INTS_VER1        (1 << 16)

#define TI_MCU_ALWAYS_ON      (1 << 0)
#define TI_MCU_GS_SUPPORT     (1 << 1)
#define TI_MCU_LPM_SUPPORT    (1 << 2)

/* ========================================================================== */
/*                         Structure Declarations                             */
/* ========================================================================== */

/**
 * \brief IPC Resource Table Header
 */
typedef struct
{
    uint32_t ver;
    /**< Version Number */

    uint32_t num;
    /**< Number of Device */

    uint32_t reserved[2];
    /**< Reserved for future use */
}Ipc_Hdr;

/**
 * \brief Structure used for remoteproc trace
 */
typedef struct
{
    uint32_t  type;
    /**< Type of trace  */

#if defined(BUILD_C7X)
    uint64_t  da;
#else
    uint32_t  da;
#endif
    /**< Device Address  */

    uint32_t  len;
    /**< Length of buffer  */

    uint32_t  reserved;
    /**< Reserved for future use  */

    uint8_t   name[NAME_LEN];
    /**<  Name of the trace */
}Ipc_Trace;


/**
 * \brief TI specific resource table struct to share supported features
 */
typedef struct
{
    uint32_t  type;
    /**< VENDOR specific type */
    uint32_t  len;
    /**< length of the structure */
    uint32_t  magic_num;
    /**< magic number for verification */
    uint32_t  features;
    /**< Supported features */
} Ipc_FWFeats;

/**
 * \brief Resource Table Device VRing Structure
 */
typedef struct
{
    uint32_t  da;
    /**< device address */

    uint32_t  align;
    /**< Alignment of the buffer. */

    uint32_t  num;
    /**< Number of buffers */

    uint32_t  notifyid;
    /**< NotifyId for receive channel */

    uint32_t  reserved;
    /**< Reserved for future use */

}Ipc_VDevVRing;

/**
 *  \brief VDEV structure. Must match with Linux
 */
typedef struct
{
    uint32_t  type;
    /**< type of VDEV */

    uint32_t  id;
    /**< ID of VDEV */

    uint32_t  notifyid;
    /**< NotifiedId  */

    uint32_t  dfeatures;
    /**< Not used */

    uint32_t  gfeatures;
    /**< not used */

    uint32_t  config_len;
    /**< Length of configuration */

    uint8_t   status;
    /**< Status of VDev. It is updated by remote proc during loading */

    uint8_t   num_of_vrings;
    /**< number of vrings */

    uint8_t   reserved[2];
    /**< Reserved for future use */

}Ipc_VDev;

/**
 *  \brief IPC Resource Table used by IPC app
 */
typedef struct
{
    Ipc_Hdr base;
    /**< Header Information */

    uint32_t offset[NUM_ENTRIES];
    /**< offset, Should match 'num' in actual definition */

    Ipc_VDev       rpmsg_vdev;
    /**< RPMessage vDev Entry */

    Ipc_VDevVRing  rpmsg_vring0;
    /**< 1st - VRing  */

    Ipc_VDevVRing  rpmsg_vring1;
    /**< 2nd VRing */

    /* trace entry */
    Ipc_Trace     trace;
    /**< Trace used by remote proc  */

    Ipc_FWFeats features;
    /**< Feature flag entry */
}Ipc_ResourceTable;


#ifdef __cplusplus
}
#endif

#endif /* IPC_RSCTYPES_H_ */

/* @} */
