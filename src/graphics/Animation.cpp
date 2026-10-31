#include "Animation.hpp"

Animation::Animation()
    : texture(),
      sprite(texture),
      frameDuration(0.125f),
      timer(0.f),
      currentFrame(0),
      looping(true),
      finished(false)
{
}

bool Animation::load(
    const std::string& filename,
    int frameWidth,
    int frameHeight,
    float fps,
    bool loop
)
{
    auto result = texture.loadFromFile(filename);

    if (!result)
        return false;

    frames.clear();

    looping = loop;
    finished = false;

    if (fps <= 0.f)
        fps = 8.f;

    frameDuration = 1.f / fps;

    sf::Vector2u size = texture.getSize();

    int columns =
        static_cast<int>(size.x) / frameWidth;

    int rows =
        static_cast<int>(size.y) / frameHeight;

    for (int y = 0; y < rows; ++y)
    {
        for (int x = 0; x < columns; ++x)
        {
            frames.emplace_back(
                sf::Vector2i(
                    x * frameWidth,
                    y * frameHeight
                ),
                sf::Vector2i(
                    frameWidth,
                    frameHeight
                )
            );
        }
    }

    currentFrame = 0;
    timer = 0.f;

    if (!frames.empty())
    {
        sprite.setTextureRect(frames[0]);
    }

    return !frames.empty();
}

void Animation::update(float dt)
{
    if (frames.empty() || finished)
        return;

    timer += dt;

    while (timer >= frameDuration)
    {
        timer -= frameDuration;

        ++currentFrame;

        if (currentFrame >= frames.size())
        {
            if (looping)
            {
                currentFrame = 0;
            }
            else
            {
                currentFrame =
                    frames.size() - 1;

                finished = true;
            }
        }

        sprite.setTextureRect(
            frames[currentFrame]
        );
    }
}

void Animation::play()
{
    finished = false;
}

void Animation::stop()
{
    finished = true;
}

void Animation::reset()
{
    timer = 0.f;
    currentFrame = 0;
    finished = false;

    if (!frames.empty())
    {
        sprite.setTextureRect(frames[0]);
    }
}

bool Animation::isFinished() const
{
    return finished;
}

void Animation::setPosition(
    sf::Vector2f position
)
{
    sprite.setPosition(position);
}

void Animation::move(
    sf::Vector2f offset
)
{
    sprite.move(offset);
}

void Animation::setScale(float scale)
{
    sprite.setScale({
        scale,
        scale
    });
}

void Animation::setOriginCenter()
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

void Animation::setOriginRatio(float xRatio, float yRatio)
{
    sf::FloatRect bounds =
        sprite.getLocalBounds();

    sprite.setOrigin({
        bounds.position.x +
            bounds.size.x * xRatio,

        bounds.position.y +
            bounds.size.y * yRatio
    });
}

sf::Vector2f Animation::getPosition() const
{
    return sprite.getPosition();
}

sf::FloatRect Animation::getGlobalBounds() const
{
    return sprite.getGlobalBounds();
}

const sf::Texture& Animation::getTexture() const
{
    return texture;
}

sf::IntRect Animation::getFrameRect(std::size_t index) const
{
    if (index < frames.size())
    {
        return frames[index];
    }

    return sf::IntRect();
}

void Animation::draw(
    sf::RenderWindow& window
)
{
    window.draw(sprite);
}
