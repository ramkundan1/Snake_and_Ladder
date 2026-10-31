#include "portal.hpp"
#include "../graphics/TextureManager.hpp"

#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>

namespace
{
    // Random seed shared by anything in this file that calls
    // std::rand() — separate from Dice's own seed guard so Portal
    // doesn't depend on a Dice roll having happened first.
    void ensureSeeded()
    {
        static bool seeded = false;

        if (!seeded)
        {
            std::srand(
                static_cast<unsigned>(std::time(nullptr))
            );

            seeded = true;
        }
    }
}

Portal::Portal(
    int entry,
    int exit,
    PortalType portalType
)
    : entryTile(entry),
      exitTile(exit),
      type(portalType),

      // ------------------------------------------------------
      // Shared resources — loaded once per unique file, reused
      // by every portal of the same type.
      // ------------------------------------------------------
      texture(
          TextureManager::getInstance().getTexture(
              portalType == PortalType::Promotion
                  ? "assets/sprites/promotion.png"
                  : "assets/sprites/demotion.png"
          )
      ),
      sprite(texture),

      currentFrame(0),
      frameDuration(1.f / 20.f),
      timer(0.f),
      animating(false),

      // ------------------------------------------------------
      // 2 sound variants per type (promotion1-2.mp3 / demotion1-2.mp3),
      // each loaded once (and shared) via TextureManager.
      // ------------------------------------------------------
      soundBuffers{
          &TextureManager::getInstance().getSoundBuffer(
              portalType == PortalType::Promotion
                  ? "assets/sounds/promotion1.mp3"
                  : "assets/sounds/demotion1.mp3"
          ),
          &TextureManager::getInstance().getSoundBuffer(
              portalType == PortalType::Promotion
                  ? "assets/sounds/promotion2.mp3"
                  : "assets/sounds/demotion2.mp3"
          )
      },
      sound(*soundBuffers[0]),
      soundTimer(0.f)
{
    ensureSeeded();

    // ==========================================
    // PORTAL SPRITE SHEET
    //
    // Actual image:
    //
    // 6 columns
    // 8 rows
    //
    // The title/header at the top is NOT part
    // of the animation.
    //
    // Animation begins around Y = 77.
    // ==========================================

    frames.clear();

    // Exact vertical boundaries visible in
    // the sprite sheet.
    const int y[] =
    {
        77,
        239,
        404,
        577,
        756,
        940,
        1125,
        1312,
        1493
    };

    // Exact horizontal boundaries.
    const int x[] =
    {
        0,
        167,
        338,
        508,
        680,
        851,
        1022
    };

    // ==========================================
    // CREATE ALL 48 FRAMES
    // ==========================================

    for (int row = 0; row < 8; ++row)
    {
        for (int column = 0; column < 6; ++column)
        {
            int left = x[column];
            int top = y[row];

            int width =
                x[column + 1] - x[column];

            int height =
                y[row + 1] - y[row];

            frames.emplace_back(
                sf::Vector2i(left, top),
                sf::Vector2i(width, height)
            );
        }
    }

    // ==========================================
    // INITIAL FRAME
    // ==========================================

    if (!frames.empty())
    {
        currentFrame = 0;

        sprite.setTextureRect(
            frames[currentFrame]
        );
    }

    // ==========================================
    // MAKE PORTAL SMALLER
    // ==========================================

    sprite.setScale({
        0.38f,
        0.38f
    });

    // ==========================================
    // CENTER ORIGIN
    //
    // Frame widths/heights vary slightly across the
    // sheet (not a perfectly even grid), so the origin
    // is recalculated every time the frame changes —
    // see recenterOrigin() — instead of only once here.
    // Otherwise the sprite visibly drifts as it animates.
    // ==========================================

    recenterOrigin();
}


// ==============================================
// RECENTER ORIGIN
// ==============================================

void Portal::recenterOrigin()
{
    sf::FloatRect bounds =
        sprite.getLocalBounds();

    sprite.setOrigin({
        bounds.position.x +
            bounds.size.x / 2.f,

        bounds.position.y +
            bounds.size.y / 2.f
    });
}


// ==============================================
// ENTRY TILE
// ==============================================

int Portal::getEntryTile() const
{
    return entryTile;
}


// ==============================================
// EXIT TILE
// ==============================================

int Portal::getExitTile() const
{
    return exitTile;
}


// ==============================================
// PORTAL TYPE
// ==============================================

PortalType Portal::getType() const
{
    return type;
}


// ==============================================
// POSITION
// ==============================================

void Portal::setPosition(
    sf::Vector2f position
)
{
    sprite.setPosition(position);
}


// ==============================================
// ACTIVATE PORTAL
// ==============================================

void Portal::activate()
{
    if (frames.empty())
        return;

    currentFrame = 0;
    timer = 0.f;
    animating = true;

    sprite.setTextureRect(
        frames[currentFrame]
    );

    recenterOrigin();

    // Pick one of the 2 sound variants at random, but never repeat
    // whichever variant was played last time for this portal TYPE
    // — tracked with function-local statics so it's shared across
    // every promotion portal (and separately, every demotion
    // portal) in the game, not just this one instance.
    static int lastPromotionVariant = -1;
    static int lastDemotionVariant = -1;

    int& lastVariant =
        (type == PortalType::Promotion)
            ? lastPromotionVariant
            : lastDemotionVariant;

    int variant;

    do
    {
        variant = std::rand() % 2;
    }
    while (variant == lastVariant);

    lastVariant = variant;

    soundTimer = 0.f;

    sound.stop();
    sound.setBuffer(*soundBuffers[variant]);
    sound.play();
}


// ==============================================
// UPDATE ANIMATION
// ==============================================

void Portal::update(float dt)
{
    // Cap playback at soundMaxDuration even if the mp3 itself runs
    // longer — checked independently of the animation state below,
    // since the sound can legitimately outlast the swirl animation.
    if (sound.getStatus() == sf::Sound::Status::Playing)
    {
        soundTimer += dt;

        if (soundTimer >= soundMaxDuration)
        {
            sound.stop();
        }
    }

    if (!animating || frames.empty())
        return;

    timer += dt;

    while (timer >= frameDuration)
    {
        timer -= frameDuration;

        ++currentFrame;

        // Animation finished — reset to frame 0 (the full, visible
        // portal) instead of freezing on the sheet's near-blank
        // last frame. That freeze was the "portal disappears after
        // being used once" bug.
        if (currentFrame >= frames.size())
        {
            currentFrame = 0;

            sprite.setTextureRect(
                frames[currentFrame]
            );

            recenterOrigin();

            animating = false;

            return;
        }

        sprite.setTextureRect(
            frames[currentFrame]
        );

        recenterOrigin();
    }
}


// ==============================================
// IS ANIMATING
// ==============================================

bool Portal::isAnimating() const
{
    return animating;
}


// ==============================================
// DRAW
// ==============================================

void Portal::draw(
    sf::RenderWindow& window
)
{
    window.draw(sprite);
}