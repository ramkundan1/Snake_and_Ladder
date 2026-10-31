#include "Dice.hpp"
#include "../graphics/TextureManager.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>

namespace
{
    constexpr int   TUMBLE_FRAMES = 16;   // frames in diceanimation.png
    constexpr float PI            = 3.14159265f;

    // On-screen size (pixels) of the tumbling die and of the flat face.
    // The flat face fills its whole 96px cell, so it is drawn a bit
    // smaller to match the visual size of the tumbling die.
    constexpr float TUMBLE_DISPLAY = 100.f;
    constexpr float FACE_DISPLAY   = 84.f;

    float clamp01(float v)
    {
        return std::max(0.f, std::min(1.f, v));
    }

    std::uint8_t alpha(float v)
    {
        return static_cast<std::uint8_t>(255.f * clamp01(v));
    }

    // Standard 7-slot pip grid: 0=TL, 1=TR, 2=ML, 3=MC, 4=MR, 5=BL, 6=BR.
    // (Only used by the fallback shape dice.)
    std::array<bool, 7> pipPattern(int value)
    {
        std::array<bool, 7> p{
            false, false, false, false, false, false, false
        };

        switch (value)
        {
            case 1: p[3] = true; break;
            case 2: p[0] = p[6] = true; break;
            case 3: p[0] = p[3] = p[6] = true; break;
            case 4: p[0] = p[1] = p[5] = p[6] = true; break;
            case 5: p[0] = p[1] = p[3] = p[5] = p[6] = true; break;
            case 6: p[0] = p[1] = p[2] = p[4] = p[5] = p[6] = true; break;
            default: p[3] = true; break;
        }

        return p;
    }
}


Dice::Dice()
    : shadow(),
      box(),
      dots{
          sf::CircleShape(6.5f),
          sf::CircleShape(6.5f),
          sf::CircleShape(6.5f),
          sf::CircleShape(6.5f),
          sf::CircleShape(6.5f),
          sf::CircleShape(6.5f),
          sf::CircleShape(6.5f)
      },
      font(),
      label(font),
      valueText(font),
      rollSoundBuffer(
          TextureManager::getInstance().getSoundBuffer(
              "assets/sounds/dice_roll.mp3"
          )
      ),
      rollSound(rollSoundBuffer),
      tumbleTexture(
          TextureManager::getInstance().getTexture(
              "assets/sprites/diceanimation.png"
          )
      ),
      faceTexture(
          TextureManager::getInstance().getTexture(
              "assets/sprites/dice_tilemap.png"
          )
      ),
      tumbleSprite(tumbleTexture),
      faceSprite(faceTexture),
      floorShadow(36.f, 40),
      impactRing(40.f, 48),
      impactFlash(46.f, 40),
      useImages(false),
      tumbleW(0),
      tumbleH(0),
      faceW(0),
      faceH(0),
      number(1),
      finalValue(1),
      rolling(false),
      rollTimer(0.f),
      rollDuration(1.0f),
      changeTimer(0.f),
      changeDuration(0.07f),
      frameClock(0.f),
      landTimer(99.f),
      idleTimer(0.f),
      boxPosition(0.f, 0.f)
{
    (void)font.openFromFile("assets/font/gamefont.ttf");

    // =========================================
    // FALLBACK SHAPE DICE
    // =========================================

    box.setSize({84.f, 84.f});
    box.setFillColor(sf::Color::White);
    box.setOutlineThickness(2.f);
    box.setOutlineColor(sf::Color(55, 55, 65));

    shadow.setSize({84.f, 84.f});
    shadow.setFillColor(sf::Color(0, 0, 0, 90));

    label.setCharacterSize(20);
    label.setFillColor(sf::Color::White);
    label.setString("DICE");

    // =========================================
    // VALUE CAPTION
    // =========================================

    valueText.setCharacterSize(18);
    valueText.setFillColor(sf::Color(225, 225, 232));
    valueText.setStyle(sf::Text::Style::Italic);

    // =========================================
    // IMAGE DICE
    // =========================================

    tumbleTexture.setSmooth(true);
    faceTexture.setSmooth(true);

    sf::Vector2u ts = tumbleTexture.getSize();
    sf::Vector2u fs = faceTexture.getSize();

    useImages =
        ts.x >= static_cast<unsigned>(TUMBLE_FRAMES) && ts.y > 0 &&
        fs.x >= 3u && fs.y >= 2u;

    if (useImages)
    {
        tumbleW = static_cast<int>(ts.x) / TUMBLE_FRAMES;
        tumbleH = static_cast<int>(ts.y);

        faceW = static_cast<int>(fs.x) / 3;
        faceH = static_cast<int>(fs.y) / 2;

        tumbleSprite.setTextureRect(
            sf::IntRect({0, 0}, {tumbleW, tumbleH})
        );
        tumbleSprite.setOrigin({
            static_cast<float>(tumbleW) / 2.f,
            static_cast<float>(tumbleH) / 2.f
        });

        faceSprite.setOrigin({
            static_cast<float>(faceW) / 2.f,
            static_cast<float>(faceH) / 2.f
        });

        floorShadow.setOrigin({36.f, 36.f});
        floorShadow.setFillColor(sf::Color(0, 0, 0, 90));

        impactRing.setFillColor(sf::Color::Transparent);
        impactRing.setOutlineThickness(4.f);

        impactFlash.setOrigin({46.f, 46.f});
        impactFlash.setFillColor(sf::Color(255, 230, 150, 0));
    }

    layoutDots();
    applyFace(1);


    // =========================================
    // RANDOM SEED
    // =========================================

    static bool seeded = false;

    if (!seeded)
    {
        std::srand(
            static_cast<unsigned>(
                std::time(nullptr)
            )
        );

        seeded = true;
    }
}


// =====================================================
// LAYOUT PIP SLOTS (fallback dice)
// =====================================================

void Dice::layoutDots()
{
    const float offset = 23.f;

    sf::Vector2f positions[7] = {
        {boxPosition.x - offset, boxPosition.y - offset}, // TL
        {boxPosition.x + offset, boxPosition.y - offset}, // TR
        {boxPosition.x - offset, boxPosition.y},          // ML
        {boxPosition.x,          boxPosition.y},          // MC
        {boxPosition.x + offset, boxPosition.y},          // MR
        {boxPosition.x - offset, boxPosition.y + offset}, // BL
        {boxPosition.x + offset, boxPosition.y + offset}  // BR
    };

    for (int i = 0; i < 7; ++i)
    {
        dots[i].setOrigin({6.5f, 6.5f});
        dots[i].setPosition(positions[i]);
        dots[i].setFillColor(sf::Color(35, 35, 40));
    }
}


// =====================================================
// CAPTION ("Value: N" / "Value: ?")
// =====================================================

void Dice::setCaption(const std::string& text)
{
    valueText.setString(text);

    sf::FloatRect bounds =
        valueText.getLocalBounds();

    valueText.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
    });
}


// =====================================================
// APPLY FACE
// =====================================================

void Dice::applyFace(int value)
{
    number = value;

    setCaption("Value: " + std::to_string(number));

    if (useImages)
    {
        int index = value - 1;

        faceSprite.setTextureRect(
            sf::IntRect(
                {(index % 3) * faceW, (index / 3) * faceH},
                {faceW, faceH}
            )
        );
    }
}


// =====================================================
// START ROLL
// =====================================================

void Dice::roll()
{
    if (rolling)
        return;

    rolling = true;

    rollTimer = 0.f;
    changeTimer = 0.f;
    landTimer = 99.f;

    // The real result is decided here, once.
    finalValue = std::rand() % 6 + 1;

    if (useImages)
    {
        frameClock = static_cast<float>(std::rand() % TUMBLE_FRAMES);
        setCaption("Value: ?");
    }
    else
    {
        applyFace(std::rand() % 6 + 1);
    }

    rollSound.stop();
    rollSound.play();
}


// =====================================================
// UPDATE
// =====================================================

void Dice::update(float dt)
{
    idleTimer += dt;

    if (landTimer < 50.f)
    {
        landTimer += dt;
    }

    if (!rolling)
        return;

    rollTimer += dt;

    if (useImages)
    {
        // Tumble fast at first, then slow down as the die settles.
        float p = clamp01(rollTimer / rollDuration);
        float fps = 34.f - 24.f * p * p;

        frameClock += fps * dt;
    }
    else
    {
        changeTimer += dt;

        if (changeTimer >= changeDuration)
        {
            changeTimer = 0.f;
            applyFace(std::rand() % 6 + 1);
        }
    }

    // =========================================
    // FINISH ROLL - this is the value that
    // getValue() reports from here on.
    // =========================================

    if (rollTimer >= rollDuration)
    {
        rolling = false;
        applyFace(finalValue);
        landTimer = 0.f;
    }
}


// =====================================================
// IS ROLLING?
// =====================================================

bool Dice::isRolling() const
{
    return rolling;
}


// =====================================================
// GET VALUE
// =====================================================

int Dice::getValue() const
{
    return number;
}


// =====================================================
// SET POSITION
//
// Preserves the old API: the die's CENTER ends up at
// (pos.x + 50, pos.y + 50), so Game::layoutTurnCard
// doesn't need to change.
// =====================================================

void Dice::setPosition(
    sf::Vector2f pos
)
{
    boxPosition = {pos.x + 50.f, pos.y + 50.f};

    const float half = 42.f;

    box.setPosition({
        boxPosition.x - half,
        boxPosition.y - half
    });

    shadow.setPosition({
        boxPosition.x - half + 4.f,
        boxPosition.y - half + 4.f
    });

    layoutDots();

    valueText.setPosition({
        boxPosition.x,
        boxPosition.y + half + 18.f
    });

    label.setPosition({
        boxPosition.x,
        boxPosition.y - half - 18.f
    });
}


// =====================================================
// SET LABEL (kept for API compatibility, not drawn)
// =====================================================

void Dice::setLabel(
    const std::string& text
)
{
    label.setString(text);
}


// =====================================================
// DRAW
// =====================================================

void Dice::draw(
    sf::RenderWindow& window
)
{
    // ---------------- fallback: plain shapes ----------------
    if (!useImages)
    {
        window.draw(shadow);
        window.draw(box);

        std::array<bool, 7> pattern = pipPattern(number);

        for (int i = 0; i < 7; ++i)
        {
            if (pattern[i])
            {
                window.draw(dots[i]);
            }
        }

        window.draw(valueText);
        return;
    }

    // ---------------- image dice ----------------
    const float cx = boxPosition.x;
    const float cy = boxPosition.y;

    const float progress =
        rolling ? clamp01(rollTimer / rollDuration) : 1.f;

    // Three bounces that die out as the roll ends.
    const float bounce =
        rolling
            ? std::abs(std::sin(progress * PI * 3.f)) * (1.f - progress)
            : 0.f;

    const float hop = bounce * 14.f;

    // Gentle float while the die is resting.
    const float idleBob =
        (!rolling && landTimer > 0.6f)
            ? std::sin(idleTimer * 2.2f) * 1.5f
            : 0.f;

    const float lift = hop + idleBob;

    const float shake =
        rolling
            ? std::sin(rollTimer * 22.f) * 3.f * (1.f - progress)
            : 0.f;

    // ---- soft shadow on the "floor" (shrinks when the die is up) ----
    {
        float h = clamp01(lift / 18.f);
        float s = 1.f - h * 0.35f;

        floorShadow.setScale({s, s * 0.24f});
        floorShadow.setFillColor(
            sf::Color(0, 0, 0, alpha((95.f - h * 45.f) / 255.f))
        );
        floorShadow.setPosition({cx, cy + 42.f});

        window.draw(floorShadow);
    }

    // ---- landing shockwave + flash (behind the die) ----
    if (landTimer < 0.5f)
    {
        float k = landTimer / 0.5f;
        float e = 1.f - (1.f - k) * (1.f - k);
        float r = 34.f + 56.f * e;

        impactRing.setRadius(r);
        impactRing.setOrigin({r, r});
        impactRing.setPosition({cx, cy});
        impactRing.setOutlineThickness(1.f + 4.f * (1.f - k));
        impactRing.setOutlineColor(
            sf::Color(255, 215, 90, alpha(0.8f * (1.f - k)))
        );

        window.draw(impactRing);
    }

    if (landTimer < 0.22f)
    {
        float k = landTimer / 0.22f;

        impactFlash.setFillColor(
            sf::Color(255, 230, 150, alpha(0.45f * (1.f - k)))
        );
        impactFlash.setPosition({cx, cy});

        window.draw(impactFlash);
    }

    // ---- the die itself ----
    if (rolling)
    {
        int frame =
            static_cast<int>(frameClock) % TUMBLE_FRAMES;

        tumbleSprite.setTextureRect(
            sf::IntRect({frame * tumbleW, 0}, {tumbleW, tumbleH})
        );

        float s =
            (TUMBLE_DISPLAY / static_cast<float>(tumbleH))
            * (1.f + lift * 0.004f);

        tumbleSprite.setScale({s, s});

        tumbleSprite.setRotation(
            sf::degrees(
                std::sin(rollTimer * 11.f) * 9.f * (1.f - progress)
            )
        );

        tumbleSprite.setColor(sf::Color::White);
        tumbleSprite.setPosition({cx + shake, cy - lift});

        window.draw(tumbleSprite);
    }
    else
    {
        // Quick cross-fade from the last tumble frame to the real face.
        float fade = clamp01(landTimer / 0.09f);

        if (fade < 1.f)
        {
            float s =
                TUMBLE_DISPLAY / static_cast<float>(tumbleH);

            tumbleSprite.setScale({s, s});
            tumbleSprite.setRotation(sf::degrees(0.f));
            tumbleSprite.setColor(
                sf::Color(255, 255, 255, alpha(1.f - fade))
            );
            tumbleSprite.setPosition({cx, cy - lift});

            window.draw(tumbleSprite);
        }

        // Springy "slam" as the face lands.
        float spring =
            1.f + 0.30f * std::exp(-landTimer * 9.f)
                         * std::cos(landTimer * 24.f);

        float fs =
            (FACE_DISPLAY / static_cast<float>(faceH)) * spring;

        faceSprite.setScale({fs, fs});
        faceSprite.setColor(sf::Color(255, 255, 255, alpha(fade)));
        faceSprite.setPosition({cx, cy - lift});

        window.draw(faceSprite);
    }

    // ---- caption pops when the number is revealed ----
    float cs = 1.f + 0.35f * std::exp(-landTimer * 10.f);

    valueText.setScale({cs, cs});
    window.draw(valueText);
}
