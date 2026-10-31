#include <SFML/Graphics.hpp>
#include <fpsdisplay.hpp>

#include <algorithm>
#include <optional>

#include "core/game.hpp"

class MainWindow
{
private:

    sf::RenderWindow window;
    sf::Clock clock;

    Game game;

    FpsDisplay fps;

    // Re-fit the drawing area and the game layout to the window's
    // current size. Without this, dragging the window bigger just
    // stretches everything.
    void fitToWindow()
    {
        sf::Vector2u size = window.getSize();

        window.setView(
            sf::View(
                sf::FloatRect(
                    {0.f, 0.f},
                    {
                        static_cast<float>(size.x),
                        static_cast<float>(size.y)
                    }
                )
            )
        );

        game.resize(size);
    }

public:

    MainWindow()
    {
        // 4x anti-aliasing makes circles, glows and rings smooth.
        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;

        window.create(
            sf::VideoMode({1280, 720}),
            "Snake & Ladder",
            sf::Style::Default,
            sf::State::Windowed,
            settings
        );

        // Smaller than this and the board + side card stop fitting.
        window.setMinimumSize(sf::Vector2u(960, 600));

        // vsync matches the monitor's refresh rate: smooth, and it
        // stops the laptop running the GPU at 240 FPS for nothing.
        window.setVerticalSyncEnabled(true);

        // Window / Dock icon. Optional: if the file is missing the
        // game just keeps the default icon.
        sf::Image icon;

        if (icon.loadFromFile("assets/sprites/icon.png"))
        {
            window.setIcon(icon.getSize(), icon.getPixelsPtr());
        }

        fitToWindow();
    }

    void run()
    {
        while (window.isOpen())
        {
            while (const std::optional event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                {
                    window.close();
                }
                else if (event->is<sf::Event::Resized>())
                {
                    fitToWindow();
                }

                game.handleEvent(*event);
            }

            // Cap dt so dragging/holding the window (which pauses
            // the loop) can't make players teleport afterwards.
            float dt = std::min(clock.restart().asSeconds(), 0.05f);

            game.update(dt);

            window.clear();

            game.draw(window);

            fps.update(dt, window);

            window.display();
        }
    }
};

int main()
{
    MainWindow app;

    app.run();
}
