/*

Platform.h implementation for PSP.

*/

#include "Core/Platform.h"

#include <pspkernel.h>
#include <pspdisplay.h>

void Engine::Platform::Init(){
    PSP_MODULE_INFO("OpenMelty", 0, 1, 0);
    PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
};

void Engine::Platform::WaitForFrame(){
    sceDisplayWaitVblankStart();
};