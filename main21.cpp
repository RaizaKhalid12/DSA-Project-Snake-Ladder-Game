#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>
#include <ctime>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>

using namespace std;
using namespace sf;

// Board settings
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 800;
const int GRID_SIZE = 10;
const int TILE_SIZE = 60;

// Color Definitions (add these at the top of your code for easy reference)
const Color YELLOWISH_ORANGE(255, 180, 50);   // #FFB432
const Color LILAC(206, 162, 253);             // #CEA2FD

// Game constants
const int nodeNo = 100;
const int SIZE = 131;

// Game structures
struct Node {
    int name;
    Node* next;
};
// Game states
enum GameState {
    MAIN_MENU,      // Showing the main menu
    PLAYER_SETUP,   // Player name input screen
    GAME_PLAY,      // Game is being played
    GAME_OVER       // Game ended (showing winner)
};

struct JumpHashTable {
    int startArray[SIZE];
    int endArray[SIZE];

    JumpHashTable() {
        for (int i = 0; i < SIZE; i++) {
            startArray[i] = -1;
            endArray[i] = -1;
        }
    }

    void insert(int start, int end) {
        int index = start % SIZE;
        startArray[index] = start;
        endArray[index] = end;
    }

    int find(int start) {
        int index = start % SIZE;
        if (startArray[index] == start) {
            return endArray[index];
        }
        return -1;
    }
};

struct LinkedList {
    Node* head = NULL;

    void insert(int name) {
        Node* newNode = new Node();
        newNode->name = name;
        newNode->next = NULL;

        if (!head) {
            head = newNode;
            return;
        }

        Node* temp = head;
        while (temp->next) temp = temp->next;
        temp->next = newNode;
    }
};

struct Graph {
    LinkedList array[nodeNo];
    JumpHashTable jump;

    void addJump(int start, int end) {
        jump.insert(start, end);
    }

    void makeConnections() {
        for (int i = 0; i < nodeNo; i++) {
            array[i].insert(i);
            for (int dice = 1; dice <= 6; dice++) {
                int next = i + dice;
                if (next >= nodeNo) continue;

                int final = jump.find(next);
                if (final == -1) final = next;
                array[i].insert(final);
            }
        }
    }

    int move(int current, int roll) {
        Node* temp = array[current].head->next;
        int steps = 1;
        while (temp && steps < roll) {
            temp = temp->next;
            steps++;
        }
        return temp ? temp->name : current;
    }
};

struct Player {
    int id;
    string name;
    int position = 0;
    Color color;
    Sprite sprite;
    float animationProgress = 0.0f;
    Vector2f animationStart;
    Vector2f animationEnd;
    bool isAnimating = false;

    Player() {}
    Player(int _id, const string& _name, Color _color) : id(_id), name(_name), color(_color) {}

    void startAnimation(Vector2f start, Vector2f end) {
        animationStart = start;
        animationEnd = end;
        animationProgress = 0.0f;
        isAnimating = true;
    }

    void updateAnimation(float deltaTime) {
        if (!isAnimating) return;
        
        animationProgress += deltaTime * 2.0f; // Animation speed
        if (animationProgress >= 1.0f) {
            animationProgress = 1.0f;
            isAnimating = false;
        }
        
        // Update sprite position with easing
        float easedProgress = 0.5f * (1.0f - cos(animationProgress * 3.14159f));
        Vector2f currentPos = animationStart + (animationEnd - animationStart) * easedProgress;
        sprite.setPosition(currentPos);
    }
};

class Computer : public Player {
public:
    Computer(int id, const string& name, Color color) : Player(id, name, color) {}
};

// Enhanced GUI Elements
struct GameUI {
    // Fonts
    Font mainFont;
    Font titleFont;
    Font fancyFont;
    
    //Celebration
    CircleShape celebrationParticles[20];
    Clock celebrationClock;

    // Textures
    Texture boardTexture;
    Texture playerTextures[4];
    Texture diceTextures[6];
    Texture buttonTextures[3];
    Texture backgroundTexture;
    Texture welcomeTexture;


    // Sprites
    Sprite boardSprite;
    Sprite backgroundSprite;
    Sprite welcomeSprite;

    //Win Screen
    RectangleShape gameOverPanel;
    Text gameOverText;
    Text winnerText;
    RectangleShape playAgainButton;
    Text playAgainButtonText;
    
    // Audio
    SoundBuffer diceSoundBuffer;
    SoundBuffer winSoundBuffer;
    SoundBuffer clickSoundBuffer;
    SoundBuffer ladderSoundBuffer;
    SoundBuffer snakeSoundBuffer;

    Sound diceSound;
    Sound jumpSound;
    Sound winSound;
    Sound clickSound;

    Sound ladderSound;
    Sound snakeSound;
    
    // UI Elements
    Text titleText;
    Text statusText;
    Text player1Text;
    Text player2Text;
    RectangleShape rollButton;
    Text rollButtonText;
    RectangleShape menuButton;
    Text menuButtonText;
    RectangleShape inputBox;
    Text inputText;
    string inputString;
    bool inputActive = false;
    
    // Dice animation
    Sprite diceSprite;
    Clock diceAnimationClock;
    bool isDiceRolling = false;
    int finalDiceValue = 0;
    
    // Menu buttons
    RectangleShape pvpButton;
    Text pvpButtonText;
    RectangleShape pvcButton;
    Text pvcButtonText;
    
    // Name input screen
    RectangleShape nameInputPanel;
    Text nameInputTitle;
    Text player1Label;
    RectangleShape player1InputBox;
    Text player1InputText;
    string player1Name;
    bool player1InputActive = false;
    
    RectangleShape startGameButton;
    Text startGameButtonText;

    Text player2Label;
    RectangleShape player2InputBox;
    Text player2InputText;
    string player2Name;
    bool player2InputActive = false;
    
    // Game stats
    struct GameStats {
        int rolls[6] = {0};
        int snakesHit = 0;
        int laddersHit = 0;
        
        void addRoll(int value) {
            rolls[value-1]++;
        }
    } stats;

    void loadAssets() {
        // Load fonts
        if (!mainFont.loadFromFile("assets/fonts/OpenSans-Regular.ttf")) {
            // Fallback
            mainFont.loadFromFile("arial.ttf");
        }
        if (!titleFont.loadFromFile("assets/fonts/OpenSans-Bold.ttf")) {
            titleFont = mainFont;
        }
        if (!fancyFont.loadFromFile("assets/fonts/OpenSans-Bold.ttf")) {
            fancyFont = titleFont;
        }
        
        // Load textures
        if (!boardTexture.loadFromFile("assets/images/board.png")) {
            // Create a simple board as fallback
            boardTexture.create(600, 600);
        }
        boardSprite.setTexture(boardTexture);
        boardSprite.setPosition(100, 100);
        
        // Load welcome background
        if (!welcomeTexture.loadFromFile("assets/images/welcome_bg.jpg")) {
            // Create gradient background as fallback
            Image img;
            img.create(WINDOW_WIDTH, WINDOW_HEIGHT);
            for (int y = 0; y < WINDOW_HEIGHT; y++) {
                for (int x = 0; x < WINDOW_WIDTH; x++) {
                    float ratio = (float)y / WINDOW_HEIGHT;
                    img.setPixel(x, y, Color(50 + ratio * 50, 100 + ratio * 100, 200 + ratio * 50));
                }
            }
            welcomeTexture.loadFromImage(img);
        }
        welcomeSprite.setTexture(welcomeTexture);
        
        // Load player textures (fallback to colored circles)
        for (int i = 0; i < 4; i++) {
            if (!playerTextures[i].loadFromFile("assets/images/player" + to_string(i+1) + ".png")) {
                // Create colored circle as fallback
                Image img;
                img.create(64, 64, Color::Transparent);
                Color colors[] = {Color::Red, Color::Blue, Color::Green, Color::Yellow};
                for (unsigned x = 0; x < 64; x++) {
                    for (unsigned y = 0; y < 64; y++) {
                        float dist = sqrt(pow(x-32, 2) + pow(y-32, 2));
                        if (dist <= 30) img.setPixel(x, y, colors[i]);
                    }
                }
                playerTextures[i].loadFromImage(img);
            }
        }
        
        // Load dice textures
        for (int i = 0; i < 6; i++) {
            if (!diceTextures[i].loadFromFile("assets/images/dice" + to_string(i+1) + ".png")) {
                // Create simple dice as fallback
                Image img;
                img.create(50, 50, Color::White);
                // Add dots based on dice value
                // (Implementation omitted for brevity)
                diceTextures[i].loadFromImage(img);
            }
        }
        
        // Load sounds
        if (!diceSoundBuffer.loadFromFile("assets/sounds/dice.wav")) {
            // Create beep sound as fallback
        }
        diceSound.setBuffer(diceSoundBuffer);
        
        if (!ladderSoundBuffer.loadFromFile("assets/sounds/ladder_sound.wav")) {
            // Fallback beep if file missing
        }
        ladderSound.setBuffer(ladderSoundBuffer);
        
        if (!snakeSoundBuffer.loadFromFile("assets/sounds/snake_sound.wav")) {
            // Fallback beep if file missing
        }
        snakeSound.setBuffer(snakeSoundBuffer);
        
        if (!winSoundBuffer.loadFromFile("assets/sounds/win.wav")) {
            // Create beep sound as fallback
        }
        winSound.setBuffer(winSoundBuffer);
        
        if (!clickSoundBuffer.loadFromFile("assets/sounds/click.wav")) {
            // Create beep sound as fallback
        }
        clickSound.setBuffer(clickSoundBuffer);
    }

    void setupUI() {
        // Title text
        titleText.setFont(fancyFont);
        titleText.setString("THE HISS TRIAL");
        titleText.setCharacterSize(60);
        titleText.setFillColor(Color(255, 215, 0)); // Gold color
        titleText.setOutlineThickness(2);
        titleText.setOutlineColor(Color::Black);
        titleText.setPosition(WINDOW_WIDTH/2 - titleText.getLocalBounds().width/2, 50);
        
        // Status text
        statusText.setFont(mainFont);
        statusText.setCharacterSize(24);
        statusText.setFillColor(Color::Green);
        statusText.setPosition(20, WINDOW_HEIGHT - 80);
        
        // Player info texts
        player1Text.setFont(mainFont);
        player1Text.setCharacterSize(20);
        player1Text.setFillColor(Color::Blue);
        player1Text.setPosition(20, WINDOW_HEIGHT - 120);
        player2Text.setFont(mainFont);
        player2Text.setCharacterSize(20);
        player2Text.setFillColor(Color::Red);
        player2Text.setPosition(WINDOW_WIDTH - 200, WINDOW_HEIGHT - 120);
        
        player2InputBox.setSize(Vector2f(400, 40));
        player2InputBox.setFillColor(Color::White);
        player2InputBox.setOutlineThickness(2);
        player2InputBox.setOutlineColor(Color(200, 200, 200));
        player2InputBox.setPosition(WINDOW_WIDTH/2 - 200, WINDOW_HEIGHT/2 + 50);

        player2InputText.setFont(mainFont);
        player2InputText.setCharacterSize(24);
        player2InputText.setFillColor(Color::Black);
        player2InputText.setPosition(WINDOW_WIDTH/2 - 190, WINDOW_HEIGHT/2 + 55);
        
        // Roll button
        rollButton.setSize(Vector2f(150, 50));
        rollButton.setFillColor(Color(100, 200, 100, 200));
        rollButton.setOutlineThickness(2);
        rollButton.setOutlineColor(Color::White);
        rollButton.setPosition(WINDOW_WIDTH/2 - 170, WINDOW_HEIGHT - 80);
        
        rollButtonText.setFont(mainFont);
        rollButtonText.setString("Roll Dice");
        rollButtonText.setCharacterSize(20);
        rollButtonText.setFillColor(Color::White);
        rollButtonText.setPosition(rollButton.getPosition().x + 30, rollButton.getPosition().y + 12);
        
        // Menu button
        menuButton.setSize(Vector2f(150, 50));
        menuButton.setFillColor(Color(230, 100, 140, 220));
        menuButton.setOutlineThickness(2);
        menuButton.setOutlineColor(Color::White);
        menuButton.setPosition(WINDOW_WIDTH/2 + 20, WINDOW_HEIGHT - 80);

        menuButtonText.setFont(mainFont);
        menuButtonText.setString("Menu");
        menuButtonText.setCharacterSize(20);
        menuButtonText.setFillColor(Color::White);
        menuButtonText.setPosition(
            menuButton.getPosition().x + 50,
            menuButton.getPosition().y + 12
        );

        // Initialize celebration particles
        for (int i = 0; i < 20; i++) {
            celebrationParticles[i].setRadius(rand() % 10 + 5);
            celebrationParticles[i].setFillColor(Color(
                rand() % 255, rand() % 255, rand() % 255
            ));
        }
        
        // Dice sprite setup
        diceSprite.setTexture(diceTextures[0]);
        diceSprite.setPosition(WINDOW_WIDTH - 100, WINDOW_HEIGHT - 80);
        
        // PvP Button - Made larger
        pvpButton.setSize(Vector2f(350, 80));
        pvpButton.setFillColor(Color(100, 200, 250, 230));
        pvpButton.setOutlineThickness(3);
        pvpButton.setOutlineColor(Color::White);
        pvpButton.setPosition(WINDOW_WIDTH/2 - 175, 250);

        pvpButtonText.setFont(fancyFont);
        pvpButtonText.setString("PLAYER VS PLAYER");
        pvpButtonText.setCharacterSize(30);
        pvpButtonText.setFillColor(Color::White);
        pvpButtonText.setPosition(
            pvpButton.getPosition().x + (pvpButton.getSize().x - pvpButtonText.getLocalBounds().width)/2,
            pvpButton.getPosition().y + 20
        );

        // PvC Button - Made larger
        pvcButton.setSize(Vector2f(350, 80));
        pvcButton.setFillColor(Color(250, 150, 100, 230));
        pvcButton.setOutlineThickness(3);
        pvcButton.setOutlineColor(Color::White);
        pvcButton.setPosition(WINDOW_WIDTH/2 - 175, 350);

        pvcButtonText.setFont(fancyFont);
        pvcButtonText.setString("PLAYER VS COMPUTER");
        pvcButtonText.setCharacterSize(30);
        pvcButtonText.setFillColor(Color::White);
        pvcButtonText.setPosition(
            pvcButton.getPosition().x + (pvcButton.getSize().x - pvcButtonText.getLocalBounds().width)/2,
            pvcButton.getPosition().y + 20
        );

        // Game over panel
        gameOverPanel.setSize(Vector2f(500, 300));
        gameOverPanel.setFillColor(Color(50, 50, 100, 220));
        gameOverPanel.setOutlineThickness(4);
        gameOverPanel.setOutlineColor(Color::White);
        gameOverPanel.setPosition(WINDOW_WIDTH/2 - 250, WINDOW_HEIGHT/2 - 150);

        gameOverText.setFont(fancyFont);
        gameOverText.setString("GAME OVER!");
        gameOverText.setCharacterSize(48);
        gameOverText.setFillColor(Color::White);
        gameOverText.setPosition(WINDOW_WIDTH/2 - gameOverText.getLocalBounds().width/2, WINDOW_HEIGHT/2 - 120);

        winnerText.setFont(fancyFont);
        winnerText.setCharacterSize(36);
        winnerText.setFillColor(Color::Yellow);
        winnerText.setPosition(WINDOW_WIDTH/2, WINDOW_HEIGHT/2 - 50);

        playAgainButton.setSize(Vector2f(200, 60));
        playAgainButton.setFillColor(Color(100, 200, 100, 200));
        playAgainButton.setOutlineThickness(2);
        playAgainButton.setOutlineColor(Color::White);
        playAgainButton.setPosition(WINDOW_WIDTH/2 - 100, WINDOW_HEIGHT/2 + 30);

        playAgainButtonText.setFont(mainFont);
        playAgainButtonText.setString("Play Again");
        playAgainButtonText.setCharacterSize(24);
        playAgainButtonText.setFillColor(Color::White);
        playAgainButtonText.setPosition(
            playAgainButton.getPosition().x + 50, 
            playAgainButton.getPosition().y + 15
        );
        
        // Name input panel
        nameInputPanel.setSize(Vector2f(500, 300));
        nameInputPanel.setFillColor(Color(50, 50, 100, 220));
        nameInputPanel.setOutlineThickness(4);
        nameInputPanel.setOutlineColor(Color::White);
        nameInputPanel.setPosition(WINDOW_WIDTH/2 - 250, WINDOW_HEIGHT/2 - 150);
        
        nameInputTitle.setFont(fancyFont);
        nameInputTitle.setString("ENTER PLAYER NAME");
        nameInputTitle.setCharacterSize(36);
        nameInputTitle.setFillColor(Color::White);
        nameInputTitle.setPosition(WINDOW_WIDTH/2 - nameInputTitle.getLocalBounds().width/2, WINDOW_HEIGHT/2 - 130);
        
        player1Label.setFont(mainFont);
        player1Label.setString("Player Name:");
        player1Label.setCharacterSize(24);
        player1Label.setFillColor(Color::White);
        player1Label.setPosition(WINDOW_WIDTH/2 - 200, WINDOW_HEIGHT/2 - 70);
        
        player1InputBox.setSize(Vector2f(400, 40));
        player1InputBox.setFillColor(Color::White);
        player1InputBox.setOutlineThickness(2);
        player1InputBox.setOutlineColor(Color(100, 100, 255));
        player1InputBox.setPosition(WINDOW_WIDTH/2 - 200, WINDOW_HEIGHT/2 - 30);
        
        player1InputText.setFont(mainFont);
        player1InputText.setCharacterSize(24);
        player1InputText.setFillColor(Color::Black);
        player1InputText.setPosition(WINDOW_WIDTH/2 - 190, WINDOW_HEIGHT/2 - 25);
        
        startGameButton.setSize(Vector2f(200, 60));
        startGameButton.setFillColor(Color(100, 200, 100, 200));
        startGameButton.setOutlineThickness(2);
        startGameButton.setOutlineColor(Color::White);
        startGameButton.setPosition(WINDOW_WIDTH/2 - 100, WINDOW_HEIGHT/2 + 100);

        startGameButtonText.setFont(fancyFont);
        startGameButtonText.setString("START GAME");
        startGameButtonText.setCharacterSize(24);
        startGameButtonText.setFillColor(Color::White);
        startGameButtonText.setPosition(
            startGameButton.getPosition().x + 30, 
            startGameButton.getPosition().y + 15
        );
    }
    
    void startDiceRoll() {
        isDiceRolling = true;
        diceAnimationClock.restart();
        diceSound.play();
    }
    
    void updateDiceAnimation() {
        if (!isDiceRolling) return;
        
        Time elapsed = diceAnimationClock.getElapsedTime();
        if (elapsed.asSeconds() < 1.0f) {
            // Fast animation during roll
            int frame = static_cast<int>(elapsed.asSeconds() * 20) % 6;
            diceSprite.setTexture(diceTextures[frame]);
        } else {
            // Final value
            isDiceRolling = false;
            diceSprite.setTexture(diceTextures[finalDiceValue - 1]);
        }
    }
};

// Helper functions
Vector2f getTilePosition(int tileNum) {
    tileNum--; // Convert to 0-based for calculation
    int row = tileNum / GRID_SIZE;
    int col = tileNum % GRID_SIZE;
    if (row % 2 == 1)
        col = GRID_SIZE - 1 - col;
    return Vector2f(col * TILE_SIZE + 120, (GRID_SIZE - 1 - row) * TILE_SIZE + 120);
}

void drawPlayers(RenderWindow& window, Player& p1, Player& p2) {
    if (p1.isAnimating) {
        p1.updateAnimation(0.016f); // Assuming 60fps
    }
    window.draw(p1.sprite);
    
    if (p2.isAnimating) {
        p2.updateAnimation(0.016f);
    }
    window.draw(p2.sprite);
}

void animateMovement(Player& movingPlayer, Player& otherPlayer, int targetPos, Graph& g, RenderWindow& window, GameUI& ui, int diceValue) {
    Vector2f startPos = getTilePosition(movingPlayer.position);
    Vector2f endPos = getTilePosition(targetPos);
    
    // Check for jumps (snakes/ladders) at the target position
    int jumpEnd = g.jump.find(targetPos);
    bool hasJump = (jumpEnd != -1);

        if (hasJump) {
        // Play different sound based on jump direction
        if (jumpEnd > targetPos) {  // Ladder
            ui.ladderSound.play();
            ui.statusText.setString(movingPlayer.name + " climbed a ladder!");
        } else {  // Snake
            ui.snakeSound.play();
            ui.statusText.setString(movingPlayer.name + " got bitten by a snake!");
        }
    }
    
    
    // Animation parameters
    const float MOVE_DURATION = 0.5f; // Seconds for base movement
    const float JUMP_DURATION = 0.8f; // Seconds for jump animation
    Clock animationClock;
    float progress = 0.0f;
    
    // First phase: Move to the target tile
    while (progress < 1.0f) {
        float deltaTime = animationClock.restart().asSeconds();
        progress += deltaTime / MOVE_DURATION;
        progress = min(progress, 1.0f);
        
        // Easing function for smooth movement
        float easedProgress = 0.5f * (1.0f - cos(progress * 3.14159f));
        Vector2f currentPos = startPos + (endPos - startPos) * easedProgress;
        movingPlayer.sprite.setPosition(currentPos);
        
        // Draw everything
        window.clear(Color(240, 240, 240));
        window.draw(ui.boardSprite);
        drawPlayers(window, movingPlayer, otherPlayer);
        
        // Draw UI elements
        window.draw(ui.statusText);
        window.draw(ui.player1Text);
        window.draw(ui.player2Text);
        if (ui.isDiceRolling) window.draw(ui.diceSprite);
        window.draw(ui.rollButton);
        window.draw(ui.rollButtonText);
        window.draw(ui.menuButton);
        window.draw(ui.menuButtonText);
        
        window.display();

    }
    
    // Update position immediately after movement
    movingPlayer.position = targetPos;
    
    // Second phase: Handle jump animation if there's a snake/ladder
    if (hasJump) {
        ui.jumpSound.play();
        string jumpType = (jumpEnd > targetPos) ? "Ladder!" : "Snake!";
        ui.statusText.setString(movingPlayer.name + " hit a " + jumpType);
        
        Vector2f jumpStart = endPos;
        Vector2f jumpEndPos = getTilePosition(jumpEnd);
        animationClock.restart();
        progress = 0.0f;
        
        while (progress < 1.0f) {
            float deltaTime = animationClock.restart().asSeconds();
            progress += deltaTime / JUMP_DURATION;
            progress = min(progress, 1.0f);
            
            // Parabolic jump effect
            float jumpHeight = 80.0f * sin(progress * 3.14159f);
            Vector2f currentPos = jumpStart + (jumpEndPos - jumpStart) * progress;
            currentPos.y -= jumpHeight;
            movingPlayer.sprite.setPosition(currentPos);
            
            // Draw everything
            window.clear(Color(240, 240, 240));
            window.draw(ui.boardSprite);
            drawPlayers(window, movingPlayer, otherPlayer);
            
            // Draw UI elements
            window.draw(ui.statusText);
            window.draw(ui.player1Text);
            window.draw(ui.player2Text);
            if (ui.isDiceRolling) window.draw(ui.diceSprite);
            window.draw(ui.rollButton);
            window.draw(ui.rollButtonText);
            window.draw(ui.menuButton);
            window.draw(ui.menuButtonText);
            
            window.display();
        }
        
        // Final position update after jump
        movingPlayer.position = jumpEnd;
    }
    
    // Ensure final position is set correctly
    movingPlayer.sprite.setPosition(getTilePosition(movingPlayer.position));
}

int main() {
    srand(time(0));
    RenderWindow window(VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Snakes and Ladders - Enhanced");

    // Initialize game
    Graph g;
    g.addJump(3, 22);   // Ladder
    g.addJump(7, 28);   // Ladder
    g.addJump(25, 46);  // Ladder
    g.addJump(42, 63);  // Ladder
    g.addJump(56, 77);  // Ladder
    g.addJump(72, 91);  // Ladder
    g.addJump(74, 95);  // Ladder
    
    g.addJump(99, 78);  // Snake
    g.addJump(96, 83);  // Snake
    g.addJump(71, 68);  // Snake
    g.addJump(66, 47);  // Snake
    g.addJump(51, 32);  // Snake
    g.addJump(38, 17);  // Snake
    g.addJump(29, 8);   // Snake
    g.addJump(21, 2);   // Snake
    g.makeConnections();
    
    GameUI ui;
    ui.loadAssets();
    ui.setupUI();

    GameState state = MAIN_MENU;
    Player p1(1, "Player 1", Color::Blue);
    Player p2(2, "Computer", Color::Red); // Default name for computer
    
    // Setup player sprites
    p1.sprite.setTexture(ui.playerTextures[0]);
    p1.sprite.setScale(0.5f, 0.5f);
    p1.sprite.setPosition(getTilePosition(1));  // Start at tile 1
    p2.sprite.setTexture(ui.playerTextures[1]);
    p2.sprite.setScale(0.5f, 0.5f);
    p2.sprite.setPosition(getTilePosition(1) + Vector2f(10, 10));
    
    bool vsComputer = false;
    int currentPlayer = 1;
    int diceValue = 0;

    Clock frameClock;
    
    while (window.isOpen()) {
        float deltaTime = frameClock.restart().asSeconds();
        
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed)
                window.close();

            if (event.type == Event::MouseButtonPressed) {
                Vector2f mousePos = window.mapPixelToCoords(Mouse::getPosition(window));

                if (state == MAIN_MENU) {
                    // Handle main menu clicks
                    if (ui.pvpButton.getGlobalBounds().contains(mousePos)) {
                        ui.clickSound.play();
                        vsComputer = false;
                        p2.name = "Player 2"; // Reset name for PvP
                        state = PLAYER_SETUP;
                    }
                    else if (ui.pvcButton.getGlobalBounds().contains(mousePos)) {
                        ui.clickSound.play();
                        vsComputer = true;
                        p2.name = "Computer"; // Set fixed name for computer
                        state = PLAYER_SETUP;
                    }
                }
                else if (state == PLAYER_SETUP) {
                    if (ui.player1InputBox.getGlobalBounds().contains(mousePos)) {
                        ui.player1InputActive = true;
                        ui.player2InputActive = false;
                        ui.player1InputBox.setOutlineColor(Color::Blue);
                        ui.player2InputBox.setOutlineColor(Color(200, 200, 200));
                    }
                    else if (!vsComputer && ui.player2InputBox.getGlobalBounds().contains(mousePos)) {
                        ui.player2InputActive = true;
                        ui.player1InputActive = false;
                        ui.player2InputBox.setOutlineColor(Color::Red);
                        ui.player1InputBox.setOutlineColor(Color(200, 200, 200));
                    }
                    else if (ui.startGameButton.getGlobalBounds().contains(mousePos)) {
                        ui.clickSound.play();
                        p1.name = ui.player1Name.empty() ? "Player 1" : ui.player1Name;
                        if (!vsComputer) {
                            p2.name = ui.player2Name.empty() ? "Player 2" : ui.player2Name;
                        }
                        
                        ui.player1Text.setString(p1.name + ": 1");
                        ui.player2Text.setString(p2.name + ": 1");
                        
                        state = GAME_PLAY;
                    }
                }
                else if (state == GAME_PLAY) {
                    if (ui.rollButton.getGlobalBounds().contains(mousePos)) {
                        if (!ui.isDiceRolling && !p1.isAnimating && !p2.isAnimating) {
                            ui.clickSound.play();
                            ui.startDiceRoll();
                            diceValue = rand() % 6 + 1;
                            ui.finalDiceValue = diceValue;
                            ui.stats.addRoll(diceValue);
                        }
                    }
                    else if (ui.menuButton.getGlobalBounds().contains(mousePos)) {
                        ui.clickSound.play();
                        state = MAIN_MENU;
                    }
                }
                else if (state == GAME_OVER) {
                    if (ui.playAgainButton.getGlobalBounds().contains(mousePos)) {
                        ui.clickSound.play();
                        // Reset game
                        p1.position = 1;
                        p2.position = 1;
                        p1.sprite.setPosition(getTilePosition(1));
                        p2.sprite.setPosition(getTilePosition(1) + Vector2f(10, 10));
                        currentPlayer = 1;
                        diceValue = 0;
                        state = MAIN_MENU;
                    }
                }
            }
            
            // Handle text input for player names
            if (event.type == Event::TextEntered && state == PLAYER_SETUP) {
                if (ui.player1InputActive) {
                    if (event.text.unicode == '\b') {
                        if (!ui.player1Name.empty())
                            ui.player1Name.pop_back();
                    }
                    else if (event.text.unicode < 128 && event.text.unicode != '\r') {
                        if (ui.player1Name.size() < 15)
                            ui.player1Name += static_cast<char>(event.text.unicode);
                    }
                    ui.player1InputText.setString(ui.player1Name);
                }
                else if (ui.player2InputActive && !vsComputer) {
                    if (event.text.unicode == '\b') {
                        if (!ui.player2Name.empty())
                            ui.player2Name.pop_back();
                    }
                    else if (event.text.unicode < 128 && event.text.unicode != '\r') {
                        if (ui.player2Name.size() < 15)
                            ui.player2Name += static_cast<char>(event.text.unicode);
                    }
                    ui.player2InputText.setString(ui.player2Name);
                }
            }
        }

        // Update animations
        ui.updateDiceAnimation();
        
        // When dice finishes rolling
        if (!ui.isDiceRolling && ui.diceAnimationClock.getElapsedTime().asSeconds() > 1.0f && 
            diceValue > 0 && !p1.isAnimating && !p2.isAnimating) {
            
            Player& current = (currentPlayer == 1) ? p1 : p2;
            Player& other = (currentPlayer == 1) ? p2 : p1;
            
            ui.statusText.setString(current.name + " rolled a " + to_string(diceValue));
            
            // Calculate new position
            int newPos = current.position + diceValue;
            
            // Check if player would overshoot the final tile
            if (newPos > 100) {
                // Don't move at all if overshooting
                newPos = current.position;
                ui.statusText.setString(current.name + " needs exactly " + to_string(100 - current.position) + " to win!");
            } else {
                // Check for jumps (snakes/ladders) only if not overshooting
                int jumpEnd = g.jump.find(newPos);
                if (jumpEnd != -1) {
                    newPos = jumpEnd;
                }
            }
            
            // Only move if the new position is different
            if (newPos != current.position) {
                animateMovement(current, other, newPos, g, window, ui, diceValue);
            } else {
                current.position = newPos;
            }
            
            // Check for win (exactly on tile 100)
            if (current.position == 100) {
                state = GAME_OVER;
                ui.statusText.setString(current.name + " wins!");
                ui.winSound.play();
                diceValue = 0;
                
                // Set winner text for game over screen
                ui.winnerText.setString(current.name + " Wins!");
                ui.winnerText.setPosition(
                    WINDOW_WIDTH/2 - ui.winnerText.getLocalBounds().width/2, 
                    WINDOW_HEIGHT/2 - 50
                );
            } else {
                // Switch player
                currentPlayer = (currentPlayer == 1) ? 2 : 1;
                diceValue = 0;
                
                if (vsComputer && currentPlayer == 2) {
                    // Computer's turn
                    sleep(seconds(1)); // Pause for player to see
                    ui.startDiceRoll();
                    diceValue = rand() % 6 + 1;
                    ui.finalDiceValue = diceValue;
                    ui.stats.addRoll(diceValue);
                }
            }
        }

        // Update UI texts
        ui.player1Text.setString(p1.name + ": " + to_string(p1.position + 1)); // +1 to show tile number instead of index
        ui.player2Text.setString(p2.name + ": " + to_string(p2.position + 1));

        // Drawing
        window.clear(Color(240, 240, 240));
        
if (state == MAIN_MENU) {
    // Draw welcome screen
    window.draw(ui.welcomeSprite);
    
    // Draw title with constant pink color - remove the animation effect
    ui.titleText.setFillColor(YELLOWISH_ORANGE);
    ui.titleText.setOutlineColor(Color::Black);
    ui.titleText.setPosition(WINDOW_WIDTH/2 - ui.titleText.getLocalBounds().width/2, 50);
    window.draw(ui.titleText);
    
    // Rest of the main menu drawing code...
    Color pvpColor = ui.pvpButton.getGlobalBounds().contains(
        window.mapPixelToCoords(Mouse::getPosition(window))) ? 
        Color(80, 180, 230, 250) : Color(100, 200, 250, 230);
    ui.pvpButton.setFillColor(pvpColor);
    
    Color pvcColor = ui.pvcButton.getGlobalBounds().contains(
        window.mapPixelToCoords(Mouse::getPosition(window))) ? 
        Color(230, 130, 80, 250) : Color(250, 150, 100, 230);
    ui.pvcButton.setFillColor(pvcColor);
    
    window.draw(ui.pvpButton);
    window.draw(ui.pvpButtonText);
    window.draw(ui.pvcButton);
    window.draw(ui.pvcButtonText);
    
    // Draw decorative elements
    CircleShape circle1(50);
    circle1.setFillColor(Color(255, 255, 255, 50));
    circle1.setPosition(100, 100);
    window.draw(circle1);
    
    CircleShape circle2(70);
    circle2.setFillColor(Color(255, 255, 255, 30));
    circle2.setPosition(WINDOW_WIDTH - 170, WINDOW_HEIGHT - 170);
    window.draw(circle2);
}
        else if (state == PLAYER_SETUP) {
            // Draw name input screen
            window.draw(ui.welcomeSprite);
            window.draw(ui.nameInputPanel);
            window.draw(ui.nameInputTitle);
            window.draw(ui.player1Label);
            window.draw(ui.player1InputBox);
            window.draw(ui.player1InputText);
            
            // Show computer label if in vs computer mode
            if (vsComputer) {
                Text computerLabel;
                computerLabel.setFont(ui.mainFont);
                computerLabel.setString("Computer will play as Player 2");
                computerLabel.setCharacterSize(24);
                computerLabel.setFillColor(Color::White);
                computerLabel.setPosition(WINDOW_WIDTH/2 - computerLabel.getLocalBounds().width/2, WINDOW_HEIGHT/2 + 10);
                window.draw(computerLabel);
            }
            
                        
            if (!vsComputer) {
                window.draw(ui.player2Label);
                window.draw(ui.player2InputBox);
                window.draw(ui.player2InputText);
            }
            // Draw start button with hover effect
            Color startColor = ui.startGameButton.getGlobalBounds().contains(
                window.mapPixelToCoords(Mouse::getPosition(window))) ? 
                Color(80, 180, 100, 250) : Color(100, 200, 100, 200);
            ui.startGameButton.setFillColor(startColor);
            window.draw(ui.startGameButton);
            window.draw(ui.startGameButtonText);
            
            // Draw blinking cursor
            static Clock cursorClock;
            if (cursorClock.getElapsedTime().asSeconds() > 0.5f) {
                cursorClock.restart();
            }
            bool showCursor = (cursorClock.getElapsedTime().asSeconds() < 0.3f);
            
            if (ui.player1InputActive && showCursor) {
                RectangleShape cursor(Vector2f(2, 30));
                cursor.setFillColor(Color::Black);
                cursor.setPosition(ui.player1InputText.getPosition().x + ui.player1InputText.getLocalBounds().width + 2, 
                                  ui.player1InputText.getPosition().y);
                window.draw(cursor);
            }
        }
if (state == GAME_PLAY || state == GAME_OVER) {
    // Draw board with shadow
    RectangleShape shadow(Vector2f(620, 620));
    shadow.setPosition(104, 104);
    shadow.setFillColor(Color(50, 50, 50, 50));
    window.draw(shadow);
    
    window.draw(ui.boardSprite);
    drawPlayers(window, p1, p2);
    ui.titleText.setFillColor(Color(200, 162, 200)); // Lilac
    ui.titleText.setPosition(WINDOW_WIDTH/2 - ui.titleText.getLocalBounds().width/2, 30); // Moved up
    window.draw(ui.titleText);
    
    // Draw dice
    window.draw(ui.diceSprite);
}

// Draw UI elements (including the title)
if (state != MAIN_MENU && state != PLAYER_SETUP) {
    // Move the title text up (change y-position from 50 to 30)
    ui.titleText.setFillColor(LILAC);
    ui.titleText.setPosition(WINDOW_WIDTH/2 - ui.titleText.getLocalBounds().width/2, 30); // Adjusted y-position
    window.draw(ui.titleText);
    
    window.draw(ui.statusText);
    window.draw(ui.player1Text);
    window.draw(ui.player2Text);
            
            if (state == GAME_PLAY && (currentPlayer == 1 || !vsComputer)) {
                // Draw roll button with hover effect
                Color rollColor = ui.rollButton.getGlobalBounds().contains(
                    window.mapPixelToCoords(Mouse::getPosition(window))) ? 
                    Color(80, 180, 80, 250) : Color(100, 200, 100, 200);
                ui.rollButton.setFillColor(rollColor);
                
                window.draw(ui.rollButton);
                window.draw(ui.rollButtonText);
            }
            
            // Draw menu button with hover effect
            Color menuColor = ui.menuButton.getGlobalBounds().contains(
                window.mapPixelToCoords(Mouse::getPosition(window))) ? 
                Color(200, 80, 120, 250) : Color(230, 100, 140, 220);
            ui.menuButton.setFillColor(menuColor);
            window.draw(ui.menuButton);
            window.draw(ui.menuButtonText);
        }

        if (state == GAME_OVER) {
            // Draw the game board dimmed
            RectangleShape dimmer(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
            dimmer.setFillColor(Color(0, 0, 0, 150));
            window.draw(dimmer);
            
            // Draw game over screen
            window.draw(ui.gameOverPanel);
            window.draw(ui.gameOverText);
            window.draw(ui.winnerText);
            
            // Draw play again button with hover effect
            Color playAgainColor = ui.playAgainButton.getGlobalBounds().contains(
                window.mapPixelToCoords(Mouse::getPosition(window))) ? 
                Color(80, 180, 80, 250) : Color(100, 200, 100, 200);
            ui.playAgainButton.setFillColor(playAgainColor);
            window.draw(ui.playAgainButton);
            window.draw(ui.playAgainButtonText);
            
            // Update and draw celebration particles
            float time = ui.celebrationClock.getElapsedTime().asSeconds();
            for (int i = 0; i < 20; i++) {
                float angle = time * 2 + i * 0.3f;
                float radius = 100 + 50 * sin(time * 3 + i);
                ui.celebrationParticles[i].setPosition(
                    WINDOW_WIDTH/2 + cos(angle) * radius,
                    WINDOW_HEIGHT/2 + sin(angle) * radius
                );
                window.draw(ui.celebrationParticles[i]);
            }
        }

        window.display();
    }

    return 0;
}