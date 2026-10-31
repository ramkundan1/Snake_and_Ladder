#pragma once
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace std;

class FpsDisplay {
  float fpsDisplayTimer = 0.0f;
  int frameCount = 0;
  public:
    void update(float dt, sf::RenderWindow& window) {
      frameCount++;
      fpsDisplayTimer += dt;
      if (fpsDisplayTimer >= 1.0f)
      {
          string title = "!Snake&Ladder - FPS: " + std::to_string(frameCount);
          window.setTitle(title);
          frameCount = 0;
          fpsDisplayTimer = 0.0f;
      }
    }
};
