
#pragma once

// Core
#include "Core/Logger.h"
#include "Core/Math.h"

// Services
#include "Services/Input.h"
#include "Core/Renderer.h"

// Classes
#include "Classes/Signal.h"
#include "Classes/Entity.h"
#include "Classes/Player.h"


// Api

namespace Engine {
    
    extern bool Running;
    extern const unsigned short Version;

    void Init();
    void Update();
    void Shutdown();

}