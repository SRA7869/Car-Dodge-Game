#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <string>
#include <sstream>

const int WINDOW_WIDTH = 480;
const int WINDOW_HEIGHT = 720;
const int ROAD_LEFT = 80;
const int ROAD_RIGHT = 400;
const int ROAD_WIDTH = ROAD_RIGHT - ROAD_LEFT;
const int NUM_LANES = 3;
const float LANE_WIDTH = ROAD_WIDTH / (float)NUM_LANES;
const float CAR_SCALE = 0.55f;

float getLaneX(int lane) {
    return ROAD_LEFT + lane * LANE_WIDTH + LANE_WIDTH / 2.f;
}

struct Car {
    sf::Sprite sprite;
    int lane;
    float speed;
    bool active;
};

enum class GameState { Menu, Playing, GameOver };

int main() {
    srand((unsigned)time(nullptr));

    sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Car Dodging Game");
    window.setFramerateLimit(60);

    sf::Texture texWhite, texRed1, texRed2, texYellow1, texYellow2, texYellow3;
    texWhite.loadFromFile("assets/WhiteCar.png");
    texRed1.loadFromFile("assets/RedCar1.png");
    texRed2.loadFromFile("assets/RedCar2.png");
    texYellow1.loadFromFile("assets/YellowCar1.png");
    texYellow2.loadFromFile("assets/YellowCar2.png");
    texYellow3.loadFromFile("assets/YellowCar3.png");

    std::vector<sf::Texture*> enemyTextures = {&texRed1, &texRed2, &texYellow1, &texYellow2, &texYellow3};

    sf::Font font;
    bool fontLoaded = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
    if (!fontLoaded) font.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf");

    sf::Sprite playerSprite(texWhite);
    playerSprite.setOrigin(texWhite.getSize().x / 2.f, texWhite.getSize().y / 2.f);
    playerSprite.setScale(CAR_SCALE, CAR_SCALE);

    int playerLane = 1;
    float playerY = WINDOW_HEIGHT - 130.f;
    playerSprite.setPosition(getLaneX(playerLane), playerY);

    std::vector<Car> enemyCars;
    float spawnTimer = 0.f;
    float spawnInterval = 1.8f;
    float baseSpeed = 220.f;
    float score = 0.f;
    int speedLevel = 1;

    std::vector<float> roadMarkY = {0, 180, 360, 540};

    GameState state = GameState::Menu;

    sf::Text titleText, startText, scoreText, speedText, gameOverText, finalScoreText, restartText;

    auto setupText = [&](sf::Text& t, const std::string& s, unsigned sz, sf::Color c) {
        t.setFont(font);
        t.setString(s);
        t.setCharacterSize(sz);
        t.setFillColor(c);
    };

    setupText(titleText, "CAR DODGING GAME", 32, sf::Color::Yellow);
    titleText.setPosition(WINDOW_WIDTH/2.f - titleText.getLocalBounds().width/2.f, 220.f);

    setupText(startText, "Press ENTER to Start", 20, sf::Color::White);
    startText.setPosition(WINDOW_WIDTH/2.f - startText.getLocalBounds().width/2.f, 320.f);

    setupText(scoreText, "SCORE: 0", 22, sf::Color::White);
    setupText(speedText, "SPEED: 1", 22, sf::Color::White);

    setupText(gameOverText, "GAME OVER", 42, sf::Color::Red);
    gameOverText.setPosition(WINDOW_WIDTH/2.f - gameOverText.getLocalBounds().width/2.f, 240.f);

    setupText(finalScoreText, "", 26, sf::Color::Yellow);
    setupText(restartText, "Press ENTER to Restart", 20, sf::Color::White);
    restartText.setPosition(WINDOW_WIDTH/2.f - restartText.getLocalBounds().width/2.f, 370.f);

    sf::Clock clock;
    bool laneMoved = false;

    auto resetGame = [&]() {
        enemyCars.clear();
        playerLane = 1;
        playerSprite.setPosition(getLaneX(playerLane), playerY);
        spawnTimer = 0.f;
        spawnInterval = 1.8f;
        baseSpeed = 220.f;
        score = 0.f;
        speedLevel = 1;
    };

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (state == GameState::Menu && event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Return) {
                resetGame();
                state = GameState::Playing;
            }
            if (state == GameState::GameOver && event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Return) {
                resetGame();
                state = GameState::Playing;
            }
        }

        if (state == GameState::Playing) {
            if (!laneMoved) {
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::A)) {
                    if (playerLane > 0) playerLane--;
                    laneMoved = true;
                }
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::D)) {
                    if (playerLane < NUM_LANES - 1) playerLane++;
                    laneMoved = true;
                }
            }
            if (!sf::Keyboard::isKeyPressed(sf::Keyboard::Left) && !sf::Keyboard::isKeyPressed(sf::Keyboard::A) &&
                !sf::Keyboard::isKeyPressed(sf::Keyboard::Right) && !sf::Keyboard::isKeyPressed(sf::Keyboard::D)) {
                laneMoved = false;
            }

            playerSprite.setPosition(getLaneX(playerLane), playerY);

            score += dt * 10.f;
            speedLevel = 1 + (int)(score / 100);
            float currentSpeed = baseSpeed + (speedLevel - 1) * 40.f;
            if (speedLevel > 1) spawnInterval = std::max(0.7f, 1.8f - (speedLevel - 1) * 0.15f);

            for (float& y : roadMarkY) {
                y += currentSpeed * dt;
                if (y > WINDOW_HEIGHT) y -= WINDOW_HEIGHT;
            }

            spawnTimer += dt;
            if (spawnTimer >= spawnInterval) {
                spawnTimer = 0.f;
                int lane = rand() % NUM_LANES;
                sf::Texture* tex = enemyTextures[rand() % enemyTextures.size()];
                Car c;
                c.sprite.setTexture(*tex);
                c.sprite.setOrigin(tex->getSize().x / 2.f, tex->getSize().y / 2.f);
                c.sprite.setScale(CAR_SCALE, CAR_SCALE);
                c.lane = lane;
                c.speed = currentSpeed + (rand() % 60 - 30);
                c.active = true;
                c.sprite.setPosition(getLaneX(lane), -80.f);
                enemyCars.push_back(c);
            }

            for (auto& c : enemyCars) {
                c.sprite.move(0, c.speed * dt);
                if (c.sprite.getPosition().y > WINDOW_HEIGHT + 100) c.active = false;
            }

            sf::FloatRect playerBounds = playerSprite.getGlobalBounds();
            playerBounds.left += 10; playerBounds.top += 10;
            playerBounds.width -= 20; playerBounds.height -= 20;

            for (auto& c : enemyCars) {
                if (!c.active) continue;
                sf::FloatRect eb = c.sprite.getGlobalBounds();
                eb.left += 10; eb.top += 10;
                eb.width -= 20; eb.height -= 20;
                if (playerBounds.intersects(eb)) {
                    state = GameState::GameOver;
                }
            }

            enemyCars.erase(std::remove_if(enemyCars.begin(), enemyCars.end(),
                [](const Car& c){ return !c.active; }), enemyCars.end());

            std::ostringstream ss1, ss2;
            ss1 << "SCORE: " << (int)score;
            ss2 << "SPEED: " << speedLevel;
            scoreText.setString(ss1.str());
            speedText.setString(ss2.str());
            scoreText.setPosition(ROAD_LEFT + 10.f, 10.f);
            speedText.setPosition(ROAD_RIGHT - speedText.getLocalBounds().width - 10.f, 10.f);
        }

        window.clear(sf::Color(20, 20, 20));

        if (state == GameState::Menu) {
            window.draw(titleText);
            window.draw(startText);
        } else {
            sf::RectangleShape road(sf::Vector2f(ROAD_WIDTH, WINDOW_HEIGHT));
            road.setPosition(ROAD_LEFT, 0);
            road.setFillColor(sf::Color(50, 50, 50));
            window.draw(road);

            for (float y : roadMarkY) {
                sf::RectangleShape mark(sf::Vector2f(8, 60));
                mark.setFillColor(sf::Color::White);
                mark.setPosition(ROAD_LEFT + LANE_WIDTH - 4.f, y);
                window.draw(mark);
                mark.setPosition(ROAD_LEFT + 2 * LANE_WIDTH - 4.f, y);
                window.draw(mark);
            }

            for (auto& c : enemyCars) window.draw(c.sprite);
            window.draw(playerSprite);
            window.draw(scoreText);
            window.draw(speedText);

            if (state == GameState::GameOver) {
                sf::RectangleShape overlay(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
                overlay.setFillColor(sf::Color(0, 0, 0, 150));
                window.draw(overlay);
                window.draw(gameOverText);
                std::ostringstream fs;
                fs << "Final Score: " << (int)score;
                finalScoreText.setString(fs.str());
                finalScoreText.setPosition(WINDOW_WIDTH/2.f - finalScoreText.getLocalBounds().width/2.f, 310.f);
                window.draw(finalScoreText);
                window.draw(restartText);
            }
        }

        window.display();
    }

    return 0;
}
