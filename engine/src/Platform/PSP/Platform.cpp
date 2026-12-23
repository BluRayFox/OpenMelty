/*
    PSP platform implementation.
*/

#include "Core/Platform.h"

#include <pspkernel.h>
#include <pspdisplay.h>

PSP_MODULE_INFO("OpenMelty", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

namespace {
    volatile int ExitRequested = 0;

    int ExitCallback(int, int, void*) {
        ExitRequested = 1;
        return 0;
    }

    int CallbackThread(SceSize, void*) {
        SceUID callback = sceKernelCreateCallback(
            "OpenMelty Exit Callback",
            ExitCallback,
            nullptr
        );

        if (callback >= 0) {
            sceKernelRegisterExitCallback(callback);
        }

        // Sleep while remaining able to receive system callbacks.
        sceKernelSleepThreadCB();
        return 0;
    }

    void SetupCallbacks() {
        SceUID thread = sceKernelCreateThread(
            "OpenMelty Callback Thread",
            CallbackThread,
            0x11,
            0x1000,
            PSP_THREAD_ATTR_USER,
            nullptr
        );

        if (thread >= 0) {
            sceKernelStartThread(thread, 0, nullptr);
        }
    }
}

void Engine::Platform::Init() {
    ExitRequested = 0;
    SetupCallbacks();
}

bool Engine::Platform::ShouldQuit() {
    return ExitRequested != 0;
}

void Engine::Platform::WaitForFrame() {
    sceDisplayWaitVblankStart();
}

void Engine::Platform::Shutdown() {
    sceKernelExitGame();
}
