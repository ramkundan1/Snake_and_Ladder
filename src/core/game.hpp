#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <memory>
#include <string>
#include <vector>

#include "board.hpp"
#include "player.hpp"
#include "portal.hpp"
#include "../ui/Dice.hpp"

enum class GameState
{
    ContinuePrompt,   // only shown if a saved, unfinished game was found
    SelectCount,      // title screen + "2 or 4 players?"
    EnterNames,
    Playing,
    GameOver
};

// A single falling piece of confetti for the win screen.
struct ConfettiParticle
{
    sf::RectangleShape shape;
    sf::Vector2f velocity;
    float rotationSpeed;
};

class Game
{
private:
    Board board;

    // unique_ptr so growing this vector while entering names never
    // moves an already-constructed Player (which would dangle the
    // sf::Sprite inside its Animation — see player.cpp / Animation).
    std::vector<std::unique_ptr<Player>> players;

    Dice dice;

    std::vector<Portal> portals;

    GameState state;

    int playerCount;
    int currentPlayerIndex;

    bool waitingForMove;
    bool moveStarted;

    Portal* activePortal;

    // ------------------------------------------------------------
    // Gun power-up. Spawns on a random empty, non-portal tile;
    // despawns after GUN_LIFETIME if never picked up. Whoever
    // lands on it fires down its entire ROW — any other player
    // currently sitting in that row drops one tile. Firing is
    // instant (doesn't block turn progression); bulletActive
    // just drives a short cosmetic streak animation afterward.
    // ------------------------------------------------------------
    bool gunActive;
    int gunTile;
    float gunTimer;
    float gunSpawnCooldown;

    bool bulletActive;
    float bulletTimer;
    float bulletDuration;
    int bulletRow;
    float bulletY;
    float bulletXStart;
    float bulletXEnd;

    sf::RectangleShape gunBody;
    sf::RectangleShape gunBarrel;
    sf::CircleShape bulletShape;

    static constexpr float GUN_LIFETIME = 12.f;
    static constexpr float GUN_MIN_COOLDOWN = 4.f;
    static constexpr float GUN_MAX_COOLDOWN = 9.f;

    // ------------------------------------------------------------
    // Deferred screen transitions. A key press generates both a
    // KeyPressed and a TextEntered event; if we switched `state`
    // immediately inside the KeyPressed handler, the still-queued
    // TextEntered for that same keystroke would get delivered to
    // the NEW screen's handler right after. Instead we record the
    // requested transition here and only apply it at the top of
    // the next update() call, once the whole event queue for this
    // frame — still routed to the OLD screen — has drained.
    // ------------------------------------------------------------
    bool hasPendingTransition;
    GameState pendingState;

    // ------------------------------------------------------------
    // Name entry
    // ------------------------------------------------------------
    int nameEntryIndex;
    std::string currentNameInput;
    std::vector<std::string> enteredNames;

    // ------------------------------------------------------------
    // Save / resume — a simple text file written after every turn
    // so a game can be picked back up on the next launch.
    // ------------------------------------------------------------
    int savedPlayerCount;
    int savedCurrentPlayerIndex;
    std::vector<std::string> savedPlayerNames;
    std::vector<int> savedPlayerTiles;

    // ------------------------------------------------------------
    // UI
    // ------------------------------------------------------------
    sf::Font font;

    sf::Text titleText;          // big "!SNAKEANDLADDER" logo
    sf::Text menuText;           // rules/instructions + player-count prompt
    sf::Text continuePromptText; // shown only if a save was found
    sf::Text nameEntryText;
    sf::Text turnPanelText;      // "Turn: <name>" header
    sf::Text winText;
    sf::Text playAgainText;      // "Press R to Play Again" on the win screen

    // ------------------------------------------------------------
    // Centered dice HUD — active player's portrait + name + tile,
    // the dice itself, and a roll prompt, all as one card centered
    // in the right-side panel.
    // ------------------------------------------------------------
    sf::Text activePlayerNameText;
    sf::Text activePlayerTileText;
    sf::Text rollPromptText;
    sf::Sprite activePlayerPortrait;
    float diceGlowPhase;
    sf::Vector2f diceCenter;

    sf::RectangleShape panelBackground;
    sf::RectangleShape panelDivider;
    sf::RectangleShape menuPanelBackground;
    sf::RectangleShape titleUnderline;

    // Full-window backdrop gradient, drawn first behind everything.
    sf::VertexArray backgroundGradient;

    // Decorative portal-swirl flourishes flanking the title —
    // reuses the promotion/demotion textures already cached by
    // Portal via TextureManager, no extra asset needed.
    sf::Sprite menuFlourishLeft;
    sf::Sprite menuFlourishRight;

    // One row per player in the turn panel: a small portrait
    // (panelIcons[i]) plus "<name>  Tile N" (playerRowTexts[i]).
    std::vector<sf::Sprite> panelIcons;
    std::vector<sf::Text> playerRowTexts;

    std::vector<ConfettiParticle> confetti;

    sf::SoundBuffer& winSoundBuffer;
    sf::Sound winSound;
    bool winSoundPlayed;

    sf::Vector2u windowSize;

private:
    Portal* findPortalAtTile(int tile);

    void activatePortal(
        Player& player,
        Portal& portal
    );

    void finishTurn();

    void updateGun(float dt);
    void updateBullet(float dt);
    void fireGun(Player& shooter);
    void trySpawnGun();

    void setupPlayers();

    void updateTurnPanelText();

    void layoutPlayersAndPortals();
    void layoutTurnCard();

    void triggerWin(Player& winner);
    void triggerDemoWin();

    void spawnConfetti();
    void updateConfetti(float dt);

    bool loadSaveFile();
    void saveGameState();
    void clearSaveFile();
    void restoreSavedGame();
    std::string buildSavedSummary() const;

    void handleContinuePromptEvent(const sf::Event& event);
    void handleSelectCountEvent(const sf::Event& event);
    void handleNameEntryEvent(const sf::Event& event);
    void handlePlayingEvent(const sf::Event& event);
    void handleGameOverEvent(const sf::Event& event);

    void resetToTitle();

    void buildBackgroundGradient();

    void drawContinuePrompt(sf::RenderWindow& window);
    void drawSelectCount(sf::RenderWindow& window);
    void drawNameEntry(sf::RenderWindow& window);
    void drawPlaying(sf::RenderWindow& window);
    void drawGameOver(sf::RenderWindow& window);

public:
    Game();

    void resize(
        sf::Vector2u newWindowSize
    );

    void handleEvent(
        const sf::Event& event
    );

    void update(float dt);

    void draw(
        sf::RenderWindow& window
    );
};