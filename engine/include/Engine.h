#pragma once

// Core
#include "Core/Logger.h"
#include "Core/Math.h"
#include "Core/FileSystem.h"
#include "Util/Path.h"
#include "Core/Platform.h"
#include "Core/Renderer.h"

// Services
#include "Services/Input.h"
#include "Services/Audio.h"

// Classes
#include "Classes/Signal.h"
#include "Classes/Entity.h"
#include "Classes/Image.h"

namespace Engine {
    extern bool Running;
    extern const unsigned short Version;

    void Init();
    void Update();
    void Shutdown();
}
