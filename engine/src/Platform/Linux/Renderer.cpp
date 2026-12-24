/*
    Linux renderer implementation.
    Uses SDL2 for the window/context and OpenGL 2.1 fixed-function rendering.
*/

#include "Core/Renderer.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

#include <unordered_map>

namespace {
    SDL_Window* Window = nullptr;
    SDL_GLContext Context = nullptr;

    struct CachedTexture {
        const std::uint8_t* SourcePixels = nullptr;
        std::uint32_t Width = 0;
        std::uint32_t Height = 0;
        GLuint Texture = 0;
    };

    std::unordered_map<const Engine::Image*, CachedTexture> Textures;

    void SetColor(const Engine::Renderer::Color& color) {
        glColor4ub(color.R, color.G, color.B, color.A);
    }

    GLuint GetTexture(const Engine::Image& image) {
        auto& cached = Textures[&image];
        if (cached.Texture != 0 &&
            cached.SourcePixels == image.GetPixels() &&
            cached.Width == image.GetWidth() &&
            cached.Height == image.GetHeight()) {
            return cached.Texture;
        }

        if (cached.Texture != 0) glDeleteTextures(1, &cached.Texture);
        cached = {};
        cached.SourcePixels = image.GetPixels();
        cached.Width = image.GetWidth();
        cached.Height = image.GetHeight();

        glGenTextures(1, &cached.Texture);
        glBindTexture(GL_TEXTURE_2D, cached.Texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     static_cast<GLsizei>(image.GetWidth()),
                     static_cast<GLsizei>(image.GetHeight()),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, image.GetPixels());
        return cached.Texture;
    }

    void DrawRectangleCommand(const Engine::Renderer::Detail::DrawCommand& command) {
        glDisable(GL_TEXTURE_2D);
        SetColor(command.Tint);

        const float left = command.X - command.WorldOffset.X;
        const float top = command.Y - command.WorldOffset.Y;
        const float centerX = left + command.Width * 0.5f;
        const float centerY = top + command.Height * 0.5f;

        glPushMatrix();
        glTranslatef(centerX, centerY, 0.0f);
        glRotatef(command.Rotation * (180.0f / Engine::Math::Pi), 0.0f, 0.0f, 1.0f);
        glBegin(GL_QUADS);
            glVertex2f(-command.Width * 0.5f, -command.Height * 0.5f);
            glVertex2f( command.Width * 0.5f, -command.Height * 0.5f);
            glVertex2f( command.Width * 0.5f,  command.Height * 0.5f);
            glVertex2f(-command.Width * 0.5f,  command.Height * 0.5f);
        glEnd();
        glPopMatrix();
    }

    void DrawImageCommand(const Engine::Renderer::Detail::DrawCommand& command) {
        const Engine::Image& image = *command.ImageData;
        if (!image.IsLoaded()) return;
        glBindTexture(GL_TEXTURE_2D, GetTexture(image));

        const GLint filter = image.Filter == Engine::ImageFilter::Nearest
            ? GL_NEAREST
            : GL_LINEAR;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

        glEnable(GL_TEXTURE_2D);
        SetColor(command.Tint);

        const float left = command.X - command.WorldOffset.X;
        const float top = command.Y - command.WorldOffset.Y;
        const float centerX = left + command.Width * 0.5f;
        const float centerY = top + command.Height * 0.5f;

        glPushMatrix();
        glTranslatef(centerX, centerY, 0.0f);
        glRotatef(command.Rotation * (180.0f / Engine::Math::Pi), 0.0f, 0.0f, 1.0f);
        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f); glVertex2f(-command.Width * 0.5f, -command.Height * 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex2f( command.Width * 0.5f, -command.Height * 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex2f( command.Width * 0.5f,  command.Height * 0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex2f(-command.Width * 0.5f,  command.Height * 0.5f);
        glEnd();
        glPopMatrix();
    }

    void ReleaseTexture(const Engine::Image& image) {
        const auto found = Textures.find(&image);
        if (found == Textures.end()) return;
        if (found->second.Texture != 0)
            glDeleteTextures(1, &found->second.Texture);
        Textures.erase(found);
    }
}

bool Engine::Renderer::Init() {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    Window = SDL_CreateWindow(
        "OpenMelty", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        960, 544, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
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
    if (!Context) return;

    int width = 0, height = 0;
    SDL_GL_GetDrawableSize(Window, &width, &height);
    glViewport(0, 0, width, height);

    const Color clear = Detail::GetClearColor();
    glClearColor(clear.R / 255.0f, clear.G / 255.0f,
                 clear.B / 255.0f, clear.A / 255.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Engine::Renderer::Render() {
    if (!Context) return;

    const Detail::DrawCommand* commands = Detail::GetCommands();
    const std::uint32_t count = Detail::GetCommandCount();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (std::uint32_t i = 0; i < count; ++i) {
        if (commands[i].Type == Detail::CommandType::Image)
            DrawImageCommand(commands[i]);
        else
            DrawRectangleCommand(commands[i]);
    }

    glDisable(GL_TEXTURE_2D);
    Detail::ClearCommands();
}

void Engine::Renderer::ReleaseImage(const Image& image) {
    if (Context) ReleaseTexture(image);
    else Textures.erase(&image);
}

void Engine::Renderer::FinishFrame() {
    if (Context) glFlush();
}

void Engine::Renderer::PresentFrame() {
    if (Context) SDL_GL_SwapWindow(Window);
}

void Engine::Renderer::Shutdown() {
    if (Context) {
        for (auto& entry : Textures)
            if (entry.second.Texture != 0)
                glDeleteTextures(1, &entry.second.Texture);
        Textures.clear();

        SDL_GL_DeleteContext(Context);
        Context = nullptr;
    }

    if (Window) {
        SDL_DestroyWindow(Window);
        Window = nullptr;
    }
    Detail::ClearCommands();
}
