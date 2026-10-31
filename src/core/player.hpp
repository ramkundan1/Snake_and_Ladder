#pragma once

#include <SFML/Graphics.hpp>

#include <string>

#include "../graphics/Animation.hpp"

class Player
{
private:
    int currentTile;
    int targetTile;

    float moveSpeed;

    sf::Vector2f boardOffset;

    Animation animation;

    bool walking;

    std::string name;

    int nativeFrameHeight;

public:
    Player(
        const std::string& spriteFile,
        int frameWidth,
        int frameHeight,
        float scale,
        float fps = 10.f
    );

    // Scales the sprite so its on-screen height equals `height`,
    // regardless of the source sheet's native frame size — this is
    // what keeps all 4 differently-sized character sheets the same
    // visible size, and lets that size track the board's tile size.
    void setDisplayHeight(float height);

    // 0.5 (default, set in the constructor) centers the sprite
    // exactly on the frame's geometric middle. If a specific sheet
    // has empty padding above the character, nudge this up (e.g.
    // 0.6-0.65) to pull the character visually toward tile-center.
    void setVerticalOriginRatio(float ratio);

    // For UI use (e.g. a small portrait next to the name/tile in
    // the turn panel) — does not affect the on-board sprite.
    const sf::Texture& getTexture() const;
    sf::IntRect getIconRect() const;

    void setTile(int tile);
    int getTile() const;

    void setTargetTile(int tile);
    int getTargetTile() const;

    bool isMoving() const;

    void setPosition(
        sf::Vector2f position
    );

    sf::Vector2f getPosition() const;

    void setBoardOffset(
        sf::Vector2f offset
    );

    void moveTowards(
        sf::Vector2f targetPosition,
        float dt
    );

    void update(float dt);

    void draw(
        sf::RenderWindow& window
    );

    void setName(const std::string& newName);
    const std::string& getName() const;
};
