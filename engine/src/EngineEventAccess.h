#pragma once

#include "Core/Event.h"

#include <utility>

namespace Engine {

    // Internal engine-only access to EngineEvent dispatch.
    class EngineEventAccess {
    public:
        template<typename... Args>
        static void Fire(EngineEvent<Args...>& Event, Args... Arguments) {
            Event.Fire(std::move(Arguments)...);
        }

        template<typename... Args>
        static void Process(EngineEvent<Args...>& Event) {
            Event.Process();
        }
    };

}
