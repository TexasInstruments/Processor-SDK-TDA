ifneq ($(TARGET_PLATFORM),PC)

  include $(PRELUDE)
  TARGET      := ipc_common
  TARGETTYPE  := library
  CSOURCES    := ipc.c

  ifeq ($(TARGET_OS),$(filter $(TARGET_OS), FREERTOS SAFERTOS))
    CSOURCES     += ipc_trace.c ipc_rsctable.c
  endif

  IDIRS+=$(PLATFORM_PATH)/utils/ipc/include

  include $(FINALE)

  ifeq ($(RTOS_SDK),pdk)
    ifeq ($(BUILD_CPU_MCU1_0),yes)
      ifeq ($(TARGET_CPU),R5F)
        ifeq ($(TARGET_OS),$(filter $(TARGET_OS), FREERTOS SAFERTOS))

          _MODULE=mcu1_0
          include $(PRELUDE)
          TARGET      := ipc_common_mcu1_0
          TARGETTYPE  := library
          CSOURCES    := ipc.c ipc_trace.c ipc_rsctable.c

          IDIRS+=$(PLATFORM_PATH)/utils/ipc/include

          DEFS+=BUILD_MCU1_0

          include $(FINALE)

        endif
      endif
    endif
  endif

endif
