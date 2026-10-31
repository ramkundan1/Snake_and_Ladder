#include "player.hpp"

#include <cmath>
#include <iostream>

Player::Player(
    const std::string& spriteFile,
    int frameWidth,
    int frameHeight,
    float scale,
    float fps
)
    : currentTile(1),
      targetTile(1),
      moveSpeed(220.f),
      boardOffset({0.f, 0.f}),
      walking(false),
      name("PLAYER"),
      nativeFrameHeight(frameHeight)
{
    bool loaded =
        animation.load(
            spriteFile,
            frameWidth,
            frameHeight,
            fps,
            true
        );

    if (!loaded)
    {
        std::cerr
            << "ERROR: Could not load sprite sheet: "
            << spriteFile
            << std::endl;
    }

    animation.setOriginCenter();
    animation.setScale(scale);

    // Freeze on frame 0 — the standing pose — until a move starts.
    animation.reset();
}

void Player::setDisplayHeight(float height)
{
    if (nativeFrameHeight <= 0)
        return;

    float scale =
        height / static_cast<float>(nativeFrameHeight);

    animation.setScale(scale);
}

void Player::setVerticalOriginRatio(float ratio)
{
    animation.setOriginRatio(0.5f, ratio);
}

const sf::Texture& Player::getTexture() const
{
    return animation.getTexture();
}

sf::IntRect Player::getIconRect() const
{
    return animation.getFrameRect(0);
}

void Player::setTile(int tile)
{
    currentTile = tile;
}

int Player::getTile() const
{
    return currentTile;
}

void Player::setTargetTile(int tile)
{
    targetTile = tile;
}

int Player::getTargetTile() const
{
    return targetTile;
}

bool Player::isMoving() const
{
    return currentTile < targetTile;
}

void Player::setPosition(
    sf::Vector2f position
)
{
    position += boardOffset;

    animation.setPosition(position);
}

sf::Vector2f Player::getPosition() const
{
    return animation.getPosition();
}

void Player::setBoardOffset(
    sf::Vector2f offset
)
{
    boardOffset = offset;
}

void Player::moveTowards(
    sf::Vector2f targetPosition,
    float dt
)
{
    targetPosition += boardOffset;

    sf::Vector2f current =
        getPosition();

    sf::Vector2f delta =
        targetPosition - current;

    float distance =
        std::sqrt(
            delta.x * delta.x +
            delta.y * delta.y
        );

    if (distance <= 2.f)
    {
        animation.setPosition(
            targetPosition
        );

        currentTile++;

        walking = false;

        // Back to the standing pose (frame 0) between hops.
        animation.reset();

        return;
    }

    if (!walking)
    {
        walking = true;

        animation.reset();
        animation.play();
    }

    sf::Vector2f direction =
        delta / distance;

    sf::Vector2f movement =
        direction * moveSpeed * dt;

    animation.move(movement);
}

void Player::update(float dt)
{
    if (walking)
    {
        animation.update(dt);
    }
}

void Player::draw(
    sf::RenderWindow& window
)
{
    animation.draw(window);
}

void Player::setName(const std::string& newName)
{
    name = newName;
}

const std::string& Player::getName() const
{
    return name;
}
