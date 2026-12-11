/*
Entity Class

*/

#pragma once

class Entity {
protected:
    double Health;
    double MaxHealth;

public: 
    Entity();
    virtual ~Entity();

    double GetHealth();


};

