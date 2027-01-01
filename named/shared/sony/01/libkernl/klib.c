/*
 * klib.s in the executable's .mdebug records. The .c suffix is ours
 * so that the C build passes the original assembly interface to as.
 */
#include "kernel.h"

/* klib.s exports its version as a fixed-width record without a terminator. */
__asm__(".data\n"
        ".globl __ps2_klibinfo__\n"
        ".type __ps2_klibinfo__, @object\n"
        "__ps2_klibinfo__:\n"
        "    .ascii \"PsIIlibkernl2800\"\n");

/*
 * EE kernel calls are assembly entry points. Pass the caller's arguments
 * through unchanged and put the signed selector in v1 ($3). Negative
 * selectors are the interrupt-context calls. Leave the result in v0.
 * KERNEL_CALL is our name for the common sequence. The table begins
 * on a 64-byte boundary after the GIF code ends at 0x2055d4.
 */
__asm__(".text\n"
        ".align 6\n"
        ".set noreorder");

#define KERNEL_CALL(name, number)             \
    __asm__(".globl " #name "\n"             \
            ".ent " #name "\n"               \
            #name ":\n"                      \
            "    addiu $3, $0, " #number "\n" \
            "    syscall\n"                  \
            "    jr $31\n"                   \
            "    nop\n"                      \
            ".end " #name "\n")

/* Reserved entry for a full reset. */
KERNEL_CALL(RFU000_FullReset, 0);

/* Reset the specified EE units. */
KERNEL_CALL(ResetEE, 1);

/* Set the GS video output mode. */
KERNEL_CALL(SetGsCrt, 2);

/* Invoke reserved kernel service 3. */
KERNEL_CALL(RFU003, 3);

/* Exit the current program. */
KERNEL_CALL(_Exit, 4);

/* Invoke reserved kernel service 5. */
KERNEL_CALL(RFU005, 5);

/* Load and start another executable. */
KERNEL_CALL(_LoadExecPS2, 6);

/* Start an executable already in memory. */
KERNEL_CALL(_ExecPS2, 7);

/* Invoke reserved kernel service 8. */
KERNEL_CALL(RFU008, 8);

/* Invoke reserved kernel service 9. */
KERNEL_CALL(RFU009, 9);

/* Install an SBUS interrupt handler. */
KERNEL_CALL(AddSbusIntcHandler, 10);

/* Remove an SBUS interrupt handler. */
KERNEL_CALL(RemoveSbusIntcHandler, 11);

/* Send an interrupt to the IOP. */
KERNEL_CALL(Interrupt2Iop, 12);

/* Set the TLB refill exception handler. */
KERNEL_CALL(SetVTLBRefillHandler, 13);

/* Set a common exception handler. */
KERNEL_CALL(SetVCommonHandler, 14);

/* Set the interrupt exception handler. */
KERNEL_CALL(SetVInterruptHandler, 15);

/* Insert a handler into an INTC interrupt chain. */
KERNEL_CALL(AddIntcHandler, 16);

/* Alternate entry for the same INTC handler registration service. */
KERNEL_CALL(AddIntcHandler2, 16);

/* Unlink an INTC handler. */
KERNEL_CALL(RemoveIntcHandler, 17);

/* Insert a handler into a DMA channel's interrupt chain. */
KERNEL_CALL(AddDmacHandler, 18);

/* Alternate entry for the same DMA handler registration service. */
KERNEL_CALL(AddDmacHandler2, 18);

/* Unlink a DMA interrupt handler. */
KERNEL_CALL(RemoveDmacHandler, 19);

/* Enable an INTC interrupt source. */
KERNEL_CALL(_EnableIntc, 20);

/* Disable an INTC interrupt source. */
KERNEL_CALL(_DisableIntc, 21);

/* Enable interrupts for a DMA channel. */
KERNEL_CALL(_EnableDmac, 22);

/* Disable interrupts for a DMA channel. */
KERNEL_CALL(_DisableDmac, 23);

/* Schedule an alarm callback. */
KERNEL_CALL(SetAlarm, 252);

/* Cancel a scheduled alarm. */
KERNEL_CALL(ReleaseAlarm, 253);

/* Enable an INTC source from an interrupt handler. */
KERNEL_CALL(_iEnableIntc, -26);

/* Disable an INTC source from an interrupt handler. */
KERNEL_CALL(_iDisableIntc, -27);

/* Enable a DMA channel interrupt from a handler. */
KERNEL_CALL(_iEnableDmac, -28);

/* Disable a DMA channel interrupt from a handler. */
KERNEL_CALL(_iDisableDmac, -29);

/* Schedule an alarm from an interrupt handler. */
KERNEL_CALL(iSetAlarm, -254);

/* Cancel an alarm from an interrupt handler. */
KERNEL_CALL(iReleaseAlarm, -255);

/* Create a thread from its initial parameters. */
KERNEL_CALL(CreateThread, 32);

/* Delete a dormant thread. */
KERNEL_CALL(DeleteThread, 33);

/* Start a thread with its entry argument. */
KERNEL_CALL(StartThread, 34);

/* End the calling thread. */
KERNEL_CALL(ExitThread, 35);

/* End and delete the calling thread. */
KERNEL_CALL(ExitDeleteThread, 36);

/* Force another thread to stop. */
KERNEL_CALL(TerminateThread, 37);

/* Terminate a thread from an interrupt handler. */
KERNEL_CALL(iTerminateThread, -38);

/* Disable thread dispatch. */
KERNEL_CALL(DisableDispatchThread, 39);

/* Re-enable thread dispatch. */
KERNEL_CALL(EnableDispatchThread, 40);

/* Change a thread's scheduling priority. */
KERNEL_CALL(ChangeThreadPriority, 41);

/* Change a thread's priority from an interrupt handler. */
KERNEL_CALL(iChangeThreadPriority, -42);

/* Rotate the ready queue at a given priority. */
KERNEL_CALL(RotateThreadReadyQueue, 43);

/* Rotate the ready queue from an interrupt handler. */
KERNEL_CALL(_iRotateThreadReadyQueue, -44);

/* Break a thread out of its wait. */
KERNEL_CALL(ReleaseWaitThread, 45);

/* Release a waiting thread from an interrupt handler. */
KERNEL_CALL(iReleaseWaitThread, -46);

/* Return the calling thread's ID. */
KERNEL_CALL(GetThreadId, 47);

/* Read a thread's current status. */
KERNEL_CALL(ReferThreadStatus, 48);

/* Read thread status from an interrupt handler. */
KERNEL_CALL(iReferThreadStatus, -49);

/* Wait for a wakeup request. */
KERNEL_CALL(SleepThread, 50);

/* Send a wakeup request to a thread. */
KERNEL_CALL(WakeupThread, 51);

/* Request a wakeup from an interrupt handler. */
KERNEL_CALL(_iWakeupThread, -52);

/* Clear a thread's pending wakeup requests. */
KERNEL_CALL(CancelWakeupThread, 53);

/* Clear pending wakeups from an interrupt handler. */
KERNEL_CALL(iCancelWakeupThread, -54);

/* Suspend a thread. */
KERNEL_CALL(SuspendThread, 55);

/* Suspend a thread from an interrupt handler. */
KERNEL_CALL(_iSuspendThread, -56);

/* Resume a suspended thread. */
KERNEL_CALL(ResumeThread, 57);

/* Resume a thread from an interrupt handler. */
KERNEL_CALL(iResumeThread, -58);

/* Wait for a thread to finish. */
KERNEL_CALL(JoinThread, 59);

/* Invoke reserved kernel service 60. */
KERNEL_CALL(RFU060, 60);

/* Invoke reserved kernel service 61. */
KERNEL_CALL(RFU061, 61);

/* Return the end address of the heap. */
KERNEL_CALL(EndOfHeap, 62);

/* Invoke reserved kernel service 63. */
KERNEL_CALL(RFU063, 63);

/* Create a semaphore with the specified counts and attributes. */
KERNEL_CALL(CreateSema, 64);

/* Delete a semaphore. */
KERNEL_CALL(DeleteSema, 65);

/* Release one semaphore unit. */
KERNEL_CALL(SignalSema, 66);

/* Signal a semaphore from an interrupt handler. */
KERNEL_CALL(iSignalSema, -67);

/* Wait to acquire a semaphore unit. */
KERNEL_CALL(WaitSema, 68);

/* Try to acquire a semaphore unit without waiting. */
KERNEL_CALL(PollSema, 69);

/* Poll a semaphore from an interrupt handler. */
KERNEL_CALL(iPollSema, -70);

/* Read the current state of a semaphore. */
KERNEL_CALL(ReferSemaStatus, 71);

/* Read semaphore status from an interrupt handler. */
KERNEL_CALL(iReferSemaStatus, -72);

/* Invoke reserved kernel service 73. */
KERNEL_CALL(RFU073, 73);

/* Write the system's OSD configuration. */
KERNEL_CALL(SetOsdConfigParam, 74);

/* Read the system's OSD configuration. */
KERNEL_CALL(GetOsdConfigParam, 75);

/* Read the GS horizontal timing parameters. */
KERNEL_CALL(GetGsHParam, 76);

/* Read the GS vertical timing parameters. */
KERNEL_CALL(GetGsVParam, 77);

/* Set the GS horizontal timing parameters. */
KERNEL_CALL(SetGsHParam, 78);

/* Set the GS vertical timing parameters. */
KERNEL_CALL(SetGsVParam, 79);

/* Reserved entry for creating an event flag. */
KERNEL_CALL(RFU080_CreateEventFlag, 80);

/* Reserved entry for deleting an event flag. */
KERNEL_CALL(RFU081_DeleteEventFlag, 81);

/* Reserved entry for setting event bits. */
KERNEL_CALL(RFU082_SetEventFlag, 82);

/* Reserved entry for setting event bits in a handler. */
KERNEL_CALL(RFU083_iSetEventFlag, -83);

/* Reserved entry for clearing event bits. */
KERNEL_CALL(RFU084_ClearEventFlag, 84);

/* Reserved entry for clearing event bits in a handler. */
KERNEL_CALL(RFU085_iClearEventFlag, -85);

/* Reserved entry for waiting on event bits. */
KERNEL_CALL(RFU086_WaitEvnetFlag, 86);

/* Reserved entry for polling event bits. */
KERNEL_CALL(RFU087_PollEvnetFlag, 87);

/* Reserved entry for polling event bits in a handler. */
KERNEL_CALL(RFU088_iPollEvnetFlag, -88);

/* Reserved entry for reading event flag status. */
KERNEL_CALL(RFU089_ReferEventFlagStatus, 89);

/* Reserved entry for reading flag status in a handler. */
KERNEL_CALL(RFU090_iReferEventFlagStatus, -90);

/* Invoke reserved kernel service 91. */
KERNEL_CALL(RFU091, 91);

/* Enable an individual INTC handler. */
KERNEL_CALL(EnableIntcHandler, 92);

/* Enable an INTC handler from interrupt context. */
KERNEL_CALL(iEnableIntcHandler, -92);

/* Disable an individual INTC handler. */
KERNEL_CALL(DisableIntcHandler, 93);

/* Disable an INTC handler from interrupt context. */
KERNEL_CALL(iDisableIntcHandler, -93);

/* Enable an individual DMA interrupt handler. */
KERNEL_CALL(EnableDmacHandler, 94);

/* Enable a DMA handler from interrupt context. */
KERNEL_CALL(iEnableDmacHandler, -94);

/* Disable an individual DMA interrupt handler. */
KERNEL_CALL(DisableDmacHandler, 95);

/* Disable a DMA handler from interrupt context. */
KERNEL_CALL(iDisableDmacHandler, -95);

/* Invoke the kernel's KSEG0 service. */
KERNEL_CALL(KSeg0, 96);

/* Enable the requested cache. */
KERNEL_CALL(EnableCache, 97);

/* Disable the requested cache. */
KERNEL_CALL(DisableCache, 98);

/* Read a system control coprocessor register. */
KERNEL_CALL(GetCop0, 99);

/* Perform the requested cache maintenance operation. */
KERNEL_CALL(FlushCache, 100);

/* Invoke the CPU configuration service. */
KERNEL_CALL(CpuConfig, 102);

/* Read a COP0 register from an interrupt handler. */
KERNEL_CALL(iGetCop0, -103);

/* Perform cache maintenance from an interrupt handler. */
KERNEL_CALL(iFlushCache, -104);

/* Invoke the CPU configuration service from a handler. */
KERNEL_CALL(iCpuConfig, -106);

/* Stop SIF DMA transfers. */
KERNEL_CALL(sceSifStopDma, 107);

/* Install a CPU timer handler. */
KERNEL_CALL(SetCPUTimerHandler, 108);

/* Set the CPU timer. */
KERNEL_CALL(SetCPUTimer, 109);

/* Write extended OSD configuration data. */
KERNEL_CALL(SetOsdConfigParam2, 110);

/* Read extended OSD configuration data. */
KERNEL_CALL(GetOsdConfigParam2, 111);

/* Read the GS interrupt mask register. */
KERNEL_CALL(GsGetIMR, 112);

/* Read the GS interrupt mask from a handler. */
KERNEL_CALL(iGsGetIMR, -112);

/* Write the GS interrupt mask register. */
KERNEL_CALL(GsPutIMR, 113);

/* Write the GS interrupt mask from a handler. */
KERNEL_CALL(iGsPutIMR, -113);

/* Install the PGIF handler. */
KERNEL_CALL(SetPgifHandler, 114);

/* Set the vertical sync flag. */
KERNEL_CALL(SetVSyncFlag, 115);

/* Invoke reserved kernel service 116. */
KERNEL_CALL(RFU116, 116);

/* Pass a message to the kernel print service. */
KERNEL_CALL(_print, 117);

/* Query a SIF DMA transfer by ID. */
KERNEL_CALL(sceSifDmaStat, 118);

/* Query a SIF DMA transfer from an interrupt handler. */
KERNEL_CALL(isceSifDmaStat, -118);

/* Submit a list of SIF DMA transfers. */
KERNEL_CALL(sceSifSetDma, 119);

/* Submit SIF DMA transfers from an interrupt handler. */
KERNEL_CALL(isceSifSetDma, -119);

__asm__(".set reorder");
