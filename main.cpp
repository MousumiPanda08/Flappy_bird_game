#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <algorithm>

using namespace sf;
using namespace std;

const int WIDTH = 800;
const int HEIGHT = 600;

// Game States
enum GameState {
    START,
    PLAYING,
    PAUSED
};

int main() {
    RenderWindow window(VideoMode(WIDTH, HEIGHT), "Flappy Bird");
    window.setFramerateLimit(60);
    srand(time(0));

    // AUDIO
    SoundBuffer jumpBuf, startBuf, overBuf;
    if (!jumpBuf.loadFromFile("Assets/jump.wav")) return -1;
    if (!startBuf.loadFromFile("Assets/game_start.wav")) return -1;
    if (!overBuf.loadFromFile("Assets/game_over.wav")) return -1;

    Sound jumpSound(jumpBuf);
    Sound startSound(startBuf);
    Sound overSound(overBuf);

    // BACKGROUND
    Texture bgTex;
    if (!bgTex.loadFromFile("Assets/background.png")) return -1;
    
    Sprite background(bgTex);
    
    background.setScale(
        (float)WIDTH / bgTex.getSize().x, 
        (float)HEIGHT / bgTex.getSize().y
    );

    // BIRD
    Texture birdTex;
    if (!birdTex.loadFromFile("Assets/bird.png")) return -1;
    
    Sprite bird(birdTex);
    bird.setScale(0.2f, 0.2f);
    bird.setPosition(100, 300);

    float velocity = 0;
    const float GRAVITY = 600.f;
    const float JUMP = -300.f;
    float GAP = 170.f;

    // PIPE
    Texture capTex, bodyTex;
    if (!capTex.loadFromFile("Assets/pipe_cap.png")) return -1;
    if (!bodyTex.loadFromFile("Assets/pipe_body.png")) return -1;

    struct Pipe {
        float x;
        float gapY;
        bool passed = false;
    };

    vector<Pipe> pipes;
    Clock clock;
    float spawnTimer = 0;

    // GAME STATE AND SCORES
    GameState gameState = START; 
    
    int score = 0, highScore = 0;
    ifstream in("highscore.txt");
    if (in.is_open()) { 
        in >> highScore; 
        in.close(); 
    }

    Font font;
    if (!font.loadFromFile("Assets/KOMIKAP_.ttf")) return -1;
    
    //Texts
    Text scoreText("Score: 0", font, 28); 
    scoreText.setPosition(10, 10);
    scoreText.setOutlineColor(Color::Black);
    scoreText.setOutlineThickness(2.f);
    
    Text highText("High Score: " + to_string(highScore), font, 28); 
    highText.setPosition(500, 10);
    highText.setOutlineColor(Color::Black);
    highText.setOutlineThickness(2.f);

    // Messages
    Text startText("Press ENTER to Play\nPress SPACE to Jump\nPress ESC to Quit", font, 36);
    startText.setFillColor(Color::White);
    startText.setOutlineColor(Color::Black);
    startText.setOutlineThickness(3.f);
    FloatRect startBounds = startText.getLocalBounds();
    startText.setOrigin(startBounds.width / 2, startBounds.height / 2);
    startText.setPosition(WIDTH / 2, HEIGHT / 2);

    Text pauseText("PAUSED\nPress ENTER to Resume", font, 40);
    pauseText.setFillColor(Color::Yellow);
    pauseText.setOutlineColor(Color::Black);
    pauseText.setOutlineThickness(3.f);
    FloatRect pauseBounds = pauseText.getLocalBounds();
    pauseText.setOrigin(pauseBounds.width / 2, pauseBounds.height / 2);
    pauseText.setPosition(WIDTH / 2, HEIGHT / 2);

    // MAIN GAME LOOP
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        // EVENTS
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) window.close();
            
            if (event.type == Event::KeyPressed) {
                // ESC to close game anytime
                if (event.key.code == Keyboard::Escape) {
                    window.close();
                }
                
                // ENTER for Start / Pause / Resume
                if (event.key.code == Keyboard::Enter) {
                    if (gameState == START) {
                        gameState = PLAYING;
                        clock.restart();
                        startSound.play();
                    } 
                    else if (gameState == PLAYING) {
                        gameState = PAUSED;
                    } 
                    else if (gameState == PAUSED) {
                        gameState = PLAYING;
                        clock.restart();
                    }
                }
                
                // SPACE to jump
                if (event.key.code == Keyboard::Space) {
                    if (gameState == PLAYING) {
                        velocity = JUMP;
                        jumpSound.play();
                    }
                }
            }
        }

        // PLAYING STATE
        if (gameState == PLAYING) {
            
            // Bird Physics
            velocity += GRAVITY * dt;
            bird.move(0, velocity * dt);

            // Spawn Pipes
            spawnTimer += dt;
            if (spawnTimer > 1.5f) {
                Pipe p;
                p.x = WIDTH;
                p.gapY = rand() % (HEIGHT - 250) + 125;
                pipes.push_back(p);
                spawnTimer = 0;
            }

            // Update Pipes
            float scale = 1.5f; 
            float capWidth = capTex.getSize().x * scale;

            for (auto& p : pipes) {
                p.x -= 200 * dt;

                // Score Logic
                if (!p.passed && p.x + capWidth < bird.getPosition().x) {
                    score++;
                    p.passed = true;
                }
            }

            // Remove off-screen pipes
            pipes.erase(remove_if(pipes.begin(), pipes.end(), [](Pipe& p) { return p.x < -150; }), pipes.end());

            // Collision Detection Setup
            FloatRect bRect = bird.getGlobalBounds();
            bool hit = false;

            // Check boundaries (Hit floor or ceiling)
            if (bird.getPosition().y > HEIGHT || bird.getPosition().y < 0) {
                hit = true;
            }

            // Check pipe collisions
            float capHeight = capTex.getSize().y * scale;
            float bodyWidth = bodyTex.getSize().x * scale;
            float bodyOffsetX = (capWidth - bodyWidth) / 2.0f;

            for (auto& p : pipes) {
                float gapTop = p.gapY - GAP / 2;
                float gapBottom = p.gapY + GAP / 2;

                FloatRect topBodyRect(p.x + bodyOffsetX, 0, bodyWidth, gapTop - capHeight);
                FloatRect topCapRect(p.x, gapTop - capHeight, capWidth, capHeight);
                FloatRect bottomCapRect(p.x, gapBottom, capWidth, capHeight);
                FloatRect bottomBodyRect(p.x + bodyOffsetX, gapBottom + capHeight, bodyWidth, HEIGHT - (gapBottom + capHeight));

                if (bRect.intersects(topBodyRect) || bRect.intersects(topCapRect) ||
                    bRect.intersects(bottomBodyRect) || bRect.intersects(bottomCapRect)) {
                    hit = true;
                    break;
                }
            }

            // Handle Game Over
            if (hit) {
                overSound.play();
                
                if (score > highScore) {
                    highScore = score;
                    ofstream out("highscore.txt"); 
                    out << highScore;
                }
                score = 0; 
                pipes.clear(); 
                bird.setPosition(100, 300); 
                velocity = 0;
                gameState = START; 
            }
        }

        
        window.clear();

        // 1. Draw Background First!
        window.draw(background);

        // 2. Draw Pipes
        float scale = 1.5f; 
        float capWidth = capTex.getSize().x * scale;
        float capHeight = capTex.getSize().y * scale;
        float bodyWidth = bodyTex.getSize().x * scale;
        float bodyOffsetX = (capWidth - bodyWidth) / 2.0f; 

        for (auto& p : pipes) {
            float gapTop = p.gapY - GAP / 2;
            float gapBottom = p.gapY + GAP / 2;

            RectangleShape topBody(Vector2f(bodyWidth, gapTop - capHeight));
            topBody.setTexture(&bodyTex);
            topBody.setPosition(p.x + bodyOffsetX, 0);

            Sprite topCap(capTex);
            topCap.setScale(scale, -scale); 
            topCap.setPosition(p.x, gapTop);

            Sprite bottomCap(capTex);
            bottomCap.setScale(scale, scale);
            bottomCap.setPosition(p.x, gapBottom);

            RectangleShape bottomBody(Vector2f(bodyWidth, HEIGHT - (gapBottom + capHeight)));
            bottomBody.setTexture(&bodyTex);
            bottomBody.setPosition(p.x + bodyOffsetX, gapBottom + capHeight);

            window.draw(topBody);
            window.draw(topCap);
            window.draw(bottomCap);
            window.draw(bottomBody);
        }

        // 3. Draw bird and scores
        window.draw(bird);
        scoreText.setString("Score: " + to_string(score));
        highText.setString("High Score: " + to_string(highScore));
        window.draw(scoreText);
        window.draw(highText);

        // 
        if (gameState == START) {
            window.draw(startText);
        } 
        else if (gameState == PAUSED) {
            window.draw(pauseText);
        }

        window.display();
    }
    
    return 0;
}
