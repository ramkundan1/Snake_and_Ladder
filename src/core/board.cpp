#include "board.hpp"
#include <algorithm>
#include <string>

Board::Board()
    : startLabel(font),
      finishLabel(font),
      boardSize(0.f),
      tileSize(0.f),
      boardPosition({0.f, 0.f})
{
    frame.setFillColor(sf::Color(10, 12, 28));
    frame.setOutlineThickness(4.f);
    frame.setOutlineColor(sf::Color(255, 205, 60));

    auto result = font.openFromFile("assets/font/gamefont.ttf");

    if (!result)
        return;

    for (int i = 0; i < 100; i++)
    {
        numbers.emplace_back(font);
        numbers[i].setCharacterSize(16);
        numbers[i].setFillColor(sf::Color(235, 235, 248));
        numbers[i].setOutlineThickness(2.f);
        numbers[i].setOutlineColor(sf::Color(10, 10, 25));
        numbers[i].setString(std::to_string(i + 1));
    }

    startLabel.setString("START");
    startLabel.setCharacterSize(12);
    startLabel.setStyle(sf::Text::Style::Bold);
    startLabel.setFillColor(sf::Color(170, 255, 190));
    startLabel.setOutlineThickness(1.5f);
    startLabel.setOutlineColor(sf::Color(10, 40, 20));

    finishLabel.setString("FINISH");
    finishLabel.setCharacterSize(12);
    finishLabel.setStyle(sf::Text::Style::Bold);
    finishLabel.setFillColor(sf::Color(255, 230, 130));
    finishLabel.setOutlineThickness(1.5f);
    finishLabel.setOutlineColor(sf::Color(60, 40, 5));
}

sf::Vector2f Board::calculateTilePosition(int tile) const
{
    tile--;

    int row = tile / 10;
    int col = tile % 10;

    if (row % 2 == 1)
        col = 9 - col;

    row = 9 - row;

    return {
        boardPosition.x + col * tileSize,
        boardPosition.y + row * tileSize
    };
}

void Board::resize(sf::Vector2u windowSize)
{
    const float uiWidth = 220.f;

    float availableWidth = windowSize.x - uiWidth;
    float availableHeight = windowSize.y;

    boardSize = std::min(availableWidth, availableHeight);
    tileSize = boardSize / 10.f;

    boardPosition.x = (availableWidth - boardSize) / 2.f;
    boardPosition.y = (availableHeight - boardSize) / 2.f;

    frame.setSize({boardSize + 10.f, boardSize + 10.f});
    frame.setPosition({boardPosition.x - 6.f, boardPosition.y - 6.f});

    for (int i = 1; i <= 100; i++)
    {
        sf::Vector2f p = calculateTilePosition(i);

        tiles[i - 1].setSize({
            tileSize - 2.f,
            tileSize - 2.f
        });

        tiles[i - 1].setPosition(p);

        tiles[i - 1].setOutlineThickness(-1.f);
        tiles[i - 1].setOutlineColor(sf::Color(20, 24, 48));

        if (i - 1 < static_cast<int>(numbers.size()))
        {
            numbers[i - 1].setPosition({
                p.x + 8.f,
                p.y + 5.f
            });
        }

        if (i == 1)
            tiles[i - 1].setFillColor(sf::Color(40, 120, 75));
        else if (i == 100)
            tiles[i - 1].setFillColor(sf::Color(185, 145, 40));
        else if (i % 2 == 0)
            tiles[i - 1].setFillColor(sf::Color(48, 58, 92));
        else
            tiles[i - 1].setFillColor(sf::Color(68, 80, 118));
    }

    sf::Vector2f p1 = calculateTilePosition(1);
    sf::Vector2f p100 = calculateTilePosition(100);

    startLabel.setPosition({p1.x + 8.f, p1.y + tileSize - 24.f});
    finishLabel.setPosition({p100.x + 8.f, p100.y + tileSize - 24.f});
}

void Board::draw(sf::RenderWindow& window)
{
    window.draw(frame);

    for (int i = 0; i < 100; i++)
    {
        window.draw(tiles[i]);

        if (i < static_cast<int>(numbers.size()))
        {
            window.draw(numbers[i]);
        }
    }

    window.draw(startLabel);
    window.draw(finishLabel);
}

sf::Vector2f Board::getTilePosition(int tile) const
{
    sf::Vector2f p = calculateTilePosition(tile);

    p.x += tileSize / 2.f;
    p.y += tileSize / 2.f;

    return p;
}

float Board::getTileSize() const
{
    return tileSize;
}
