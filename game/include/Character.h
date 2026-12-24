/*

Character.h - Character class def

*/

#pragma once


#include "Classes/Image.h"
#include "Core/Math.h"
class Character {
public:
    Character();
    Character(Engine::Math::Vector2 Pos, float MaxHealth);
    Character(float X, float Y, float MaxHealth);
    

    // ~Character();

    float Health = 100.f;
    float MaxHealth = 100.f;

    Engine::Math::Vector2 Position;
    Engine::Math::Vector2 Velocity;

    Engine::Image Sprite;

    void Update(float dt);
    void Render();

};

