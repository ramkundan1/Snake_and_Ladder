#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

class Board
{
private:
    sf::RectangleShape tiles[100];
    sf::Font font;
    std::vector<sf::Text> numbers;

    sf::Text startLabel;
    sf::Text finishLabel;
    sf::RectangleShape frame;

    float boardSize;
    float tileSize;
    sf::Vector2f boardPosition;

    sf::Vector2f calculateTilePosition(int tile) const;

public:
    Board();

    void resize(sf::Vector2u windowSize);
    void draw(sf::RenderWindow& window);

    sf::Vector2f getTilePosition(int tile) const;

    float getTileSize() const;
};
