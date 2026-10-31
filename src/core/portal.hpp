#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

enum class PortalType
{
    Promotion,
    Demotion
};

class Portal
{
private:
    int entryTile;
    int exitTile;

    PortalType type;

    // References into TextureManager's cache — NOT owned here.
    // This is what lets 15 promotion portals share one texture
    // instead of loading 15 separate copies.
    sf::Texture& texture;
    sf::Sprite sprite;

    std::vector<sf::IntRect> frames;

    std::size_t currentFrame;

    float frameDuration;
    float timer;

    bool animating;

    // ------------------------------------------------------------
    // 2 sound variants per type (promotion1-2.mp3 / demotion1-2.mp3).
    // Pointers rather than references so the array can be filled
    // in the constructor body's loop, all still pointing into
    // TextureManager's stable, singleton-owned cache.
    // ------------------------------------------------------------
    std::array<sf::SoundBuffer*, 2> soundBuffers;

    sf::Sound sound;

    // Caps playback at soundMaxDuration regardless of the mp3's
    // actual length — counted up in update() while the sound is
    // playing, force-stopped once it hits the cap.
    float soundTimer;
    static constexpr float soundMaxDuration = 4.f;

    void recenterOrigin();

public:
    Portal(
        int entry,
        int exit,
        PortalType portalType
    );

    int getEntryTile() const;

    int getExitTile() const;

    PortalType getType() const;

    void setPosition(
        sf::Vector2f position
    );

    void activate();

    void update(
        float dt
    );

    bool isAnimating() const;

    void draw(
        sf::RenderWindow& window
    );
};