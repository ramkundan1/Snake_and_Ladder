#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <array>
#include <string>

// ================================================================
// DICE
//
// Uses two sprite sheets from assets/sprites:
//   diceanimation.png  16 frames in one row, 96x96 each (3D tumble)
//   dice_tilemap.png   6 faces, 3 columns x 2 rows, 96x96 each
//
// A roll plays like this:
//   1. the die tumbles through the 3D frames, hopping and slowing
//   2. it lands on the real face (the value the game uses) with a
//      springy pop, a shockwave ring and a quick flash
//   3. it idles with a gentle float and a soft shadow
//
// If either image is missing, the old plain-shape dice (white box
// with black pips) is drawn instead, so the game never breaks.
//
// Public interface is unchanged, so Game needs no changes.
// ================================================================

class Dice
{
private:
    // ---- fallback shape dice (only used if the images are missing) ----
    sf::RectangleShape shadow;
    sf::RectangleShape box;
    std::array<sf::CircleShape, 7> dots;

    sf::Font font;
    sf::Text label;      // kept for API compatibility; not drawn
    sf::Text valueText;  // "Value: N" caption under the die

    sf::SoundBuffer& rollSoundBuffer;
    sf::Sound rollSound;

    // ---- image dice ----
    sf::Texture& tumbleTexture;
    sf::Texture& faceTexture;
    sf::Sprite tumbleSprite;
    sf::Sprite faceSprite;
    sf::CircleShape floorShadow;
    sf::CircleShape impactRing;
    sf::CircleShape impactFlash;

    bool useImages;

    int tumbleW;
    int tumbleH;
    int faceW;
    int faceH;

    int number;       // the face currently shown / reported
    int finalValue;   // decided at the start of a roll

    bool rolling;

    float rollTimer;
    float rollDuration;

    float changeTimer;     // fallback dice only
    float changeDuration;  // fallback dice only

    float frameClock;      // fractional tumble frame
    float landTimer;       // seconds since landing (large = settled)
    float idleTimer;

    sf::Vector2f boxPosition;

    void applyFace(int value);
    void setCaption(const std::string& text);
    void layoutDots();

public:
    Dice();

    void roll();

    void update(float dt);

    bool isRolling() const;

    int getValue() const;

    void setPosition(sf::Vector2f pos);

    void setLabel(const std::string& text);

    void draw(sf::RenderWindow& window);
};
