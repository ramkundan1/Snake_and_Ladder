#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

class Animation
{
private:
    sf::Texture texture;
    sf::Sprite sprite;

    std::vector<sf::IntRect> frames;

    float frameDuration;
    float timer;

    std::size_t currentFrame;

    bool looping;
    bool finished;

public:
    Animation();

    bool load(
        const std::string& filename,
        int frameWidth,
        int frameHeight,
        float fps = 8.f,
        bool loop = true
    );

    void update(float dt);

    void play();
    void stop();
    void reset();

    bool isFinished() const;

    void setPosition(sf::Vector2f position);
    void move(sf::Vector2f offset);

    void setScale(float scale);
    void setOriginCenter();

    // yRatio: 0 = origin at top of frame, 0.5 = center (default),
    // 1 = bottom. Lets a sprite sheet with empty padding above the
    // character be nudged so it visually centers on a tile.
    void setOriginRatio(float xRatio, float yRatio);

    sf::Vector2f getPosition() const;
    sf::FloatRect getGlobalBounds() const;

    // Icon/UI helpers — lets other code (e.g. the turn panel) draw
    // a small independent copy of frame 0 without touching this
    // Animation's own on-board sprite/position.
    const sf::Texture& getTexture() const;
    sf::IntRect getFrameRect(std::size_t index = 0) const;

    void draw(sf::RenderWindow& window);
};
