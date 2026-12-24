#include "Character.h"
#include "Classes/Image.h"
#include "Core/Math.h"
#include "Core/Renderer.h"
#include "Services/Input.h"

using Key = Engine::Input::Key;
using Vec2 = Engine::Math::Vector2;

Character::Character()
    : Character(0.f, 0.f, 100.f) {}

Character::Character(Vec2 Pos, float Max)
    : Character(Pos.X, Pos.Y, Max) {}

Character::Character(float X, float Y, float Max)
    : Health(Max),
      MaxHealth(Max),
      Position(X, Y),
      Sprite("assets/yoink.jpg") {}

void Character::Update(float dt){
    if (this->Health < 0)
        this->Health = 0;

    if (this->MaxHealth <= 0)
        this->MaxHealth = 0.1;

    if (this->Health > this->MaxHealth)
        this->Health = this->MaxHealth;

    // Add veloc based on move dir
    if (Engine::Input::IsDown(Key::DPadUp) || Engine::Input::IsDown(Key::W) )
        this->Velocity += Vec2(0, -50);

    if (Engine::Input::IsDown(Key::DPadRight) || Engine::Input::IsDown(Key::D) )
        this->Velocity += Vec2(50, 0);

    if (Engine::Input::IsDown(Key::DPadDown) || Engine::Input::IsDown(Key::S) )
        this->Velocity += Vec2(0, 50);

    if (Engine::Input::IsDown(Key::DPadLeft) || Engine::Input::IsDown(Key::A) )
        this->Velocity += Vec2(-50, 0);

    // Apply Veloc
    this->Position += (this->Velocity * dt);

    // Clear veloc
    this->Velocity *= 0;
};

void Character::Render(){
    Engine::Renderer::DrawImage(this->Sprite, 128, 128, this->Position.X, this->Position.Y);
};

