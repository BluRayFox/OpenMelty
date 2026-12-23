
#pragma once

// Core
#include "Core/Logger.h"
#include "Core/Math.h"
#include "Core/FileSystem.h"
#include "Util/Path.h"
#include "Core/Platform.h"

// Services
#include "Services/Input.h"
#include "Core/Renderer.h"

// Classes
#include "Classes/Signal.h"
#include "Classes/Entity.h"
#include "Classes/Image.h"
// #include "Classes/Player.h" // nah


// Api

namespace Engine {
    
    extern bool Running;
    extern const unsigned short Version;

    void Init();
    void Update();
    void Shutdown();

}