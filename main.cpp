#include <SFML/Graphics.hpp>
#include <vector>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <ctime>
#include <cstdlib>

// --- Constants ---
const int BOARD_OFFSET = 50;
const int BOARD_SIZE = 700;
const int CELL_SIZE = BOARD_SIZE / 15;
const int UI_HEIGHT = 150;
const int WINDOW_WIDTH = BOARD_OFFSET * 2 + BOARD_SIZE;
const int WINDOW_HEIGHT = BOARD_OFFSET * 2 + BOARD_SIZE + UI_HEIGHT;

// --- Core Game Structures ---

enum PlayerColor { RED = 0, GREEN = 1, YELLOW = 2, BLUE = 3 };

struct PathCell {
    float x, y;
    bool isSafe;
    PlayerColor owner; 
    
    PathCell(float x = 0, float y = 0, bool safe = false, PlayerColor own = RED) 
        : x(x), y(y), isSafe(safe), owner(own) {}
};

struct Token {
    PlayerColor color;
    int position;
    int tokenId;
    sf::Vector2f pos;
    sf::Vector2f targetPos;
    bool isHome;
    bool isFinished;
    bool isMoving;
    float moveProgress;
    
    Token(PlayerColor c, int id) : color(c), position(-1), tokenId(id), 
                                   isHome(true), isFinished(false), isMoving(false), moveProgress(0.0f) {}
};

// --- Main Game Class ---

class LudoGame {
private:
    sf::RenderWindow window;
    sf::Font font;
    std::vector<Token> tokens;
    std::vector<PathCell> mainPath;
    std::vector<PathCell> homeLanes[4];
    
    int currentPlayer;
    int diceValue;
    int lastDiceValue;
    bool hasDiceRolled;
    int selectedToken;
    int rollsWithSix;

    sf::Clock animationClock;
    
    sf::Color colors[4] = {
        sf::Color(231, 76, 60),    // Red
        sf::Color(46, 204, 113),   // Green
        sf::Color(241, 196, 15),   // Yellow
        sf::Color(52, 152, 219)    // Blue
    };
    
    const int startPositions[4] = {0, 13, 26, 39}; 

public:
    LudoGame() : window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Ludo Game - Correct Stations"),
                 currentPlayer(0), diceValue(0), lastDiceValue(0), hasDiceRolled(false), 
                 selectedToken(-1), rollsWithSix(0) {
        window.setFramerateLimit(60);
        if (!font.loadFromFile("arial.ttf")) {
             std::cerr << "Error loading font: 'arial.ttf'" << std::endl;
        }
        initializePaths();
        initializeTokens();
    }
    
    void initializePaths() {
        float cellSize = CELL_SIZE;
        float offset = BOARD_OFFSET;
        
        auto gridToPos = [&](int i, int j) {
            return PathCell(offset + (i + 0.5f) * cellSize, offset + (j + 0.5f) * cellSize);
        };

        mainPath.clear();
        
        // STATION 0 - RED START (0, 6) - Position 0 (SAFE)
        mainPath.push_back(PathCell(gridToPos(0, 6).x, gridToPos(0, 6).y, true, RED));
        
        // RED PATH - Positions 1-12
        for (int i = 1; i <= 5; ++i) mainPath.push_back(gridToPos(i, 6)); 
        mainPath.push_back(PathCell(gridToPos(6, 6).x, gridToPos(6, 6).y, true, RED));
        for (int j = 5; j >= 1; --j) mainPath.push_back(gridToPos(6, j));
        mainPath.push_back(gridToPos(6, 0)); 
        mainPath.push_back(gridToPos(7, 0)); 

        // STATION 1 - GREEN START (8, 0) - Position 13 (SAFE)
        mainPath.push_back(PathCell(gridToPos(8, 0).x, gridToPos(8, 0).y, true, GREEN)); 
        
        // GREEN PATH - Positions 14-25
        for (int j = 1; j <= 5; ++j) mainPath.push_back(gridToPos(8, j));
        mainPath.push_back(PathCell(gridToPos(8, 6).x, gridToPos(8, 6).y, true, GREEN));
        for (int i = 9; i <= 13; ++i) mainPath.push_back(gridToPos(i, 6));
        mainPath.push_back(gridToPos(14, 6)); 
        mainPath.push_back(gridToPos(14, 7)); 

        // STATION 2 - YELLOW START (14, 8) - Position 26 (SAFE)
        mainPath.push_back(PathCell(gridToPos(14, 8).x, gridToPos(14, 8).y, true, YELLOW)); 
        
        // YELLOW PATH - Positions 27-38
        for (int i = 13; i >= 9; --i) mainPath.push_back(gridToPos(i, 8)); 
        mainPath.push_back(PathCell(gridToPos(8, 8).x, gridToPos(8, 8).y, true, YELLOW));
        for (int j = 9; j <= 13; ++j) mainPath.push_back(gridToPos(8, j));
        mainPath.push_back(gridToPos(8, 14)); 
        mainPath.push_back(gridToPos(7, 14)); 

        // STATION 3 - BLUE START (6, 14) - Position 39 (SAFE)
        mainPath.push_back(PathCell(gridToPos(6, 14).x, gridToPos(6, 14).y, true, BLUE)); 
        
        // BLUE PATH - Positions 40-51
        for (int j = 13; j >= 9; --j) mainPath.push_back(gridToPos(6, j));
        mainPath.push_back(PathCell(gridToPos(6, 8).x, gridToPos(6, 8).y, true, BLUE));
        for (int i = 5; i >= 1; --i) mainPath.push_back(gridToPos(i, 8));
        mainPath.push_back(gridToPos(0, 8)); 
        mainPath.push_back(gridToPos(0, 7)); 

        std::cout << "Total main path cells: " << mainPath.size() << std::endl;

        // Home Lanes
        for (int i = 1; i <= 5; ++i) homeLanes[RED].push_back(gridToPos(i, 7)); 
        for (int j = 1; j <= 5; ++j) homeLanes[GREEN].push_back(gridToPos(7, j)); 
        for (int i = 13; i >= 9; --i) homeLanes[YELLOW].push_back(gridToPos(i, 7)); 
        for (int j = 13; j >= 9; --j) homeLanes[BLUE].push_back(gridToPos(7, j));
    }
    
    void initializeTokens() {
        for(int color = 0; color < 4; color++) {
            for(int i = 0; i < 4; i++) {
                Token token(static_cast<PlayerColor>(color), i);
                token.pos = getHomePosition(static_cast<PlayerColor>(color), i);
                token.targetPos = token.pos;
                tokens.push_back(token);
            }
        }
    }
    
    sf::Vector2f getHomePosition(PlayerColor color, int tokenId) {
        float cellSize = CELL_SIZE;
        float offset = BOARD_OFFSET;
        
        float baseX, baseY;
        switch(color) {
            case RED:    baseX = offset;                baseY = offset;                break;
            case GREEN:  baseX = offset + 9 * cellSize; baseY = offset;                break;
            case YELLOW: baseX = offset + 9 * cellSize; baseY = offset + 9 * cellSize; break;
            case BLUE:   baseX = offset;                baseY = offset + 9 * cellSize; break;
        }
        
        float homeAreaSize = 6.0f * cellSize;
        float spacing = homeAreaSize / 4.0f;
        float startX = baseX + spacing;
        float startY = baseY + spacing;
        
        int row = tokenId / 2;
        int col = tokenId % 2;
        
        return sf::Vector2f(startX + col * 2 * spacing, startY + row * 2 * spacing);
    }
    
    sf::Vector2f getPathPosition(int pos, PlayerColor color) {
        if(pos >= 52) {
            int lanePos = pos - 52; 
            if(lanePos < 5) {
                return sf::Vector2f(homeLanes[color][lanePos].x, homeLanes[color][lanePos].y);
            } else {
                return sf::Vector2f(BOARD_OFFSET + 7.5f * CELL_SIZE, BOARD_OFFSET + 7.5f * CELL_SIZE);
            }
        } else {
            int adjustedPos = (pos + startPositions[color]) % 52;
            return sf::Vector2f(mainPath[adjustedPos].x, mainPath[adjustedPos].y);
        }
    }
    
    bool isSafePosition(int pos, PlayerColor color) {
        if(pos < 0 || pos >= 52) return true;
        
        int adjustedPos = (pos + startPositions[color]) % 52;
        return mainPath[adjustedPos].isSafe;
    }
    
    void run() {
        while(window.isOpen()) {
            handleEvents();
            update();
            render();
        }
    }
    
    void handleEvents() {
        sf::Event event;
        while(window.pollEvent(event)) {
            if(event.type == sf::Event::Closed) {
                window.close();
            }
            
            if(event.type == sf::Event::MouseButtonPressed) {
                handleMouseClick(event.mouseButton.x, event.mouseButton.y);
            }
            
            if(event.type == sf::Event::KeyPressed) {
                if(event.key.code == sf::Keyboard::Space && !hasDiceRolled) {
                    rollDice();
                }
            }
        }
    }
    
    void handleMouseClick(int x, int y) {
        if(!hasDiceRolled) {
            float diceX = WINDOW_WIDTH / 2 - 50;
            float diceY = BOARD_OFFSET * 2 + BOARD_SIZE + 25;
            if(x >= diceX && x <= diceX + 100 && y >= diceY && y <= diceY + 100) {
                rollDice();
                return;
            }
        }
        
        if(hasDiceRolled) {
            for(size_t i = 0; i < tokens.size(); i++) {
                if(tokens[i].color == currentPlayer && !tokens[i].isFinished) {
                    float dx = x - tokens[i].pos.x;
                    float dy = y - tokens[i].pos.y;
                    if(sqrt(dx * dx + dy * dy) < 20) {
                        attemptMoveToken(i);
                        return;
                    }
                }
            }
        }
    }
    
    void rollDice() {
        diceValue = (rand() % 6) + 1;
        lastDiceValue = diceValue;
        hasDiceRolled = true;
        std::cout << "\nPlayer " << currentPlayer + 1 << " rolled: " << diceValue << std::endl;
        
        if(diceValue == 6) {
            rollsWithSix++;
            if(rollsWithSix >= 3) {
                std::cout << "Three 6s! Turn skipped." << std::endl;
                rollsWithSix = 0;
                nextPlayer();
                return;
            }
        }
        
        if(!hasValidMove()) {
            std::cout << "No valid moves. Turn skipped." << std::endl;
            nextPlayer();
        }
    }
    
    bool hasValidMove() {
        for(const auto& token : tokens) {
            if(token.color == currentPlayer && !token.isFinished) {
                if(token.isHome && diceValue == 6) return true;
                if(!token.isHome && token.position + diceValue < 57) return true;
            }
        }
        return false;
    }
    
    void attemptMoveToken(int tokenIdx) {
        Token& token = tokens[tokenIdx];
        
        if(token.isHome) {
            if(diceValue != 6) {
                std::cout << "Need 6 to enter!" << std::endl;
                return;
            }
            
            token.isHome = false;
            token.position = 0;
            std::cout << "Token entered!" << std::endl;
            
        } else {
            int newPos = token.position + diceValue;
            if(newPos >= 57) {
                std::cout << "Cannot move - overshoot!" << std::endl;
                return;
            }
            
            token.position = newPos;
            
            if(newPos == 56) {
                token.isFinished = true;
                std::cout << "Token finished!" << std::endl;
            } else if(newPos < 52) {
                checkCapture(tokenIdx);
            }
        }
        
        token.isMoving = true;
        token.moveProgress = 0.0f;
        
        if(diceValue == 6) {
            hasDiceRolled = false;
            rollsWithSix = 0; 
            diceValue = 0;
            std::cout << "Rolled 6! Roll again." << std::endl;
        } else {
            nextPlayer();
        }
    }
    
    void checkCapture(int tokenIdx) {
        Token& token = tokens[tokenIdx];
        if(token.position < 0 || token.position >= 52) return;
        if(isSafePosition(token.position, token.color)) return;

        int absolutePos = (token.position + startPositions[token.color]) % 52;
        
        for(auto& other : tokens) {
            if(other.color != token.color && !other.isHome && !other.isFinished) {
                if(other.position >= 52) continue;
                
                int otherAbsolutePos = (other.position + startPositions[other.color]) % 52;
                
                if(absolutePos == otherAbsolutePos) {
                    std::cout << "Player " << token.color + 1 << " captured Player " 
                              << other.color + 1 << "'s token!" << std::endl;
                    other.isHome = true;
                    other.position = -1;
                    other.targetPos = getHomePosition(other.color, other.tokenId);
                }
            }
        }
    }
    
    void nextPlayer() {
        rollsWithSix = 0;
        hasDiceRolled = false;
        diceValue = 0;
        
        int startPlayer = currentPlayer;
        do {
            currentPlayer = (currentPlayer + 1) % 4;
            if(currentPlayer == startPlayer && allTokensFinished(currentPlayer)) {
                std::cout << "\n=== GAME OVER! ===" << std::endl;
                return;
            }
        } while(allTokensFinished(currentPlayer));
        
        std::cout << "\n--- Player " << currentPlayer + 1 << "'s turn ---" << std::endl;
    }
    
    bool allTokensFinished(int player) {
        int count = 0;
        for(const auto& token : tokens) {
            if(token.color == player && token.isFinished) count++;
        }
        return count == 4;
    }
    
    void update() {
        for(auto& token : tokens) {
            if(token.isMoving) {
                token.moveProgress += 0.05f;
                if(token.moveProgress >= 1.0f) {
                    token.moveProgress = 1.0f;
                    token.isMoving = false;
                }
                
                sf::Vector2f target;
                if(token.isHome) {
                    target = getHomePosition(token.color, token.tokenId);
                } else {
                    target = getPathPosition(token.position, token.color);
                }
                
                token.pos.x = token.pos.x + (target.x - token.pos.x) * 0.2f;
                token.pos.y = token.pos.y + (target.y - token.pos.y) * 0.2f;
                
                float dx = target.x - token.pos.x;
                float dy = target.y - token.pos.y;
                if(sqrt(dx*dx + dy*dy) < 1.0f) {
                    token.pos = target;
                    token.isMoving = false;
                }
            } else {
                if(token.isHome) {
                    token.targetPos = getHomePosition(token.color, token.tokenId);
                } else {
                    token.targetPos = getPathPosition(token.position, token.color);
                }
                token.pos = token.targetPos;
            }
        }
    }
    
    void render() {
        window.clear(sf::Color(250, 248, 240));
        
        drawBoard();
        drawPaths();
        drawTokens();
        drawUI();
        
        window.display();
    }
    
    void drawBoard() {
        float cellSize = CELL_SIZE;
        float offset = BOARD_OFFSET;
        
        struct HomeArea { int x, y; PlayerColor color; };
        HomeArea homes[4] = {
            {0, 0, RED}, {9, 0, GREEN}, {9, 9, YELLOW}, {0, 9, BLUE}
        };
        
        for(const auto& home : homes) {
            sf::RectangleShape rect(sf::Vector2f(6 * cellSize, 6 * cellSize));
            rect.setPosition(offset + home.x * cellSize, offset + home.y * cellSize);
            rect.setFillColor(colors[home.color]);
            rect.setOutlineColor(sf::Color::Black);
            rect.setOutlineThickness(2);
            window.draw(rect);
            
            sf::RectangleShape zone(sf::Vector2f(4 * cellSize, 4 * cellSize));
            zone.setPosition(offset + (home.x + 1) * cellSize, offset + (home.y + 1) * cellSize);
            zone.setFillColor(sf::Color::White);
            zone.setOutlineColor(sf::Color::Black);
            zone.setOutlineThickness(1);
            window.draw(zone);
        }
        
        sf::RectangleShape center(sf::Vector2f(3 * cellSize, 3 * cellSize));
        center.setPosition(offset + 6 * cellSize, offset + 6 * cellSize);
        center.setFillColor(sf::Color::White);
        center.setOutlineColor(sf::Color::Black);
        center.setOutlineThickness(3);
        window.draw(center);
        
        sf::ConvexShape triangle(3);
        
        triangle.setPoint(0, sf::Vector2f(offset + 6 * cellSize, offset + 6 * cellSize));
        triangle.setPoint(1, sf::Vector2f(offset + 6 * cellSize, offset + 9 * cellSize));
        triangle.setPoint(2, sf::Vector2f(offset + 7.5f * cellSize, offset + 7.5f * cellSize));
        triangle.setFillColor(colors[RED]);
        window.draw(triangle);
        
        triangle.setPoint(0, sf::Vector2f(offset + 6 * cellSize, offset + 6 * cellSize));
        triangle.setPoint(1, sf::Vector2f(offset + 9 * cellSize, offset + 6 * cellSize));
        triangle.setPoint(2, sf::Vector2f(offset + 7.5f * cellSize, offset + 7.5f * cellSize));
        triangle.setFillColor(colors[GREEN]);
        window.draw(triangle);
        
        triangle.setPoint(0, sf::Vector2f(offset + 9 * cellSize, offset + 6 * cellSize));
        triangle.setPoint(1, sf::Vector2f(offset + 9 * cellSize, offset + 9 * cellSize));
        triangle.setPoint(2, sf::Vector2f(offset + 7.5f * cellSize, offset + 7.5f * cellSize));
        triangle.setFillColor(colors[YELLOW]);
        window.draw(triangle);
        
        triangle.setPoint(0, sf::Vector2f(offset + 6 * cellSize, offset + 9 * cellSize));
        triangle.setPoint(1, sf::Vector2f(offset + 9 * cellSize, offset + 9 * cellSize));
        triangle.setPoint(2, sf::Vector2f(offset + 7.5f * cellSize, offset + 7.5f * cellSize));
        triangle.setFillColor(colors[BLUE]);
        window.draw(triangle);
    }
    
    void drawPaths() {
        float cellSize = CELL_SIZE;
        float padding = 4;
        
        auto drawCell = [&](float x, float y, const sf::Color& fill, bool isSafe) {
            float centerStartX = BOARD_OFFSET + 6 * cellSize;
            float centerEndX = BOARD_OFFSET + 9 * cellSize;
            float centerStartY = BOARD_OFFSET + 6 * cellSize;
            float centerEndY = BOARD_OFFSET + 9 * cellSize;
            
            if (x > centerStartX && x < centerEndX && y > centerStartY && y < centerEndY) {
                return;
            }
            
            sf::RectangleShape rect(sf::Vector2f(cellSize - padding, cellSize - padding));
            rect.setOrigin((cellSize - padding) / 2, (cellSize - padding) / 2);
            rect.setPosition(x, y);
            rect.setFillColor(fill);
            rect.setOutlineColor(sf::Color(100, 100, 100));
            rect.setOutlineThickness(1);
            window.draw(rect);
            
            if(isSafe) {
                sf::CircleShape star(8, 5);
                star.setOrigin(8, 8);
                star.setPosition(x, y);
                star.setFillColor(sf::Color(255, 215, 0));
                window.draw(star);
            }
        };

        for(size_t i = 0; i < mainPath.size(); ++i) {
            const auto& cell = mainPath[i];
            sf::Color fill = sf::Color::White;
            
            if (i == startPositions[RED]) fill = colors[RED];
            if (i == startPositions[GREEN]) fill = colors[GREEN];
            if (i == startPositions[YELLOW]) fill = colors[YELLOW];
            if (i == startPositions[BLUE]) fill = colors[BLUE];

            drawCell(cell.x, cell.y, fill, cell.isSafe);
        }
        
        for(int i = 0; i < 4; ++i) {
            for(const auto& cell : homeLanes[i]) {
                drawCell(cell.x, cell.y, colors[i], true);
            }
        }
    }
    
    void drawTokens() {
        float totalElapsedTime = animationClock.getElapsedTime().asSeconds();
        
        for(const auto& token : tokens) {
            sf::CircleShape circle(15);
            circle.setOrigin(15, 15);
            circle.setPosition(token.pos);
            circle.setFillColor(colors[token.color]);
            circle.setOutlineColor(sf::Color::Black);
            circle.setOutlineThickness(3);
            
            if (token.color == currentPlayer && !token.isFinished && !token.isMoving) {
                float pulse = 1.0f + 0.15f * sin(totalElapsedTime * 4.0f);
                circle.setScale(pulse, pulse);
            }

            if(token.isFinished) {
                 circle.setFillColor(sf::Color(255, 255, 255, 200));
            }

            window.draw(circle);
        }
    }
    
    void drawUI() {
        float uiStartY = BOARD_OFFSET * 2 + BOARD_SIZE;
        
        sf::RectangleShape separator(sf::Vector2f(WINDOW_WIDTH, 2));
        separator.setPosition(0, uiStartY);
        separator.setFillColor(sf::Color(100, 100, 100));
        window.draw(separator);
        
        sf::RectangleShape indicator(sf::Vector2f(150, 80));
        indicator.setPosition(50, uiStartY + 35);
        indicator.setFillColor(colors[currentPlayer]);
        indicator.setOutlineColor(sf::Color::Black);
        indicator.setOutlineThickness(3);
        window.draw(indicator);
        
        sf::Text text;
        text.setFont(font);
        text.setCharacterSize(18);
        text.setFillColor(sf::Color::Black);
        text.setString("Player " + std::to_string(currentPlayer + 1) + "'s Turn");
        text.setPosition(65, uiStartY + 60);
        window.draw(text);
        
        sf::RectangleShape dice(sf::Vector2f(100, 100));
        float diceX = WINDOW_WIDTH / 2 - 50;
        float diceY = uiStartY + 25;
        dice.setPosition(diceX, diceY);
        dice.setFillColor(hasDiceRolled ? sf::Color(240, 240, 240) : sf::Color::White);
        dice.setOutlineColor(sf::Color::Black);
        dice.setOutlineThickness(3);
        window.draw(dice);
        
        if(lastDiceValue > 0) {
            drawDiceValue(diceX + 50, diceY + 50);
        }
        
        text.setCharacterSize(16);
        text.setString(hasDiceRolled ? "Click Token\nto Move" : "Click Dice or\nPress Space\nto Roll");
        text.setPosition(WINDOW_WIDTH - 180, uiStartY + 40);
        window.draw(text);
    }
    
    void drawDiceValue(float x, float y) {
        float dotRadius = 7;
        sf::CircleShape dot(dotRadius);
        dot.setOrigin(dotRadius, dotRadius);
        dot.setFillColor(sf::Color::Black);
        
        float posOffset = 25;
        
        std::vector<sf::Vector2f> dotPositions;

        switch (lastDiceValue) {
            case 1:
                dotPositions.push_back({0, 0});
                break;
            case 2:
                dotPositions.push_back({-posOffset, -posOffset});
                dotPositions.push_back({posOffset, posOffset});
                break;
            case 3:
                dotPositions.push_back({-posOffset, -posOffset});
                dotPositions.push_back({0, 0});
                dotPositions.push_back({posOffset, posOffset});
                break;
            case 4:
                dotPositions.push_back({-posOffset, -posOffset});
                dotPositions.push_back({posOffset, -posOffset});
                dotPositions.push_back({-posOffset, posOffset});
                dotPositions.push_back({posOffset, posOffset});
                break;
            case 5:
                dotPositions.push_back({-posOffset, -posOffset});
                dotPositions.push_back({posOffset, -posOffset});
                dotPositions.push_back({0, 0});
                dotPositions.push_back({-posOffset, posOffset});
                dotPositions.push_back({posOffset, posOffset});
                break;
            case 6:
                dotPositions.push_back({-posOffset, -posOffset});
                dotPositions.push_back({posOffset, -posOffset});
                dotPositions.push_back({-posOffset, 0});
                dotPositions.push_back({posOffset, 0});
                dotPositions.push_back({-posOffset, posOffset});
                dotPositions.push_back({posOffset, posOffset});
                break;
        }

        for (const auto& p : dotPositions) {
            dot.setPosition(x + p.x, y + p.y);
            window.draw(dot);
        }
    }
};

int main() {
    srand(static_cast<unsigned>(time(0))); 

    #ifdef __app_id
        std::cout << "Running in a Canvas environment. App ID: " << __app_id << std::endl;
    #endif

    LudoGame game;
    game.run();
    return 0;
}