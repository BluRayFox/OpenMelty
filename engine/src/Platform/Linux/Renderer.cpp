/*
    Linux renderer implementation.
    Uses SDL2 for the window/context and the OpenGL 2.1 fixed pipeline.
*/

#include "Core/Renderer.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

namespace {
    SDL_Window* Window = nullptr;
    SDL_GLContext Context = nullptr;
}

bool Engine::Renderer::Init() {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    Window = SDL_CreateWindow(
        "OpenMelty",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        960,
        544,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );

    if (!Window) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        return false;
    }

    Context = SDL_GL_CreateContext(Window);
    if (!Context) {
        SDL_Log("OpenGL context creation failed: %s", SDL_GetError());
        SDL_DestroyWindow(Window);
        Window = nullptr;
        return false;
    }

    SDL_GL_SetSwapInterval(0);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, 480.0, 272.0, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    return true;
}

void Engine::Renderer::BeginFrame() {
    if (!Context) {
        return;
    }

    int width = 0;
    int height = 0;
    SDL_GL_GetDrawableSize(Window, &width, &height);
    glViewport(0, 0, width, height);

    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Engine::Renderer::Render() {
    if (!Context) {
        return;
    }

    // Temporary renderer smoke test: one interpolated RGB triangle.
    glBegin(GL_TRIANGLES);
        glColor3f(1.0f, 0.25f, 0.25f);
        glVertex2f(240.0f, 64.0f);

        glColor3f(0.25f, 1.0f, 0.35f);
        glVertex2f(112.0f, 224.0f);

        glColor3f(0.25f, 0.45f, 1.0f);
        glVertex2f(368.0f, 224.0f);
    glEnd();
}

void Engine::Renderer::FinishFrame() {
    if (Context) {
        glFlush();
    }
}

void Engine::Renderer::PresentFrame() {
    if (Context) {
        SDL_GL_SwapWindow(Window);
    }
}

void Engine::Renderer::Shutdown() {
    if (Context) {
        SDL_GL_DeleteContext(Context);
        Context = nullptr;
    }

    if (Window) {
        SDL_DestroyWindow(Window);
        Window = nullptr;
    }
}
