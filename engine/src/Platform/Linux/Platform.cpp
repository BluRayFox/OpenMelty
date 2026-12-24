/*
    Linux platform implementation.
*/

#include "Core/Platform.h"
#include "Services/Input.h"

#include <SDL2/SDL.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <thread>

namespace {
    using Engine::Input::Key;

    bool ExitRequested = false;
    bool SDLReady = false;
    SDL_GameController* Controller = nullptr;

    std::array<bool, static_cast<std::size_t>(Key::Count)> KeyStates{};

    void SetKeyDown(Key key, bool down) {
        KeyStates[static_cast<std::size_t>(key)] = down;
    }

    void OpenController(int deviceIndex) {
        if (Controller || !SDL_IsGameController(deviceIndex)) {
            return;
        }

        Controller = SDL_GameControllerOpen(deviceIndex);
        if (!Controller) {
            SDL_Log("Could not open game controller: %s", SDL_GetError());
        }
    }

    void UpdateKeyboard() {
        int keyCount = 0;
        const Uint8* keys = SDL_GetKeyboardState(&keyCount);

#define MAP_KEY(engineKey, sdlKey) \
        SetKeyDown(Key::engineKey, \
            SDL_SCANCODE_##sdlKey < keyCount && keys[SDL_SCANCODE_##sdlKey] != 0)

        MAP_KEY(A, A); MAP_KEY(B, B); MAP_KEY(C, C); MAP_KEY(D, D);
        MAP_KEY(E, E); MAP_KEY(F, F); MAP_KEY(G, G); MAP_KEY(H, H);
        MAP_KEY(I, I); MAP_KEY(J, J); MAP_KEY(K, K); MAP_KEY(L, L);
        MAP_KEY(M, M); MAP_KEY(N, N); MAP_KEY(O, O); MAP_KEY(P, P);
        MAP_KEY(Q, Q); MAP_KEY(R, R); MAP_KEY(S, S); MAP_KEY(T, T);
        MAP_KEY(U, U); MAP_KEY(V, V); MAP_KEY(W, W); MAP_KEY(X, X);
        MAP_KEY(Y, Y); MAP_KEY(Z, Z);

        MAP_KEY(Num0, 0); MAP_KEY(Num1, 1); MAP_KEY(Num2, 2);
        MAP_KEY(Num3, 3); MAP_KEY(Num4, 4); MAP_KEY(Num5, 5);
        MAP_KEY(Num6, 6); MAP_KEY(Num7, 7); MAP_KEY(Num8, 8);
        MAP_KEY(Num9, 9);

        MAP_KEY(Space, SPACE);
        MAP_KEY(Enter, RETURN);
        MAP_KEY(Escape, ESCAPE);
        MAP_KEY(Tab, TAB);
        MAP_KEY(Backspace, BACKSPACE);
        MAP_KEY(LeftShift, LSHIFT);
        MAP_KEY(RightShift, RSHIFT);
        MAP_KEY(LeftControl, LCTRL);
        MAP_KEY(RightControl, RCTRL);
        MAP_KEY(LeftAlt, LALT);
        MAP_KEY(RightAlt, RALT);
        MAP_KEY(Up, UP);
        MAP_KEY(Down, DOWN);
        MAP_KEY(Left, LEFT);
        MAP_KEY(Right, RIGHT);
        MAP_KEY(F1, F1); MAP_KEY(F2, F2); MAP_KEY(F3, F3);
        MAP_KEY(F4, F4); MAP_KEY(F5, F5); MAP_KEY(F6, F6);
        MAP_KEY(F7, F7); MAP_KEY(F8, F8); MAP_KEY(F9, F9);
        MAP_KEY(F10, F10); MAP_KEY(F11, F11); MAP_KEY(F12, F12);

#undef MAP_KEY
    }

    void UpdateController() {
        if (Controller && !SDL_GameControllerGetAttached(Controller)) {
            SDL_GameControllerClose(Controller);
            Controller = nullptr;
        }

        if (!Controller) {
            return;
        }

        SDL_GameControllerUpdate();

#define MAP_BUTTON(engineKey, sdlButton) \
        SetKeyDown(Key::engineKey, \
            SDL_GameControllerGetButton(Controller, SDL_CONTROLLER_BUTTON_##sdlButton) != 0)

        // SDL's standard south/east/west/north layout maps to Cross/Circle/
        // Square/Triangle respectively.
        MAP_BUTTON(Cross, A);
        MAP_BUTTON(Circle, B);
        MAP_BUTTON(Square, X);
        MAP_BUTTON(Triangle, Y);
        MAP_BUTTON(L1, LEFTSHOULDER);
        MAP_BUTTON(R1, RIGHTSHOULDER);
        MAP_BUTTON(Start, START);
        MAP_BUTTON(Select, BACK);
        MAP_BUTTON(DPadUp, DPAD_UP);
        MAP_BUTTON(DPadDown, DPAD_DOWN);
        MAP_BUTTON(DPadLeft, DPAD_LEFT);
        MAP_BUTTON(DPadRight, DPAD_RIGHT);

#undef MAP_BUTTON

        SetKeyDown(Key::L2,
            SDL_GameControllerGetAxis(Controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000);
        SetKeyDown(Key::R2,
            SDL_GameControllerGetAxis(Controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000);
    }
}

bool Engine::Input::IsDown(Engine::Input::Key key) {
    const auto index = static_cast<std::size_t>(key);
    return index < KeyStates.size() && KeyStates[index];
}

void Engine::Platform::Init() {
    ExitRequested = false;
    SDLReady = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) == 0;

    if (!SDLReady) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        ExitRequested = true;
        return;
    }

    SDL_GameControllerEventState(SDL_ENABLE);

    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        OpenController(i);
        if (Controller) {
            break;
        }
    }
}

void Engine::Platform::UpdateInput() {
    if (!SDLReady) {
        return;
    }

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT ||
            (event.type == SDL_WINDOWEVENT &&
             event.window.event == SDL_WINDOWEVENT_CLOSE) ||
            (event.type == SDL_KEYDOWN &&
             event.key.keysym.scancode == SDL_SCANCODE_ESCAPE)) {
            ExitRequested = true;
        } else if (event.type == SDL_CONTROLLERDEVICEADDED) {
            OpenController(event.cdevice.which);
        } else if (event.type == SDL_CONTROLLERDEVICEREMOVED &&
                   Controller &&
                   SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(Controller)) ==
                       event.cdevice.which) {
            SDL_GameControllerClose(Controller);
            Controller = nullptr;
        }
    }

    KeyStates.fill(false);
    UpdateKeyboard();
    UpdateController();
}

bool Engine::Platform::ShouldQuit() {
    return ExitRequested;
}

void Engine::Platform::WaitForFrame() {
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
}

void Engine::Platform::Shutdown() {
    if (Controller) {
        SDL_GameControllerClose(Controller);
        Controller = nullptr;
    }

    if (SDLReady) {
        SDL_Quit();
        SDLReady = false;
    }
}
