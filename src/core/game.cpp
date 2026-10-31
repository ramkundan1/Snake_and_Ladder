#include "game.hpp"
#include "../graphics/TextureManager.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>


// ============================================================
// CONSTRUCTOR
// ============================================================

Game::Game()
    : board(),

      players(),

      dice(),

      portals(),

      state(GameState::SelectCount),

      playerCount(0),
      currentPlayerIndex(0),

      waitingForMove(false),
      moveStarted(false),

      activePortal(nullptr),

      gunActive(false),
      gunTile(-1),
      gunTimer(0.f),
      gunSpawnCooldown(5.f),

      bulletActive(false),
      bulletTimer(0.f),
      bulletDuration(0.35f),
      bulletRow(0),
      bulletY(0.f),
      bulletXStart(0.f),
      bulletXEnd(0.f),

      gunBody(),
      gunBarrel(),
      bulletShape(),

      hasPendingTransition(false),
      pendingState(GameState::SelectCount),

      nameEntryIndex(0),
      currentNameInput(),
      enteredNames(),

      savedPlayerCount(0),
      savedCurrentPlayerIndex(0),
      savedPlayerNames(),
      savedPlayerTiles(),

      font(),
      titleText(font),
      menuText(font),
      continuePromptText(font),
      nameEntryText(font),
      turnPanelText(font),
      winText(font),
      playAgainText(font),

      activePlayerNameText(font),
      activePlayerTileText(font),
      rollPromptText(font),
      activePlayerPortrait(
          TextureManager::getInstance().getTexture(
              "assets/sprites/char1.png"
          )
      ),
      diceGlowPhase(0.f),
      diceCenter(0.f, 0.f),

      panelBackground(),
      panelDivider(),
      menuPanelBackground(),
      titleUnderline(),

      backgroundGradient(),

      menuFlourishLeft(
          TextureManager::getInstance().getTexture(
              "assets/sprites/promotion.png"
          )
      ),
      menuFlourishRight(
          TextureManager::getInstance().getTexture(
              "assets/sprites/demotion.png"
          )
      ),

      panelIcons(),
      playerRowTexts(),

      confetti(),

      winSoundBuffer(
          TextureManager::getInstance().getSoundBuffer(
              "assets/sounds/win.mp3"
          )
      ),
      winSound(winSoundBuffer),
      winSoundPlayed(false),

      windowSize({1280, 720})
{
    if (!font.openFromFile("assets/font/gamefont.ttf"))
    {
        std::cerr
            << "ERROR: Could not load font: assets/font/gamefont.ttf"
            << std::endl;
    }

    // ========================================================
    // TITLE SCREEN
    // ========================================================

    titleText.setCharacterSize(52);
    titleText.setFillColor(sf::Color(255, 205, 60));
    titleText.setStyle(sf::Text::Style::Bold);
    titleText.setString("!SNAKEANDLADDER\n\n");
    titleText.setOutlineThickness(4.f);
    titleText.setOutlineColor(sf::Color(70, 35, 10));
    titleText.setLetterSpacing(1.15f);

    menuText.setCharacterSize(22);
    menuText.setFillColor(sf::Color::White);
    menuText.setString(
        
        "Land on a Green portal to leap ahead.\n"
        "Land on a Red portal to slide back down.\n\n"
        "Roll the dice with SPACE on your turn.\n\n"
        "Press 2 for 2 Players\n"
        "Press 4 for 4 Players"
    );

    continuePromptText.setCharacterSize(22);
    continuePromptText.setFillColor(sf::Color::White);

    nameEntryText.setCharacterSize(28);
    nameEntryText.setFillColor(sf::Color::White);

    turnPanelText.setCharacterSize(14);
    turnPanelText.setFillColor(sf::Color(160, 160, 175));
    turnPanelText.setStyle(sf::Text::Style::Bold);
    turnPanelText.setString("TURN");

    winText.setCharacterSize(30);
    winText.setFillColor(sf::Color::White);

    playAgainText.setCharacterSize(24);
    playAgainText.setFillColor(sf::Color(255, 205, 60));
    playAgainText.setStyle(sf::Text::Style::Bold);
    playAgainText.setString("Press R to Play Again");


    // ========================================================
    // CENTERED DICE HUD
    // ========================================================

    activePlayerNameText.setCharacterSize(20);
    activePlayerNameText.setFillColor(sf::Color(255, 205, 60));
    activePlayerNameText.setStyle(sf::Text::Style::Bold);

    activePlayerTileText.setCharacterSize(16);
    activePlayerTileText.setFillColor(sf::Color(210, 210, 220));

    rollPromptText.setCharacterSize(15);
    rollPromptText.setFillColor(sf::Color(180, 220, 255));

    // Every character sheet has a different native frame size —
    // the portrait's on-screen size is normalized in
    // layoutPlayersAndPortals() via setScale(), same idea as
    // Player::setDisplayHeight().
    activePlayerPortrait.setTextureRect(
        sf::IntRect({0, 0}, {128, 128})
    );

    panelBackground.setFillColor(sf::Color(20, 20, 35, 200));
    panelBackground.setOutlineThickness(2.f);
    panelBackground.setOutlineColor(sf::Color(255, 205, 60, 120));

    panelDivider.setFillColor(sf::Color(255, 255, 255, 60));


    // ========================================================
    // MENU CARD + DECORATION
    // ========================================================

    menuPanelBackground.setFillColor(sf::Color(15, 15, 30, 210));
    menuPanelBackground.setOutlineThickness(3.f);
    menuPanelBackground.setOutlineColor(sf::Color(255, 205, 60, 170));

    titleUnderline.setFillColor(sf::Color(255, 205, 60));

    // Crop a "mid-bloom" frame out of the portal sheets (same
    // sheet Portal itself uses, already cached by TextureManager)
    // as a decorative flourish flanking the title — no extra
    // asset file needed.
    sf::IntRect flourishRect(
        sf::Vector2i(508, 577),
        sf::Vector2i(172, 179)
    );

    menuFlourishLeft.setTextureRect(flourishRect);
    menuFlourishLeft.setOrigin({86.f, 89.5f});
    menuFlourishLeft.setColor(sf::Color(255, 255, 255, 200));

    menuFlourishRight.setTextureRect(flourishRect);
    menuFlourishRight.setOrigin({86.f, 89.5f});
    menuFlourishRight.setColor(sf::Color(255, 255, 255, 200));


    // ========================================================
    // GUN / BULLET POWER-UP (drawn with plain shapes — no
    // gun/bullet sprite assets needed)
    // ========================================================

    gunBody.setSize({22.f, 10.f});
    gunBody.setFillColor(sf::Color(70, 70, 78));
    gunBody.setOrigin({11.f, 5.f});

    gunBarrel.setSize({12.f, 4.f});
    gunBarrel.setFillColor(sf::Color(40, 40, 46));
    gunBarrel.setOrigin({0.f, 2.f});

    bulletShape.setRadius(5.f);
    bulletShape.setOrigin({5.f, 5.f});
    bulletShape.setFillColor(sf::Color(255, 210, 60));

    // Random 4-9s delay before the first gun of the game spawns.
    gunSpawnCooldown =
        GUN_MIN_COOLDOWN
        + static_cast<float>(std::rand() % 500) / 100.f;


    // ========================================================
    // PROMOTION PORTALS (15)
    //
    // entry < exit — landing here jumps you forward.
    // ========================================================

    portals.emplace_back(2,  20, PortalType::Promotion);
   // portals.emplace_back(5,  30, PortalType::Promotion);
    portals.emplace_back(13, 58, PortalType::Promotion);
   // portals.emplace_back(15, 28, PortalType::Promotion);
    portals.emplace_back(27, 69, PortalType::Promotion);
   // portals.emplace_back(29, 51, PortalType::Promotion);
    portals.emplace_back(33, 55, PortalType::Promotion);
    portals.emplace_back(37, 54, PortalType::Promotion);
    portals.emplace_back(47, 77, PortalType::Promotion);
    portals.emplace_back(50, 64, PortalType::Promotion);
   // portals.emplace_back(56, 66, PortalType::Promotion);
    portals.emplace_back(59, 84, PortalType::Promotion);
    portals.emplace_back(79, 91, PortalType::Promotion);
  //  portals.emplace_back(83, 92, PortalType::Promotion);
    portals.emplace_back(88, 100, PortalType::Promotion);


    // ========================================================
    // DEMOTION PORTALS (20)
    //
    // entry > exit — landing here sends you back.
    // ========================================================

    portals.emplace_back(22, 8,  PortalType::Demotion);
   // portals.emplace_back(24, 4,  PortalType::Demotion);
   // portals.emplace_back(25, 14, PortalType::Demotion);
   // portals.emplace_back(26, 6,  PortalType::Demotion);
    portals.emplace_back(32, 18, PortalType::Demotion);
    portals.emplace_back(38, 23, PortalType::Demotion);
    portals.emplace_back(40, 3,  PortalType::Demotion);
    //portals.emplace_back(43, 34, PortalType::Demotion);
    portals.emplace_back(45, 31, PortalType::Demotion);
    portals.emplace_back(68, 57, PortalType::Demotion);
    portals.emplace_back(73, 53, PortalType::Demotion);
    portals.emplace_back(78, 48, PortalType::Demotion);
    portals.emplace_back(80, 35, PortalType::Demotion);
   // portals.emplace_back(81, 70, PortalType::Demotion);
    portals.emplace_back(82, 42, PortalType::Demotion);
    portals.emplace_back(87, 52, PortalType::Demotion);
    portals.emplace_back(94, 63, PortalType::Demotion);
   // portals.emplace_back(95, 67, PortalType::Demotion);
    portals.emplace_back(97, 86, PortalType::Demotion);
    portals.emplace_back(98, 65, PortalType::Demotion);

    // Note: every entry tile above is unique, and no exit tile
    // lands on another portal's entry tile — so triggering one
    // portal can never immediately chain into another.


    // ========================================================
    // SAVED GAME CHECK — if a previous, unfinished game is on
    // disk, open on the continue-prompt screen instead of the
    // title screen.
    // ========================================================

    if (loadSaveFile())
    {
        state = GameState::ContinuePrompt;

        continuePromptText.setString(
            "UNFINISHED GAME FOUND\n\n" +
            buildSavedSummary() +
            "\nPress C to Continue\n"
            "Press N to Start a New Game"
        );
    }
}


// ============================================================
// RESIZE
// ============================================================

void Game::resize(
    sf::Vector2u newWindowSize
)
{
    windowSize = newWindowSize;

    board.resize(windowSize);

    // rescale characters after a window resize, so they keep
    // fitting their cells when the window gets bigger or smaller
    for (auto& player : players)
    {
        player->setDisplayHeight(
            board.getTileSize() * (playerCount == 2 ? 0.62f : 0.5f)
        );
    }

    buildBackgroundGradient();

    float centerX = static_cast<float>(windowSize.x) / 2.f;
    float centerY = static_cast<float>(windowSize.y) / 2.f;

    titleText.setPosition({
        centerX - 270.f,
        centerY - 190.f
    });

    titleUnderline.setSize({440.f, 4.f});
    titleUnderline.setPosition({
        centerX - 220.f,
        centerY - 120.f
    });

    menuText.setPosition({
        centerX - 220.f,
        centerY - 90.f
    });

    menuPanelBackground.setSize({600.f, 460.f});
    menuPanelBackground.setPosition({
        centerX - 300.f,
        centerY - 240.f
    });

    // Flourishes flank the card, vertically centered on it.
    float flourishScale = 130.f / 179.f;

    menuFlourishLeft.setScale({flourishScale, flourishScale});
    menuFlourishLeft.setPosition({
        centerX - 300.f - 70.f,
        centerY - 10.f
    });

    menuFlourishRight.setScale({-flourishScale, flourishScale});
    menuFlourishRight.setPosition({
        centerX + 300.f + 70.f,
        centerY - 10.f
    });

    continuePromptText.setPosition({
        centerX - 220.f,
        centerY - 140.f
    });

    nameEntryText.setPosition({
        centerX - 220.f,
        centerY - 40.f
    });

    winText.setPosition({
        centerX - 220.f,
        centerY - 100.f
    });

    playAgainText.setPosition({
        centerX - 150.f,
        centerY + 220.f
    });

    layoutPlayersAndPortals();
}


// ============================================================
// BACKGROUND GRADIENT
// ============================================================

void Game::buildBackgroundGradient()
{
    backgroundGradient.setPrimitiveType(sf::PrimitiveType::TriangleStrip);
    backgroundGradient.resize(4);

    float w = static_cast<float>(windowSize.x);
    float h = static_cast<float>(windowSize.y);

    sf::Color top(18, 20, 42);
    sf::Color bottom(48, 20, 58);

    backgroundGradient[0].position = {0.f, 0.f};
    backgroundGradient[0].color = top;

    backgroundGradient[1].position = {w, 0.f};
    backgroundGradient[1].color = top;

    backgroundGradient[2].position = {0.f, h};
    backgroundGradient[2].color = bottom;

    backgroundGradient[3].position = {w, h};
    backgroundGradient[3].color = bottom;
}


void Game::layoutPlayersAndPortals()
{
    for (auto& player : players)
    {
        player->setPosition(
            board.getTilePosition(player->getTile())
        );
    }

    for (Portal& portal : portals)
    {
        int tile =
            portal.getEntryTile();

        portal.setPosition(
            board.getTilePosition(tile)
        );
    }

    layoutTurnCard();
}


// ============================================================
// TURN CARD LAYOUT
//
// Positions everything in the right-side card: the "TURN"
// header, portrait, name, tile, dice, roll prompt, divider,
// and roster rows. Deliberately separate from
// layoutPlayersAndPortals() above — this must be safe to call
// every frame (updateTurnPanelText() does, mid-walk) without
// ever touching a Player's on-board position, or it would
// snap a currently-walking player back to tile-center and
// freeze the walk animation.
// ============================================================

void Game::layoutTurnCard()
{
    const float cardWidth = 240.f;
    const float cardLeft =
        static_cast<float>(windowSize.x) - cardWidth - 20.f;
    const float cardTop = 20.f;
    const float cardCenterX = cardLeft + cardWidth / 2.f;

    float y = cardTop + 18.f;

    // ---- "TURN" header ----
    turnPanelText.setPosition({cardCenterX, y});
    y += 20.f;

    // ---- Portrait (normalized to a fixed on-screen height) ----
    const float portraitDisplayHeight = 66.f;

    sf::IntRect portraitRect =
        activePlayerPortrait.getTextureRect();

    float portraitNativeHeight =
        static_cast<float>(portraitRect.size.y);

    float portraitScale =
        (portraitNativeHeight > 0.f)
            ? portraitDisplayHeight / portraitNativeHeight
            : 1.f;

    activePlayerPortrait.setOrigin({
        static_cast<float>(portraitRect.size.x) / 2.f,
        static_cast<float>(portraitRect.size.y) / 2.f
    });

    activePlayerPortrait.setScale({portraitScale, portraitScale});

    activePlayerPortrait.setPosition({
        cardCenterX,
        y + portraitDisplayHeight / 2.f
    });

    y += portraitDisplayHeight + 10.f;

    // ---- Name ----
    activePlayerNameText.setPosition({cardCenterX, y});
    y += 26.f;

    // ---- Tile ----
    activePlayerTileText.setPosition({cardCenterX, y});
    y += 34.f;

    // ---- Dice (centered) ----
    // Dice::setPosition places the die's CENTER at
    // (pos.x + 50, pos.y + 50) internally, so back-solve for
    // the top-left argument that puts its center at cardCenterX.
    // The die box is 84px (half = 42), plus its own "Value: N"
    // caption drawn underneath it — account for both before the
    // next element (the roll prompt) starts.
    diceCenter = {cardCenterX, y + 42.f};

    dice.setPosition({
        diceCenter.x - 50.f,
        diceCenter.y - 50.f
    });

    y += 42.f + 42.f + 40.f;

    // ---- Roll prompt ----
    rollPromptText.setPosition({cardCenterX, y});
    y += 28.f;

    // ---- Divider ----
    panelDivider.setSize({cardWidth - 32.f, 2.f});
    panelDivider.setPosition({cardLeft + 16.f, y});
    y += 16.f;

    // ---- Full roster (left-aligned rows) ----
    const float rowStartY = y;
    const float rowHeight = 34.f;
    const float iconDisplaySize = 26.f;
    const float rowLeft = cardLeft + 16.f;

    for (std::size_t i = 0; i < players.size(); ++i)
    {
        float rowY =
            rowStartY + static_cast<float>(i) * rowHeight;

        sf::IntRect iconRect =
            panelIcons[i].getTextureRect();

        float nativeHeight =
            static_cast<float>(iconRect.size.y);

        float iconScale =
            (nativeHeight > 0.f)
                ? iconDisplaySize / nativeHeight
                : 1.f;

        panelIcons[i].setScale({iconScale, iconScale});
        panelIcons[i].setPosition({rowLeft, rowY});

        playerRowTexts[i].setPosition({
            rowLeft + iconDisplaySize + 10.f,
            rowY + 3.f
        });
    }

    float cardHeight =
        (rowStartY - cardTop) +
        static_cast<float>(players.size()) * rowHeight +
        16.f;

    panelBackground.setSize({cardWidth, cardHeight});
    panelBackground.setPosition({cardLeft, cardTop});
}


// ============================================================
// SETUP PLAYERS (called once names are all entered, or when
// restoring a saved game)
// ============================================================

void Game::setupPlayers()
{
    struct CharacterSpec
    {
        std::string file;
        int frameWidth;
        int frameHeight;
        float scale;
    };

    // Prabesh's 4 sprite sheets — single row, walk-only, frame 0
    // doubling as the standing pose. The `scale` here is just an
    // initial fallback; setDisplayHeight() below is what actually
    // makes every character the same on-screen size.
    static const CharacterSpec characters[4] =
    {
        {"assets/sprites/char1.png", 128, 128, 0.5f},
        {"assets/sprites/char2.png", 128, 128, 0.5f},
        {"assets/sprites/char3.png", 128, 128, 0.5f},
        {"assets/sprites/char4.png", 128, 128, 0.5f}
    };

    static const sf::Vector2f offsets2[2] =
    {
        {-26.f, 0.f},
        { 26.f, 0.f}
    };

    static const sf::Vector2f offsets4[4] =
    {
        {-24.f, -24.f},
        { 24.f, -24.f},
        {-24.f,  24.f},
        { 24.f,  24.f}
    };

    players.clear();
    players.reserve(playerCount);

    for (int i = 0; i < playerCount; ++i)
    {
        auto player =
            std::make_unique<Player>(
                characters[i].file,
                characters[i].frameWidth,
                characters[i].frameHeight,
                characters[i].scale
            );

        std::string playerName =
            (i < static_cast<int>(enteredNames.size())
                && !enteredNames[i].empty())
                ? enteredNames[i]
                : ("PLAYER " + std::to_string(i + 1));

        player->setName(playerName);
        player->setTile(1);
        player->setTargetTile(1);

        sf::Vector2f offset =
            (playerCount == 2) ? offsets2[i] : offsets4[i];

        player->setBoardOffset(offset);

        // Same target height for every character, tied to the
        // board's actual tile size rather than a fixed pixel value.
        player->setDisplayHeight(board.getTileSize() * (playerCount == 2 ? 0.62f : 0.5f));

        players.push_back(std::move(player));
    }

    // Build one turn-panel row (portrait + "<name>  Tile N") per
    // player. Rebuilt fresh here since the previous game's rows
    // (if any) belonged to a different player count/roster.
    panelIcons.clear();
    playerRowTexts.clear();
    panelIcons.reserve(players.size());
    playerRowTexts.reserve(players.size());

    for (auto& player : players)
    {
        panelIcons.emplace_back(player->getTexture());
        panelIcons.back().setTextureRect(player->getIconRect());

        playerRowTexts.emplace_back(font);
        playerRowTexts.back().setCharacterSize(16);
        playerRowTexts.back().setFillColor(sf::Color::White);
    }
}


// ============================================================
// FIND PORTAL
// ============================================================

Portal* Game::findPortalAtTile(
    int tile
)
{
    for (Portal& portal : portals)
    {
        if (portal.getEntryTile() == tile)
        {
            return &portal;
        }
    }

    return nullptr;
}


// ============================================================
// ACTIVATE PORTAL
// ============================================================

void Game::activatePortal(
    Player& player,
    Portal& portal
)
{
    activePortal = &portal;

    portal.activate();

    int exitTile =
        portal.getExitTile();

    std::cout
        << "=================================\n";

    if (
        portal.getType()
        == PortalType::Promotion
    )
    {
        std::cout
            << "PROMOTION PORTAL!\n";
    }
    else
    {
        std::cout
            << "DEMOTION PORTAL!\n";
    }

    std::cout
        << "Tile "
        << portal.getEntryTile()
        << " -> Tile "
        << exitTile
        << "\n";

    std::cout
        << "=================================\n";


    // --------------------------------------------------------
    // Move player to portal destination.
    // --------------------------------------------------------

    player.setTile(exitTile);

    player.setTargetTile(exitTile);

    player.setPosition(
        board.getTilePosition(exitTile)
    );
}


// ============================================================
// HANDLE EVENTS
// ============================================================

void Game::handleEvent(
    const sf::Event& event
)
{
    switch (state)
    {
        case GameState::ContinuePrompt:
            handleContinuePromptEvent(event);
            break;

        case GameState::SelectCount:
            handleSelectCountEvent(event);
            break;

        case GameState::EnterNames:
            handleNameEntryEvent(event);
            break;

        case GameState::Playing:
            handlePlayingEvent(event);
            break;

        case GameState::GameOver:
            handleGameOverEvent(event);
            break;
    }
}


void Game::handleContinuePromptEvent(const sf::Event& event)
{
    const auto* key =
        event.getIf<sf::Event::KeyPressed>();

    if (!key)
        return;

    if (key->scancode == sf::Keyboard::Scancode::C)
    {
        restoreSavedGame();
    }
    else if (key->scancode == sf::Keyboard::Scancode::N)
    {
        clearSaveFile();

        hasPendingTransition = true;
        pendingState = GameState::SelectCount;
    }
}


void Game::handleSelectCountEvent(const sf::Event& event)
{
    const auto* key =
        event.getIf<sf::Event::KeyPressed>();

    if (!key)
        return;

    if (key->scancode == sf::Keyboard::Scancode::Num2)
    {
        playerCount = 2;
    }
    else if (key->scancode == sf::Keyboard::Scancode::Num4)
    {
        playerCount = 4;
    }
    else
    {
        return;
    }

    enteredNames.clear();
    nameEntryIndex = 0;
    currentNameInput.clear();

    nameEntryText.setString(
        "Player 1 name (Enter to confirm): "
    );

    // Don't flip `state` here — the TextEntered('2' or '4') for
    // this same keystroke may still be queued. Apply the switch
    // at the top of the next update() instead, once this frame's
    // whole event queue (still routed to this screen) has drained.
    hasPendingTransition = true;
    pendingState = GameState::EnterNames;
}


void Game::handleNameEntryEvent(const sf::Event& event)
{
    if (const auto* text = event.getIf<sf::Event::TextEntered>())
    {
        char32_t unicode = text->unicode;

        if (unicode >= 32 && unicode < 127)
        {
            if (currentNameInput.size() < 12)
            {
                currentNameInput +=
                    static_cast<char>(unicode);
            }

            nameEntryText.setString(
                "Player " + std::to_string(nameEntryIndex + 1) +
                " name (Enter to confirm): " + currentNameInput
            );
        }

        return;
    }

    const auto* key =
        event.getIf<sf::Event::KeyPressed>();

    if (!key)
        return;

    if (key->scancode == sf::Keyboard::Scancode::Backspace)
    {
        if (!currentNameInput.empty())
        {
            currentNameInput.pop_back();
        }

        nameEntryText.setString(
            "Player " + std::to_string(nameEntryIndex + 1) +
            " name (Enter to confirm): " + currentNameInput
        );

        return;
    }

    if (key->scancode == sf::Keyboard::Scancode::Enter)
    {
        std::string finalName =
            currentNameInput.empty()
                ? ("PLAYER " + std::to_string(nameEntryIndex + 1))
                : currentNameInput;

        enteredNames.push_back(finalName);

        currentNameInput.clear();
        nameEntryIndex++;

        if (nameEntryIndex >= playerCount)
        {
            setupPlayers();
            layoutPlayersAndPortals();

            currentPlayerIndex = 0;

            updateTurnPanelText();

            dice.setLabel(
                players[currentPlayerIndex]->getName() + " DICE"
            );

            saveGameState();

            // Same deferred-switch reasoning as SelectCount -> EnterNames.
            hasPendingTransition = true;
            pendingState = GameState::Playing;
        }
        else
        {
            nameEntryText.setString(
                "Player " + std::to_string(nameEntryIndex + 1) +
                " name (Enter to confirm): "
            );
        }
    }
}


void Game::handlePlayingEvent(const sf::Event& event)
{
    const auto* key =
        event.getIf<sf::Event::KeyPressed>();

    if (!key)
        return;

    // ----------------------------------------------------------
    // DEMO SHORTCUT — press W to instantly finish the game with
    // whichever player currently has the highest tile. Meant for
    // presentations/time-limited demos so you don't have to play
    // an entire board out to show the win screen.
    // ----------------------------------------------------------

    if (key->scancode == sf::Keyboard::Scancode::W)
    {
        triggerDemoWin();
        return;
    }

    if (
        key->scancode
        != sf::Keyboard::Scancode::Space
    )
    {
        return;
    }

    // Don't roll while another move is happening.
    if (waitingForMove)
        return;

    dice.roll();

    waitingForMove = true;
    moveStarted = false;

    updateTurnPanelText();

    std::cout
        << "\n"
        << players[currentPlayerIndex]->getName()
        << " DICE ROLLING...\n";
}


// ============================================================
// GAME OVER — PLAY AGAIN
// ============================================================

void Game::handleGameOverEvent(const sf::Event& event)
{
    const auto* key =
        event.getIf<sf::Event::KeyPressed>();

    if (!key)
        return;

    if (
        key->scancode == sf::Keyboard::Scancode::R
        || key->scancode == sf::Keyboard::Scancode::Enter
    )
    {
        resetToTitle();
    }
}


void Game::resetToTitle()
{
    players.clear();
    panelIcons.clear();
    playerRowTexts.clear();
    confetti.clear();

    enteredNames.clear();
    nameEntryIndex = 0;
    currentNameInput.clear();

    playerCount = 0;
    currentPlayerIndex = 0;

    waitingForMove = false;
    moveStarted = false;
    activePortal = nullptr;

    gunActive = false;
    gunTile = -1;
    gunSpawnCooldown =
        GUN_MIN_COOLDOWN
        + static_cast<float>(std::rand() % 500) / 100.f;

    bulletActive = false;

    winSoundPlayed = false;

    clearSaveFile();

    state = GameState::SelectCount;
}


// ============================================================
// UPDATE
// ============================================================

void Game::update(
    float dt
)
{
    if (hasPendingTransition)
    {
        hasPendingTransition = false;
        state = pendingState;
    }

    dice.update(dt);

    diceGlowPhase += dt;

    for (Portal& portal : portals)
    {
        portal.update(dt);
    }

    for (auto& player : players)
    {
        player->update(dt);
    }

    if (state == GameState::GameOver)
    {
        updateConfetti(dt);
        return;
    }

    if (state != GameState::Playing)
        return;

    updateGun(dt);
    updateBullet(dt);

    if (!waitingForMove)
        return;

    Player& current = *players[currentPlayerIndex];

    // ----------------------------------------------------
    // Wait until dice animation finishes.
    // ----------------------------------------------------

    if (dice.isRolling())
    {
        return;
    }


    // ----------------------------------------------------
    // Dice finished.
    // Start movement only once.
    // ----------------------------------------------------

    if (!moveStarted)
    {
        int destination =
            current.getTile()
            + dice.getValue();

        if (destination > 100)
        {
            destination = 100;
        }

        current.setTargetTile(destination);

        moveStarted = true;

        std::cout
            << current.getName()
            << " ROLLED: "
            << dice.getValue()
            << "\n";

        std::cout
            << current.getName()
            << " MOVING FROM "
            << current.getTile()
            << " TO "
            << destination
            << "\n";
    }


    // ----------------------------------------------------
    // Move one tile at a time.
    // ----------------------------------------------------

    if (current.isMoving())
    {
        current.moveTowards(
            board.getTilePosition(
                current.getTile() + 1
            ),
            dt
        );

        updateTurnPanelText();

        return;
    }


    // ----------------------------------------------------
    // Player reached destination — pick up the gun if it's
    // sitting here (instant, doesn't block the turn), then
    // trigger a portal if there is one and wait a frame for
    // it.
    // ----------------------------------------------------

    if (
        gunActive
        && current.getTile() == gunTile
    )
    {
        fireGun(current);
        updateTurnPanelText();
    }

    Portal* portal =
        findPortalAtTile(
            current.getTile()
        );

    if (portal != nullptr)
    {
        activatePortal(
            current,
            *portal
        );

        updateTurnPanelText();

        return;
    }


    // ----------------------------------------------------
    // Don't finish the turn until any triggered portal's
    // animation has fully played out.
    // ----------------------------------------------------

    if (
        activePortal != nullptr
        && activePortal->isAnimating()
    )
    {
        return;
    }


    // ----------------------------------------------------
    // WIN
    // ----------------------------------------------------

    if (current.getTile() >= 100)
    {
        waitingForMove = false;
        moveStarted = false;

        triggerWin(current);

        return;
    }


    // ----------------------------------------------------
    // Finish turn.
    // ----------------------------------------------------

    finishTurn();
}


// ============================================================
// FINISH TURN
// ============================================================

void Game::finishTurn()
{
    waitingForMove = false;
    moveStarted = false;
    activePortal = nullptr;

    currentPlayerIndex =
        (currentPlayerIndex + 1) % playerCount;

    dice.setLabel(
        players[currentPlayerIndex]->getName() + " DICE"
    );

    std::cout
        << "\n"
        << "---------------------------------\n"
        << players[currentPlayerIndex]->getName() << "'S TURN\n"
        << "Press SPACE to roll.\n"
        << "---------------------------------\n";

    updateTurnPanelText();

    saveGameState();
}


// ============================================================
// TURN / TILE PANEL TEXT
// ============================================================

void Game::updateTurnPanelText()
{
    if (players.empty())
        return;

    Player& current = *players[currentPlayerIndex];

    // ---- "TURN" header (centered) ----
    {
        sf::FloatRect b = turnPanelText.getLocalBounds();
        turnPanelText.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
        });
    }

    // ---- Portrait — swap to the current player's texture ----
    activePlayerPortrait.setTexture(current.getTexture(), true);
    activePlayerPortrait.setTextureRect(current.getIconRect());

    // ---- Name (centered) ----
    activePlayerNameText.setString(current.getName());
    {
        sf::FloatRect b = activePlayerNameText.getLocalBounds();
        activePlayerNameText.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
        });
    }

    // ---- Tile (centered) ----
    activePlayerTileText.setString(
        "Tile " + std::to_string(current.getTile()) + " / 100"
    );
    {
        sf::FloatRect b = activePlayerTileText.getLocalBounds();
        activePlayerTileText.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
        });
    }

    // ---- Roll prompt (centered) ----
    rollPromptText.setString(
        dice.isRolling()
            ? "Rolling..."
            : (waitingForMove
                   ? "Moving..."
                   : "Press SPACE to Roll")
    );
    {
        sf::FloatRect b = rollPromptText.getLocalBounds();
        rollPromptText.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
        });
    }

    // ---- Full roster rows ----
    for (std::size_t i = 0; i < players.size(); ++i)
    {
        playerRowTexts[i].setString(
            players[i]->getName() + "  Tile " +
            std::to_string(players[i]->getTile())
        );
    }

    // Re-run the card layout so newly (re)centered text/portrait
    // land in the right spot — origins just changed. Deliberately
    // NOT layoutPlayersAndPortals(): this function runs every
    // frame during a walk, and that would reposition players and
    // freeze the walk animation.
    layoutTurnCard();
}


// ============================================================
// WIN HANDLING
// ============================================================

void Game::triggerWin(Player& winner)
{
    std::cout
        << "\n"
        << "*********************************\n"
        << "        " << winner.getName() << " WINS!\n"
        << "*********************************\n";

    std::string summary =
        winner.getName() + " WINS!\n\nFinal positions:\n";

    for (auto& p : players)
    {
        summary +=
            p->getName() + ": Tile " +
            std::to_string(p->getTile()) + "\n";
    }

    winText.setString(summary);

    state = GameState::GameOver;

    if (!winSoundPlayed)
    {
        winSound.play();
        winSoundPlayed = true;
    }

    spawnConfetti();

    // Game is over — don't offer to "continue" it next launch.
    clearSaveFile();
}


void Game::triggerDemoWin()
{
    if (players.empty())
        return;

    std::size_t bestIndex = 0;

    for (std::size_t i = 1; i < players.size(); ++i)
    {
        if (players[i]->getTile() > players[bestIndex]->getTile())
        {
            bestIndex = i;
        }
    }

    currentPlayerIndex = static_cast<int>(bestIndex);

    waitingForMove = false;
    moveStarted = false;
    activePortal = nullptr;

    triggerWin(*players[bestIndex]);
}


// ============================================================
// CONFETTI
// ============================================================

void Game::spawnConfetti()
{
    confetti.clear();

    static const sf::Color colors[6] =
    {
        sf::Color(255, 99, 71),
        sf::Color(255, 215, 0),
        sf::Color(60, 179, 113),
        sf::Color(30, 144, 255),
        sf::Color(238, 130, 238),
        sf::Color(255, 165, 0)
    };

    int width = static_cast<int>(windowSize.x);
    int height = static_cast<int>(windowSize.y);

    if (width <= 0) width = 1280;
    if (height <= 0) height = 720;

    for (int i = 0; i < 120; ++i)
    {
        ConfettiParticle particle;

        particle.shape.setSize({8.f, 14.f});
        particle.shape.setOrigin({4.f, 7.f});
        particle.shape.setFillColor(colors[std::rand() % 6]);

        float x =
            static_cast<float>(std::rand() % width);

        float y =
            -static_cast<float>(std::rand() % height);

        particle.shape.setPosition({x, y});

        particle.velocity = {
            static_cast<float>((std::rand() % 100) - 50),
            120.f + static_cast<float>(std::rand() % 120)
        };

        particle.rotationSpeed =
            static_cast<float>((std::rand() % 200) - 100);

        confetti.push_back(particle);
    }
}


void Game::updateConfetti(float dt)
{
    float height =
        static_cast<float>(windowSize.y);

    float width =
        static_cast<float>(windowSize.x);

    for (auto& particle : confetti)
    {
        particle.shape.move(particle.velocity * dt);
        particle.shape.rotate(
            sf::degrees(particle.rotationSpeed * dt)
        );

        if (particle.shape.getPosition().y > height + 20.f)
        {
            float x =
                (width > 0.f)
                    ? static_cast<float>(std::rand() % static_cast<int>(width))
                    : 0.f;

            particle.shape.setPosition({x, -20.f});
        }
    }
}


// ============================================================
// GUN POWER-UP
// ============================================================

void Game::updateGun(float dt)
{
    if (gunActive)
    {
        gunTimer -= dt;

        if (gunTimer <= 0.f)
        {
            // Nobody picked it up in time — despawn.
            gunActive = false;
            gunTile = -1;

            gunSpawnCooldown =
                GUN_MIN_COOLDOWN
                + static_cast<float>(
                      std::rand()
                      % static_cast<int>(
                            (GUN_MAX_COOLDOWN - GUN_MIN_COOLDOWN) * 100.f
                        )
                  ) / 100.f;
        }
    }
    else
    {
        gunSpawnCooldown -= dt;

        if (gunSpawnCooldown <= 0.f)
        {
            trySpawnGun();
        }
    }
}


void Game::trySpawnGun()
{
    if (players.empty())
    {
        gunSpawnCooldown = 2.f;
        return;
    }

    for (int attempt = 0; attempt < 50; ++attempt)
    {
        int candidate = 2 + std::rand() % 98; // tiles 2..99

        bool occupied = false;

        for (auto& p : players)
        {
            if (p->getTile() == candidate)
            {
                occupied = true;
                break;
            }
        }

        if (occupied)
            continue;

        if (findPortalAtTile(candidate) != nullptr)
            continue;

        gunActive = true;
        gunTile = candidate;
        gunTimer = GUN_LIFETIME;

        gunBody.setPosition(board.getTilePosition(candidate));
        gunBarrel.setPosition(board.getTilePosition(candidate));

        return;
    }

    // Board too crowded right now — try again shortly.
    gunSpawnCooldown = 2.f;
}


void Game::fireGun(Player& shooter)
{
    gunActive = false;
    int firedFromTile = gunTile;
    gunTile = -1;

    gunSpawnCooldown =
        GUN_MIN_COOLDOWN
        + static_cast<float>(
              std::rand()
              % static_cast<int>(
                    (GUN_MAX_COOLDOWN - GUN_MIN_COOLDOWN) * 100.f
                )
          ) / 100.f;

    int row = (firedFromTile - 1) / 10;

    std::cout
        << "=================================\n";

    std::cout
        << shooter.getName()
        << " PICKED UP THE GUN! Firing across the row...\n";

    bool hitAnyone = false;

    for (auto& p : players)
    {
        if (p.get() == &shooter)
            continue;

        int theirRow = (p->getTile() - 1) / 10;

        if (theirRow != row)
            continue;

        int newTile =
            std::max(1, p->getTile() - 1);

        std::cout
            << p->getName()
            << " WAS HIT! Tile "
            << p->getTile()
            << " -> "
            << newTile
            << "\n";

        p->setTile(newTile);
        p->setTargetTile(newTile);
        p->setPosition(board.getTilePosition(newTile));

        hitAnyone = true;
    }

    if (!hitAnyone)
    {
        std::cout
            << "No one else was on that row.\n";
    }

    std::cout
        << "=================================\n";

    // ---- Cosmetic bullet streak across the row (non-blocking) ----
    int firstTileInRow = row * 10 + 1;
    int lastTileInRow = row * 10 + 10;

    sf::Vector2f startPos =
        board.getTilePosition(firstTileInRow);

    sf::Vector2f endPos =
        board.getTilePosition(lastTileInRow);

    bulletActive = true;
    bulletTimer = 0.f;
    bulletRow = row;
    bulletY = startPos.y;
    bulletXStart = startPos.x;
    bulletXEnd = endPos.x;

    bulletShape.setPosition({bulletXStart, bulletY});
}


void Game::updateBullet(float dt)
{
    if (!bulletActive)
        return;

    bulletTimer += dt;

    float t =
        std::min(bulletTimer / bulletDuration, 1.f);

    float x =
        bulletXStart + (bulletXEnd - bulletXStart) * t;

    bulletShape.setPosition({x, bulletY});

    if (bulletTimer >= bulletDuration)
    {
        bulletActive = false;
    }
}

bool Game::loadSaveFile()
{
    std::ifstream in("savegame.txt");

    if (!in.is_open())
        return false;

    savedPlayerNames.clear();
    savedPlayerTiles.clear();
    savedPlayerCount = 0;
    savedCurrentPlayerIndex = 0;

    std::string line;

    while (std::getline(in, line))
    {
        if (line.rfind("COUNT=", 0) == 0)
        {
            savedPlayerCount = std::atoi(line.substr(6).c_str());
        }
        else if (line.rfind("CURRENT=", 0) == 0)
        {
            savedCurrentPlayerIndex = std::atoi(line.substr(8).c_str());
        }
        else if (line.rfind("NAME=", 0) == 0)
        {
            savedPlayerNames.push_back(line.substr(5));
        }
        else if (line.rfind("TILE=", 0) == 0)
        {
            savedPlayerTiles.push_back(std::atoi(line.substr(5).c_str()));
        }
    }

    bool validCount =
        (savedPlayerCount == 2 || savedPlayerCount == 4) &&
        static_cast<int>(savedPlayerNames.size()) == savedPlayerCount &&
        static_cast<int>(savedPlayerTiles.size()) == savedPlayerCount;

    if (!validCount)
        return false;

    // Don't offer to continue a game that had already finished.
    for (int tile : savedPlayerTiles)
    {
        if (tile >= 100)
            return false;
    }

    return true;
}


void Game::saveGameState()
{
    std::ofstream out("savegame.txt", std::ios::trunc);

    if (!out.is_open())
        return;

    out << "COUNT=" << playerCount << "\n";
    out << "CURRENT=" << currentPlayerIndex << "\n";

    for (auto& p : players)
    {
        out << "NAME=" << p->getName() << "\n";
        out << "TILE=" << p->getTile() << "\n";
    }
}


void Game::clearSaveFile()
{
    std::remove("savegame.txt");
}


void Game::restoreSavedGame()
{
    playerCount = savedPlayerCount;
    enteredNames = savedPlayerNames;

    setupPlayers();

    for (
        std::size_t i = 0;
        i < players.size() && i < savedPlayerTiles.size();
        ++i
    )
    {
        players[i]->setTile(savedPlayerTiles[i]);
        players[i]->setTargetTile(savedPlayerTiles[i]);
    }

    currentPlayerIndex =
        (savedCurrentPlayerIndex >= 0
            && savedCurrentPlayerIndex < playerCount)
            ? savedCurrentPlayerIndex
            : 0;

    layoutPlayersAndPortals();
    updateTurnPanelText();

    dice.setLabel(
        players[currentPlayerIndex]->getName() + " DICE"
    );

    hasPendingTransition = true;
    pendingState = GameState::Playing;
}


std::string Game::buildSavedSummary() const
{
    std::string s;

    for (std::size_t i = 0; i < savedPlayerNames.size(); ++i)
    {
        s +=
            savedPlayerNames[i] + ": Tile " +
            std::to_string(savedPlayerTiles[i]) + "\n";
    }

    return s;
}


// ============================================================
// DRAW
// ============================================================

void Game::draw(
    sf::RenderWindow& window
)
{
    // Backdrop for every screen — drawn first, underneath
    // everything else.
    window.draw(backgroundGradient);

    switch (state)
    {
        case GameState::ContinuePrompt:
            drawContinuePrompt(window);
            break;

        case GameState::SelectCount:
            drawSelectCount(window);
            break;

        case GameState::EnterNames:
            drawNameEntry(window);
            break;

        case GameState::Playing:
            drawPlaying(window);
            break;

        case GameState::GameOver:
            drawPlaying(window);
            drawGameOver(window);
            break;
    }
}


void Game::drawContinuePrompt(sf::RenderWindow& window)
{
    window.draw(menuPanelBackground);
    window.draw(menuFlourishLeft);
    window.draw(menuFlourishRight);
    window.draw(continuePromptText);
}


namespace
{
    const char* const CHAR_FILES[4] =
    {
        "assets/sprites/char1.png",
        "assets/sprites/char2.png",
        "assets/sprites/char3.png",
        "assets/sprites/char4.png"
    };

    const char* const CHAR_NAMES[4] =
    {
        "FOX", "ROBO", "PANDA", "WIZARD"
    };

    const sf::Color CHAR_COLORS[4] =
    {
        sf::Color(255, 140, 60),
        sf::Color(70, 210, 255),
        sf::Color(100, 220, 120),
        sf::Color(190, 120, 250)
    };

    float animTime()
    {
        static sf::Clock clock;
        return clock.getElapsedTime().asSeconds();
    }

    void drawCharacter(
        sf::RenderWindow& window,
        int index,
        sf::Vector2f center,
        float height,
        int frame,
        float hop
    )
    {
        sf::Sprite sprite(
            TextureManager::getInstance().getTexture(CHAR_FILES[index])
        );

        sprite.setTextureRect(sf::IntRect({frame * 128, 0}, {128, 128}));
        sprite.setOrigin({64.f, 64.f});

        float scale = height / 128.f;
        sprite.setScale({scale, scale});
        sprite.setPosition({center.x, center.y - hop});

        window.draw(sprite);
    }

    void drawCenteredText(
        sf::RenderWindow& window,
        sf::Text& text,
        float cx,
        float y
    )
    {
        sf::FloatRect b = text.getLocalBounds();

        text.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
        });

        text.setPosition({cx, y});
        window.draw(text);
    }
}


void Game::drawSelectCount(sf::RenderWindow& window)
{
    const float t = animTime();
    const float cx = static_cast<float>(windowSize.x) / 2.f;
    const float cy = static_cast<float>(windowSize.y) / 2.f;
    const float pulse = 0.5f + 0.5f * std::sin(t * 4.f);

    window.draw(menuPanelBackground);
    window.draw(menuFlourishLeft);
    window.draw(menuFlourishRight);

    // ---------------- title ----------------
    sf::Text title(font);
    title.setString("SNAKE & LADDER");
    title.setCharacterSize(48);
    title.setStyle(sf::Text::Style::Bold);
    title.setFillColor(sf::Color(255, 205, 60));
    title.setOutlineThickness(4.f);
    title.setOutlineColor(sf::Color(70, 35, 10));
    title.setLetterSpacing(1.1f);
    drawCenteredText(window, title, cx, cy - 185.f + std::sin(t * 2.f) * 3.f);

    sf::RectangleShape underline({440.f, 4.f});
    underline.setOrigin({220.f, 2.f});
    underline.setPosition({cx, cy - 148.f});
    underline.setFillColor(sf::Color(255, 205, 60));
    window.draw(underline);

    // ---------------- the 4 characters ----------------
    for (int i = 0; i < 4; ++i)
    {
        float x = cx + (static_cast<float>(i) - 1.5f) * 125.f;
        int frame = (static_cast<int>(t * 8.f) + i * 2) % 8;
        float hop = std::abs(std::sin(t * 5.f + static_cast<float>(i))) * 6.f;

        drawCharacter(window, i, {x, cy - 60.f}, 100.f, frame, hop);

        sf::Text name(font);
        name.setString(CHAR_NAMES[i]);
        name.setCharacterSize(14);
        name.setStyle(sf::Text::Style::Bold);
        name.setFillColor(CHAR_COLORS[i]);
        drawCenteredText(window, name, x, cy + 8.f);
    }

    // ---------------- rules ----------------
    const char* rules[3] =
    {
        "Land on a GREEN portal to leap ahead.",
        "Land on a RED portal to slide back.",
        "Press SPACE on your turn to roll the dice."
    };

    const sf::Color ruleColors[3] =
    {
        sf::Color(130, 235, 150),
        sf::Color(255, 130, 120),
        sf::Color(225, 228, 240)
    };

    for (int i = 0; i < 3; ++i)
    {
        sf::Text line(font);
        line.setString(rules[i]);
        line.setCharacterSize(18);
        line.setFillColor(ruleColors[i]);
        drawCenteredText(window, line, cx, cy + 52.f + static_cast<float>(i) * 28.f);
    }

    // ---------------- buttons ----------------
    for (int b = 0; b < 2; ++b)
    {
        float bx = cx + (b == 0 ? -120.f : 120.f);

        sf::RectangleShape button({210.f, 58.f});
        button.setOrigin({105.f, 29.f});
        button.setPosition({bx, cy + 170.f});
        button.setFillColor(sf::Color(38, 44, 84));
        button.setOutlineThickness(3.f);
        button.setOutlineColor(
            sf::Color(255, 205, 60, static_cast<std::uint8_t>(130 + pulse * 125))
        );
        window.draw(button);

        sf::Text label(font);
        label.setString(std::string(b == 0 ? "[2]  2 PLAYERS" : "[4]  4 PLAYERS"));
        label.setCharacterSize(22);
        label.setStyle(sf::Text::Style::Bold);
        label.setFillColor(sf::Color::White);
        drawCenteredText(window, label, bx, cy + 170.f);
    }
}


void Game::drawNameEntry(sf::RenderWindow& window)
{
    const float t = animTime();
    const float cx = static_cast<float>(windowSize.x) / 2.f;
    const float cy = static_cast<float>(windowSize.y) / 2.f;
    const float pulse = 0.5f + 0.5f * std::sin(t * 4.f);

    window.draw(menuPanelBackground);
    window.draw(menuFlourishLeft);
    window.draw(menuFlourishRight);

    int idx = std::min(std::max(nameEntryIndex, 0), 3);
    const sf::Color accent = CHAR_COLORS[idx];

    // ---------------- heading ----------------
    sf::Text heading(font);
    heading.setString(
        "PLAYER " + std::to_string(idx + 1) +
        " OF " + std::to_string(playerCount)
    );
    heading.setCharacterSize(22);
    heading.setStyle(sf::Text::Style::Bold);
    heading.setLetterSpacing(1.5f);
    heading.setFillColor(sf::Color(180, 220, 255));
    drawCenteredText(window, heading, cx, cy - 205.f);

    // ---------------- glow + character ----------------
    const float heroY = cy - 105.f;
    const float glowR = 70.f + pulse * 6.f;

    sf::CircleShape glow(glowR);
    glow.setOrigin({glowR, glowR});
    glow.setPosition({cx, heroY});
    glow.setFillColor(sf::Color(accent.r, accent.g, accent.b, 30));
    glow.setOutlineThickness(3.f);
    glow.setOutlineColor(
        sf::Color(accent.r, accent.g, accent.b, static_cast<std::uint8_t>(110 + pulse * 100))
    );
    window.draw(glow);

    int frame = static_cast<int>(t * 8.f) % 8;
    float hop = std::abs(std::sin(t * 6.f)) * 7.f;
    drawCharacter(window, idx, {cx, heroY}, 150.f, frame, hop);

    sf::Text charName(font);
    charName.setString(CHAR_NAMES[idx]);
    charName.setCharacterSize(20);
    charName.setStyle(sf::Text::Style::Bold);
    charName.setFillColor(accent);
    drawCenteredText(window, charName, cx, cy - 12.f);

    // ---------------- input box ----------------
    sf::RectangleShape box({380.f, 56.f});
    box.setOrigin({190.f, 28.f});
    box.setPosition({cx, cy + 55.f});
    box.setFillColor(sf::Color(10, 10, 24));
    box.setOutlineThickness(3.f);
    box.setOutlineColor(accent);
    window.draw(box);

    const float textLeft = cx - 174.f;

    if (currentNameInput.empty())
    {
        sf::Text placeholder(font);
        placeholder.setString("Type your name...");
        placeholder.setCharacterSize(22);
        placeholder.setFillColor(sf::Color(110, 110, 130));
        placeholder.setPosition({textLeft, cy + 55.f - 17.f});
        window.draw(placeholder);
    }
    else
    {
        sf::Text input(font);
        input.setString(currentNameInput);
        input.setCharacterSize(26);
        input.setFillColor(sf::Color::White);
        input.setPosition({textLeft, cy + 55.f - 19.f});
        window.draw(input);
    }

    float textRight = textLeft;

    if (!currentNameInput.empty())
    {
        sf::Text measure(font);
        measure.setString(currentNameInput);
        measure.setCharacterSize(26);
        sf::FloatRect mb = measure.getLocalBounds();
        textRight = textLeft + mb.position.x + mb.size.x;
    }

    if (static_cast<int>(t * 2.f) % 2 == 0)
    {
        sf::RectangleShape cursor({2.f, 28.f});
        cursor.setPosition({textRight + 3.f, cy + 55.f - 14.f});
        cursor.setFillColor(sf::Color::White);
        window.draw(cursor);
    }

    // ---------------- hint ----------------
    sf::Text hint(font);
    hint.setString("ENTER to confirm  |  BACKSPACE to delete  |  max 12 letters");
    hint.setCharacterSize(14);
    hint.setFillColor(sf::Color(160, 160, 175));
    drawCenteredText(window, hint, cx, cy + 112.f);

    // ---------------- progress dots ----------------
    for (int i = 0; i < playerCount; ++i)
    {
        float x = cx + (static_cast<float>(i) - (static_cast<float>(playerCount) - 1.f) / 2.f) * 34.f;

        sf::CircleShape dot(9.f);
        dot.setOrigin({9.f, 9.f});
        dot.setPosition({x, cy + 172.f});

        if (i < idx)
        {
            dot.setFillColor(sf::Color(255, 205, 60));
        }
        else if (i == idx)
        {
            dot.setFillColor(sf::Color(accent.r, accent.g, accent.b, static_cast<std::uint8_t>(90 + pulse * 130)));
            dot.setOutlineThickness(2.f);
            dot.setOutlineColor(accent);
        }
        else
        {
            dot.setFillColor(sf::Color(30, 30, 50));
            dot.setOutlineThickness(2.f);
            dot.setOutlineColor(sf::Color(90, 90, 110));
        }

        window.draw(dot);
    }
}


void Game::drawPlaying(sf::RenderWindow& window)
{
    // ========================================================
    // BOARD
    // ========================================================

    board.draw(window);


    // ========================================================
    // PORTALS
    //
    // Draw before players so the characters appear above
    // the portal.
    // ========================================================

    for (Portal& portal : portals)
    {
        portal.draw(window);
    }


    // ========================================================
    // GUN POWER-UP + BULLET STREAK
    // ========================================================

    if (gunActive)
    {
        window.draw(gunBody);
        window.draw(gunBarrel);
    }

    if (bulletActive)
    {
        window.draw(bulletShape);
    }


    // ========================================================
    // PLAYERS
    // ========================================================

    for (auto& player : players)
    {
        player->draw(window);
    }


    // ========================================================
    // RIGHT-SIDE CARD
    // ========================================================

    window.draw(panelBackground);
    window.draw(turnPanelText);

    if (!players.empty())
    {
        window.draw(activePlayerPortrait);
        window.draw(activePlayerNameText);
        window.draw(activePlayerTileText);

        // ---- Pulsing glow ring while the dice is rolling ----
        // (Dice draws its own drop shadow now, so no separate
        // shadow shape needed here — just the glow ring, sized
        // to sit just outside the 84px box.)
        if (dice.isRolling())
        {
            float pulse =
                0.5f + 0.5f * std::sin(diceGlowPhase * 10.f);

            float radius = 50.f + pulse * 8.f;

            sf::CircleShape glow(radius);
            glow.setOrigin({radius, radius});
            glow.setPosition(diceCenter);
            glow.setFillColor(sf::Color::Transparent);
            glow.setOutlineThickness(3.f);

            glow.setOutlineColor(
                sf::Color(
                    255, 205, 60,
                    static_cast<std::uint8_t>(120 + pulse * 100)
                )
            );

            window.draw(glow);
        }

        dice.draw(window);

        window.draw(rollPromptText);

        window.draw(panelDivider);
    }

    for (std::size_t i = 0; i < panelIcons.size(); ++i)
    {
        window.draw(panelIcons[i]);
        window.draw(playerRowTexts[i]);
    }
}


void Game::drawGameOver(sf::RenderWindow& window)
{
    static sf::Clock animClock;
    const float t = animClock.getElapsedTime().asSeconds();

    const float w = static_cast<float>(windowSize.x);
    const float h = static_cast<float>(windowSize.y);
    const float cx = w / 2.f;
    const float cy = h / 2.f;

    sf::RectangleShape overlay({w, h});
    overlay.setFillColor(sf::Color(0, 0, 0, 190));
    window.draw(overlay);

    for (auto& particle : confetti)
    {
        window.draw(particle.shape);
    }

    if (players.empty())
        return;

    // ---------------- card ----------------
    const float cardW = 520.f;
    const float cardH = 540.f;

    sf::RectangleShape card({cardW, cardH});
    card.setOrigin({cardW / 2.f, cardH / 2.f});
    card.setPosition({cx, cy});
    card.setFillColor(sf::Color(18, 18, 36, 235));
    card.setOutlineThickness(4.f);
    card.setOutlineColor(sf::Color(255, 205, 60));
    window.draw(card);

    auto drawCentered = [&](sf::Text& text, float y)
    {
        sf::FloatRect b = text.getLocalBounds();

        text.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
        });

        text.setPosition({cx, y});
        window.draw(text);
    };

    const Player& winner = *players[currentPlayerIndex];

    // ---------------- "WINNER" label ----------------
    sf::Text label(font);
    label.setString("WINNER");
    label.setCharacterSize(18);
    label.setLetterSpacing(2.f);
    label.setFillColor(sf::Color(180, 220, 255));
    drawCentered(label, cy - 235.f);

    // ---------------- glow + dancing winner ----------------
    const float heroY = cy - 130.f;
    const float pulse = 0.5f + 0.5f * std::sin(t * 4.f);

    sf::CircleShape glow(72.f + pulse * 8.f);
    glow.setOrigin({72.f + pulse * 8.f, 72.f + pulse * 8.f});
    glow.setPosition({cx, heroY});
    glow.setFillColor(sf::Color(255, 205, 60, 35));
    glow.setOutlineThickness(3.f);
    glow.setOutlineColor(
        sf::Color(255, 205, 60, static_cast<std::uint8_t>(110 + pulse * 100))
    );
    window.draw(glow);

    int frame = static_cast<int>(t * 10.f) % 8;
    float hop = std::abs(std::sin(t * 6.f)) * 8.f;

    sf::Sprite hero(winner.getTexture());
    hero.setTextureRect(sf::IntRect({frame * 128, 0}, {128, 128}));
    hero.setOrigin({64.f, 64.f});
    hero.setScale({150.f / 128.f, 150.f / 128.f});
    hero.setPosition({cx, heroY - hop});
    window.draw(hero);

    // ---------------- title ----------------
    sf::Text title(font);
    title.setString(winner.getName() + " WINS!");
    title.setCharacterSize(40);
    title.setStyle(sf::Text::Style::Bold);
    title.setFillColor(sf::Color(255, 205, 60));
    title.setOutlineThickness(3.f);
    title.setOutlineColor(sf::Color(70, 35, 10));
    drawCentered(title, cy - 30.f);

    sf::RectangleShape divider({cardW - 80.f, 2.f});
    divider.setOrigin({(cardW - 80.f) / 2.f, 1.f});
    divider.setPosition({cx, cy + 5.f});
    divider.setFillColor(sf::Color(255, 255, 255, 70));
    window.draw(divider);

    sf::Text standingsLabel(font);
    standingsLabel.setString("FINAL STANDINGS");
    standingsLabel.setCharacterSize(15);
    standingsLabel.setLetterSpacing(1.5f);
    standingsLabel.setFillColor(sf::Color(160, 160, 175));
    drawCentered(standingsLabel, cy + 28.f);

    // ---------------- standings (highest tile first) ----------------
    std::vector<std::size_t> order;

    for (std::size_t i = 0; i < players.size(); ++i)
    {
        order.push_back(i);
    }

    std::stable_sort(
        order.begin(),
        order.end(),
        [&](std::size_t a, std::size_t b)
        {
            return players[a]->getTile() > players[b]->getTile();
        }
    );

    for (std::size_t rank = 0; rank < order.size(); ++rank)
    {
        Player& pl = *players[order[rank]];

        float rowY = cy + 60.f + static_cast<float>(rank) * 36.f;

        sf::IntRect iconRect = pl.getIconRect();

        sf::Sprite icon(pl.getTexture());
        icon.setTextureRect(iconRect);
        icon.setOrigin({
            static_cast<float>(iconRect.size.x) / 2.f,
            static_cast<float>(iconRect.size.y) / 2.f
        });

        float iconScale =
            (iconRect.size.y > 0)
                ? 32.f / static_cast<float>(iconRect.size.y)
                : 1.f;

        icon.setScale({iconScale, iconScale});
        icon.setPosition({cx - 190.f, rowY + 14.f});
        window.draw(icon);

        sf::Text row(font);
        row.setString(
            std::to_string(rank + 1) + ".  " + pl.getName()
            + "   Tile " + std::to_string(pl.getTile())
        );
        row.setCharacterSize(22);
        row.setFillColor(
            rank == 0 ? sf::Color(255, 205, 60) : sf::Color::White
        );
        row.setPosition({cx - 155.f, rowY});
        window.draw(row);
    }

    // ---------------- play again ----------------
    sf::Text again(font);
    again.setString("Press R to Play Again");
    again.setCharacterSize(24);
    again.setStyle(sf::Text::Style::Bold);
    again.setFillColor(
        sf::Color(255, 205, 60, static_cast<std::uint8_t>(150 + pulse * 105))
    );
    drawCentered(again, cy + 228.f);
}
