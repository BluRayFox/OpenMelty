/*
    PSP platform implementation.
*/

#include "Core/Platform.h"
#include "Services/Input.h"

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspctrl.h>

#include <array>
#include <cstddef>

PSP_MODULE_INFO("OpenMelty", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

namespace {
    using Engine::Input::Key;

    volatile int ExitRequested = 0;
    SceUID AudioMutex = -1;
    std::array<bool, static_cast<std::size_t>(Key::Count)> KeyStates{};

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

    void SetKeyDown(Key key, bool down) {
        KeyStates[static_cast<std::size_t>(key)] = down;
    }
}

bool Engine::Input::IsDown(Engine::Input::Key key) {
    const auto index = static_cast<std::size_t>(key);
    return index < KeyStates.size() && KeyStates[index];
}

void Engine::Platform::Init() {
    // Initialize the display before starting other platform subsystems or threads.
    pspDebugScreenInit();
    ExitRequested = 0;
    AudioMutex = sceKernelCreateSema("OpenMelty Audio Mutex", 0, 1, 1, nullptr);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    SetupCallbacks();
}

void Engine::Platform::UpdateInput() {
    SceCtrlData pad{};
    sceCtrlPeekBufferPositive(&pad, 1);

    KeyStates.fill(false);

    SetKeyDown(Key::Cross, (pad.Buttons & PSP_CTRL_CROSS) != 0);
    SetKeyDown(Key::Circle, (pad.Buttons & PSP_CTRL_CIRCLE) != 0);
    SetKeyDown(Key::Square, (pad.Buttons & PSP_CTRL_SQUARE) != 0);
    SetKeyDown(Key::Triangle, (pad.Buttons & PSP_CTRL_TRIANGLE) != 0);
    SetKeyDown(Key::L1, (pad.Buttons & PSP_CTRL_LTRIGGER) != 0);
    SetKeyDown(Key::R1, (pad.Buttons & PSP_CTRL_RTRIGGER) != 0);
    SetKeyDown(Key::Start, (pad.Buttons & PSP_CTRL_START) != 0);
    SetKeyDown(Key::Select, (pad.Buttons & PSP_CTRL_SELECT) != 0);
    SetKeyDown(Key::DPadUp, (pad.Buttons & PSP_CTRL_UP) != 0);
    SetKeyDown(Key::DPadDown, (pad.Buttons & PSP_CTRL_DOWN) != 0);
    SetKeyDown(Key::DPadLeft, (pad.Buttons & PSP_CTRL_LEFT) != 0);
    SetKeyDown(Key::DPadRight, (pad.Buttons & PSP_CTRL_RIGHT) != 0);

    // The PSP has no separate L2/R2 buttons; its shoulder triggers map to L1/R1.
}

bool Engine::Platform::ShouldQuit() {
    return ExitRequested != 0;
}

void Engine::Platform::WaitForFrame() {
    sceDisplayWaitVblankStart();
}

void Engine::Platform::LockAudio() {
    if (AudioMutex >= 0) sceKernelWaitSema(AudioMutex, 1, nullptr);
}

void Engine::Platform::UnlockAudio() {
    if (AudioMutex >= 0) sceKernelSignalSema(AudioMutex, 1);
}

void Engine::Platform::Shutdown() {
    if (AudioMutex >= 0) {
        sceKernelDeleteSema(AudioMutex);
        AudioMutex = -1;
    }
    sceKernelExitGame();
}
