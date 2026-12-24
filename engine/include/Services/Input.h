/*
    Input service.

    Key represents a physical keyboard key or controller button. Platform
    backends translate their native inputs to this common set.
*/

#pragma once

#include <cstddef>

namespace Engine::Input {
    enum class Key : std::size_t {
        // Keyboard letters.
        A, B, C, D, E, F, G, H, I, J,
        K, L, M, N, O, P, Q, R, S, T,
        U, V, W, X, Y, Z,

        // Keyboard number row.
        Num0, Num1, Num2, Num3, Num4,
        Num5, Num6, Num7, Num8, Num9,

        // Keyboard controls.
        Space,
        Enter,
        Escape,
        Tab,
        Backspace,
        LeftShift,
        RightShift,
        LeftControl,
        RightControl,
        LeftAlt,
        RightAlt,
        Up,
        Down,
        Left,
        Right,
        F1, F2, F3, F4, F5, F6,
        F7, F8, F9, F10, F11, F12,

        // Controller / PSP buttons.
        Cross,
        Circle,
        Square,
        Triangle,
        L1,
        R1,
        L2,
        R2,
        Start,
        Select,
        DPadUp,
        DPadDown,
        DPadLeft,
        DPadRight,

        Count
    };

    // Returns true while the key or button is held.
    bool IsDown(Key key);
}
