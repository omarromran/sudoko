#include <SFML/Graphics.hpp>
#include <iostream>
#include <stack>
#include <queue>
#include <cstdlib>
#include <ctime>
#include <string>
#include <algorithm>

using namespace std;

const int SIZE = 9;
const int CELL_SIZE = 60;
const int WINDOW_SIZE = SIZE * CELL_SIZE;
const int MENU_HEIGHT = 100;
const int TOTAL_HEIGHT = WINDOW_SIZE + MENU_HEIGHT;

struct Move {
    int row;
    int col;
    int number;
    int oldValue;
};

void drawMenuButton(sf::RenderWindow& window, const sf::Font& font, const std::string& text,
    float x, float y, float width, float height, const sf::Color& color, bool highlight, bool enabled = true);
void drawStatusMessage(sf::RenderWindow& window, const sf::Font& font, const std::string& msg, const sf::Color& color, sf::Clock& timer);

class Sudoku {
private:
    int board[SIZE][SIZE];
    int solution[SIZE][SIZE];
    bool isFixed[SIZE][SIZE];

public:
    stack<Move> undoStack;
    stack<Move> redoStack;
    queue<Move> moveHistory;

    Sudoku() {
        srand((unsigned int)time(NULL));
        clearBoard();
    }
    void clearBoard() {
        for (int i = 0; i < SIZE; i++)
            for (int j = 0; j < SIZE; j++) {
                board[i][j] = 0;
                solution[i][j] = 0;
                isFixed[i][j] = false;
            }
        while (!undoStack.empty()) undoStack.pop();
        while (!redoStack.empty()) redoStack.pop();
        while (!moveHistory.empty()) moveHistory.pop();
    }
    bool isValid(int row, int col, int num) {
        for (int i = 0; i < SIZE; i++) {
            if (board[row][i] == num) return false;
            if (board[i][col] == num) return false;
        }
        int startRow = row - row % 3;
        int startCol = col - col % 3;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[startRow + i][startCol + j] == num) return false;
            }
        }
        return true;
    }
    bool generateFullGrid() {
        for (int row = 0; row < SIZE; row++) {
            for (int col = 0; col < SIZE; col++) {
                if (board[row][col] == 0) {
                    int nums[9] = { 1,2,3,4,5,6,7,8,9 };
                    std::random_shuffle(nums, nums + 9);

                    for (int num : nums) {
                        if (isValid(row, col, num)) {
                            board[row][col] = num;
                            if (generateFullGrid()) return true;
                            board[row][col] = 0;
                        }
                    }
                    return false;
                }
            }
        }
        for (int i = 0; i < SIZE; i++)
            for (int j = 0; j < SIZE; j++)
                solution[i][j] = board[i][j];
        return true;
    }
    void GeneratePuzzle(int count) {
        for (int i = 0; i < SIZE; i++)
            for (int j = 0; j < SIZE; j++)
                isFixed[i][j] = true;
        while (count > 0) {
            int r = rand() % SIZE;
            int c = rand() % SIZE;
            if (board[r][c] != 0) {
                board[r][c] = 0;
                isFixed[r][c] = false;
                count--;
            }
        }
    }
    bool isCellConflict(int r, int c) const {
        int val = board[r][c];
        if (val == 0) return false;

        for (int i = 0; i < SIZE; ++i) {
            if (i != c && board[r][i] == val) return true;
            if (i != r && board[i][c] == val) return true;
        }
        int startRow = r - r % 3;
        int startCol = c - c % 3;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (startRow + i != r || startCol + j != c) {
                    if (board[startRow + i][startCol + j] == val) return true;
                }
            }
        }
        return false;
    }
    bool placeNumber(int row, int col, int num) {
        if (row < 0 || row >= SIZE || col < 0 || col >= SIZE || isFixed[row][col]) {
            return false;
        }

        int oldValue = board[row][col];
        if (oldValue == num) return true;

        Move m = { row, col, num, oldValue };
        board[row][col] = num;
        undoStack.push(m);
        moveHistory.push(m);
        while (!redoStack.empty()) redoStack.pop();

        return true;
    }
    void undoMove() {
        if (undoStack.empty()) return;

        Move last = undoStack.top(); undoStack.pop();
        Move redo = { last.row, last.col, last.number, last.oldValue };
        redoStack.push(redo);
        board[last.row][last.col] = last.oldValue;
    }
    void redoMove() {
        if (redoStack.empty()) return;
        Move last = redoStack.top(); redoStack.pop();
        Move undo = { last.row, last.col, last.number, last.oldValue };
        undoStack.push(undo);
        board[last.row][last.col] = last.number;
    }
    void showMoveHistory(sf::RenderWindow& mainWindow, sf::Font& font) {
        const int WIDTH = 500;
        const int HEIGHT = 600;
        const int LINE_HEIGHT = 25;

        sf::RenderWindow historyWindow(sf::VideoMode(WIDTH, HEIGHT), "Move History", sf::Style::Close);

        queue<Move> tempHistory = moveHistory;
        vector<string> historyLines;

        int moveNumber = 1;
        while (!tempHistory.empty()) {
            Move m = tempHistory.front();
            tempHistory.pop();

            string action;
            if (m.number == 0) {
                action = "cleared at (" + to_string(m.col + 1) + "," + to_string(m.row + 1) + ")";
                if (m.oldValue != 0) {
                    action += " (was " + to_string(m.oldValue) + ")";
                }
            }
            else {
                action = "placed " + to_string(m.number) + " at (" + to_string(m.col + 1) + "," + to_string(m.row + 1) + ")";
                if (m.oldValue != 0) {
                    action += " (was " + to_string(m.oldValue) + ")";
                }
            }

            string line = "[" + to_string(moveNumber) + " - " + action + "]";
            historyLines.push_back(line);
            moveNumber++;
        }

        // Draw the history window
        while (historyWindow.isOpen()) {
            sf::Event e;
            while (historyWindow.pollEvent(e)) {
                if (e.type == sf::Event::Closed)
                    historyWindow.close();
            }

            historyWindow.clear(sf::Color(240, 240, 240));

            // Draw title
            sf::Text title;
            title.setFont(font);
            title.setString("Move History (Oldest to Newest):");
            title.setCharacterSize(22);
            title.setFillColor(sf::Color::Black);
            title.setStyle(sf::Text::Underlined | sf::Text::Bold);
            title.setPosition(20, 15);
            historyWindow.draw(title);

            // Draw move history
            int yPos = 55;
            if (historyLines.empty()) {
                sf::Text msg;
                msg.setFont(font);
                msg.setString("No moves made yet.");
                msg.setCharacterSize(20);
                msg.setFillColor(sf::Color(100, 100, 100));
                msg.setPosition(WIDTH / 2 - 80, HEIGHT / 2);
                historyWindow.draw(msg);
            }
            else {
                // Create a scrollable view
                sf::View scrollView(sf::FloatRect(0, 0, WIDTH, HEIGHT));

                // Calculate total height needed
                float totalHeight = 55 + (historyLines.size() * LINE_HEIGHT);
                float maxScroll = max(0.0f, totalHeight - HEIGHT);

                // Handle mouse wheel scrolling
                static float scrollOffset = 0;
                if (e.type == sf::Event::MouseWheelScrolled) {
                    if (e.mouseWheelScroll.wheel == sf::Mouse::VerticalWheel) {
                        scrollOffset -= e.mouseWheelScroll.delta * 30;
                        scrollOffset = max(0.0f, min(scrollOffset, maxScroll));
                    }
                }

                scrollView.setViewport(sf::FloatRect(0, 0, 1, 1));
                scrollView.move(0, -scrollOffset);
                historyWindow.setView(scrollView);

                // Draw all history lines
                for (size_t i = 0; i < historyLines.size(); ++i) {
                    sf::Text lineText;
                    lineText.setFont(font);
                    lineText.setString(historyLines[i]);
                    lineText.setCharacterSize(18);

                    // Color coding based on move type
                    if (historyLines[i].find("placed") != string::npos) {
                        lineText.setFillColor(sf::Color(0, 100, 0)); // Green for placements
                    }
                    else {
                        lineText.setFillColor(sf::Color(150, 50, 50)); // Red for clearing
                    }

                    // Highlight the most recent move
                    if (i == historyLines.size() - 1) {
                        lineText.setStyle(sf::Text::Bold);
                        // Add background for current move
                        sf::RectangleShape highlightRect(sf::Vector2f(WIDTH - 40, LINE_HEIGHT + 2));
                        highlightRect.setFillColor(sf::Color(255, 255, 200));
                        highlightRect.setPosition(20, yPos - 2);
                        historyWindow.draw(highlightRect);
                    }

                    lineText.setPosition(25, yPos);
                    historyWindow.draw(lineText);
                    yPos += LINE_HEIGHT;
                }

                // Reset view for footer
                historyWindow.setView(historyWindow.getDefaultView());

                // Draw scroll indicator if needed
                if (maxScroll > 0) {
                    float scrollBarHeight = HEIGHT * (HEIGHT / totalHeight);
                    float scrollBarPos = (scrollOffset / maxScroll) * (HEIGHT - scrollBarHeight - 60) + 50;

                    sf::RectangleShape scrollTrack(sf::Vector2f(8, HEIGHT - 100));
                    scrollTrack.setFillColor(sf::Color(200, 200, 200));
                    scrollTrack.setPosition(WIDTH - 15, 50);
                    historyWindow.draw(scrollTrack);

                    sf::RectangleShape scrollThumb(sf::Vector2f(8, scrollBarHeight));
                    scrollThumb.setFillColor(sf::Color(100, 100, 100));
                    scrollThumb.setPosition(WIDTH - 15, scrollBarPos);
                    historyWindow.draw(scrollThumb);
                }
            }

            // Draw footer with statistics
            sf::RectangleShape footer(sf::Vector2f(WIDTH, 40));
            footer.setFillColor(sf::Color(220, 220, 220));
            footer.setPosition(0, HEIGHT - 40);
            historyWindow.draw(footer);

            sf::Text footerText;
            footerText.setFont(font);
            footerText.setString("Total moves: " + to_string(moveHistory.size()));
            footerText.setCharacterSize(18);
            footerText.setFillColor(sf::Color(0, 0, 0));
            footerText.setStyle(sf::Text::Bold);
            footerText.setPosition(20, HEIGHT - 35);
            historyWindow.draw(footerText);

            // Draw close hint
            sf::Text closeHint;
            closeHint.setFont(font);
            closeHint.setString("Press ESC or click X to close");
            closeHint.setCharacterSize(14);
            closeHint.setFillColor(sf::Color(100, 100, 100));
            closeHint.setPosition(WIDTH - 220, HEIGHT - 33);
            historyWindow.draw(closeHint);

            historyWindow.display();
        }
    }
    bool isCompleted() {
        for (int i = 0; i < SIZE; i++)
            for (int j = 0; j < SIZE; j++)
                if (board[i][j] == 0) return false;

        for (int i = 0; i < SIZE; i++)
            for (int j = 0; j < SIZE; j++)
                if (isCellConflict(i, j)) return false;

        return true;
    }
    int get(int r, int c) const { return board[r][c]; }
    bool isFixedCell(int r, int c) const { return isFixed[r][c]; }
};

int main() {
    Sudoku game;
    game.generateFullGrid();
    game.GeneratePuzzle(20); // More holes for challenge

    sf::RenderWindow window(
        sf::VideoMode(WINDOW_SIZE, TOTAL_HEIGHT),
        "Sudoku Game"
    );
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("C:\\Windows\\Fonts\\arial.ttf")) {
        if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
            if (!font.loadFromFile("/System/Library/Fonts/Helvetica.ttc")) {
                std::cout << "Warning: Could not load font. Using system default." << std::endl;
            }
        }
    }
    int selRow = -1, selCol = -1;
    bool completed = false;
    string statusMessage = "";
    sf::Color statusColor = sf::Color::Black;
    sf::Clock statusTimer;
    while (window.isOpen()) {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed)
                window.close();

            // Handle Mouse Clicks
            if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
                int mouseX = e.mouseButton.x;
                int mouseY = e.mouseButton.y;

                statusMessage = "";

                float btnY = WINDOW_SIZE + 20;
                float btnW = 130;
                float btnH = 40;
                float spacing = 10;
                float totalButtonsWidth = btnW * 4 + spacing * 3;
                float btnX_start = (WINDOW_SIZE - totalButtonsWidth) / 2.0f;
                if (mouseX > btnX_start && mouseX < btnX_start + btnW && mouseY > btnY && mouseY < btnY + btnH) {
                    game.undoMove();
                    statusMessage = "Undo Successful";
                    statusColor = sf::Color::Blue;
                    statusTimer.restart();
                }
                else if (mouseX > btnX_start + btnW + spacing && mouseX < btnX_start + btnW * 2 + spacing &&
                    mouseY > btnY && mouseY < btnY + btnH) {
                    game.redoMove();
                    statusMessage = "Redo Successful";
                    statusColor = sf::Color::Blue;
                    statusTimer.restart();
                }
                else if (mouseX > btnX_start + btnW * 2 + spacing * 2 && mouseX < btnX_start + btnW * 3 + spacing * 2 &&
                    mouseY > btnY && mouseY < btnY + btnH) {
                    game.showMoveHistory(window, font);
                    statusMessage = "History opened";
                    statusColor = sf::Color(0, 150, 0);
                    statusTimer.restart();
                }
                else if (mouseX > btnX_start + btnW * 3 + spacing * 3 && mouseX < btnX_start + btnW * 4 + spacing * 3 &&
                    mouseY > btnY && mouseY < btnY + btnH) {
                    game.clearBoard();
                    game.generateFullGrid();
                    game.GeneratePuzzle(20);
                    selRow = -1; selCol = -1;
                    completed = false;
                    statusMessage = "New Puzzle Generated!";
                    statusColor = sf::Color::Green;
                    statusTimer.restart();
                }
                else if (mouseY < WINDOW_SIZE) {
                    selCol = mouseX / CELL_SIZE;
                    selRow = mouseY / CELL_SIZE;
                    if (selRow >= 0 && selRow < SIZE && selCol >= 0 && selCol < SIZE &&
                        game.isFixedCell(selRow, selCol)) {
                        statusMessage = "Fixed cell - cannot modify";
                        statusColor = sf::Color::Red;
                        statusTimer.restart();
                    }
                }
            }

            if (e.type == sf::Event::KeyPressed && selRow != -1 && selCol != -1) {
                int numToPlace = -1;
                int n = e.key.code - sf::Keyboard::Num1 + 1;

                if (n >= 1 && n <= 9) {
                    numToPlace = n;
                }
                else if (e.key.code == sf::Keyboard::Num0 || e.key.code == sf::Keyboard::BackSpace ||
                    e.key.code == sf::Keyboard::Delete) {
                    numToPlace = 0;
                }
                else if (e.key.code == sf::Keyboard::Space) {
                    numToPlace = 0; // Clear with space too
                }

                if (numToPlace != -1) {
                    if (!game.placeNumber(selRow, selCol, numToPlace)) {
                        statusMessage = "Fixed cell";
                        statusColor = sf::Color::Red;
                        statusTimer.restart();
                    }
                    else {
                        if (numToPlace != 0 && game.isCellConflict(selRow, selCol)) {
                            statusMessage = "Invalid Input";
                            statusColor = sf::Color(255, 140, 0);
                            statusTimer.restart();
                        }
                        else {
                            statusMessage = "";
                        }
                    }
                }
            }
        }

        // Update Game State
        completed = game.isCompleted();
        if (completed && statusMessage != "PUZZLE COMPLETE!") {
            statusMessage = "PUZZLE COMPLETE!";
            statusColor = sf::Color::Green;
            statusTimer.restart();
        }

        window.clear(sf::Color(245, 245, 245));
        if (selRow != -1 && selCol != -1) {
            sf::RectangleShape selectionRect({ (float)CELL_SIZE, (float)CELL_SIZE });
            selectionRect.setFillColor(sf::Color(200, 230, 255, 150));
            selectionRect.setOutlineColor(sf::Color(100, 150, 255));
            selectionRect.setOutlineThickness(2);
            selectionRect.setPosition(selCol * CELL_SIZE, selRow * CELL_SIZE);
            window.draw(selectionRect);
        }

        for (int r = 0; r < SIZE; r++) {
            for (int c = 0; c < SIZE; c++) {
                int v = game.get(r, c);
                if (v != 0) {
                    sf::Text t;
                    t.setFont(font);
                    t.setString(to_string(v));
                    t.setCharacterSize(36);

                    sf::Color textColor;
                    if (game.isFixedCell(r, c)) {
                        textColor = sf::Color(30, 30, 30); // Dark gray for fixed
                        t.setStyle(sf::Text::Bold);
                    }
                    else {
                        if (game.isCellConflict(r, c)) {
                            textColor = sf::Color(220, 50, 50); // Red for conflict
                        }
                        else {
                            textColor = sf::Color(0, 80, 220); // Blue for user numbers
                        }
                    }
                    t.setFillColor(textColor);

                    sf::FloatRect textRect = t.getLocalBounds();
                    t.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
                    t.setPosition(c * CELL_SIZE + CELL_SIZE / 2.0f, r * CELL_SIZE + CELL_SIZE / 2.0f - 5);

                    window.draw(t);
                }
            }
        }

        for (int i = 0; i <= SIZE; i++) {
            float thickness = (i % 3 == 0) ? 3.f : 1.f;

            sf::RectangleShape hLine;
            hLine.setSize({ WINDOW_SIZE * 1.f, thickness });
            hLine.setFillColor(sf::Color::Black);
            hLine.setPosition(0, i * CELL_SIZE - thickness / 2.f);
            window.draw(hLine);

            sf::RectangleShape vLine;
            vLine.setSize({ thickness, WINDOW_SIZE * 1.f });
            vLine.setFillColor(sf::Color::Black);
            vLine.setPosition(i * CELL_SIZE - thickness / 2.f, 0);
            window.draw(vLine);
        }

        sf::RectangleShape menuBar({ (float)WINDOW_SIZE, (float)MENU_HEIGHT });
        menuBar.setFillColor(sf::Color(230, 230, 230));
        menuBar.setOutlineColor(sf::Color(200, 200, 200));
        menuBar.setOutlineThickness(2);
        menuBar.setPosition(0, WINDOW_SIZE);
        window.draw(menuBar);

        float btnY = WINDOW_SIZE + 20;
        float btnW = 130;
        float btnH = 40;
        float spacing = 10;
        float totalButtonsWidth = btnW * 4 + spacing * 3;
        float btnX_start = (WINDOW_SIZE - totalButtonsWidth) / 2.0f;

        sf::Vector2i mousePos = sf::Mouse::getPosition(window);

        drawMenuButton(window, font, "Undo", btnX_start, btnY, btnW, btnH, sf::Color::Blue,
            mousePos.x > btnX_start && mousePos.x < btnX_start + btnW &&
            mousePos.y > btnY && mousePos.y < btnY + btnH,
            true);

        drawMenuButton(window, font, "Redo", btnX_start + btnW + spacing, btnY, btnW, btnH, sf::Color::Blue,
            mousePos.x > btnX_start + btnW + spacing && mousePos.x < btnX_start + btnW * 2 + spacing &&
            mousePos.y > btnY && mousePos.y < btnY + btnH,
            true);

        bool hasHistory = !game.moveHistory.empty();
        drawMenuButton(window, font, "History", btnX_start + btnW * 2 + spacing * 2, btnY, btnW, btnH,
            sf::Color(0, 150, 0),
            mousePos.x > btnX_start + btnW * 2 + spacing * 2 && mousePos.x < btnX_start + btnW * 3 + spacing * 2 &&
            mousePos.y > btnY && mousePos.y < btnY + btnH,
            hasHistory);

        drawMenuButton(window, font, "New Game", btnX_start + btnW * 3 + spacing * 3, btnY, btnW, btnH,
            sf::Color(180, 50, 50),
            mousePos.x > btnX_start + btnW * 3 + spacing * 3 && mousePos.x < btnX_start + btnW * 4 + spacing * 3 &&
            mousePos.y > btnY && mousePos.y < btnY + btnH,
            true);

        drawStatusMessage(window, font, statusMessage, statusColor, statusTimer);

        sf::Text moveCountText;
        moveCountText.setFont(font);
        moveCountText.setString("Moves: " + to_string(game.moveHistory.size()));
        moveCountText.setCharacterSize(16);
        moveCountText.setFillColor(sf::Color(80, 80, 80));
        moveCountText.setStyle(sf::Text::Bold);
        moveCountText.setPosition(WINDOW_SIZE - 120, WINDOW_SIZE + 70);
        window.draw(moveCountText);

        sf::Text instructions;
        instructions.setFont(font);
        instructions.setString("Click cells, press 1-9 to place, 0 to clear");
        instructions.setCharacterSize(14);
        instructions.setFillColor(sf::Color(100, 100, 100));
        instructions.setPosition(10, WINDOW_SIZE + 70);
        window.draw(instructions);

        window.display();
    }
    return 0;
}

// Helper function to draw a button
void drawMenuButton(sf::RenderWindow& window, const sf::Font& font, const std::string& text,
    float x, float y, float width, float height, const sf::Color& color, bool highlight, bool enabled) {

    sf::RectangleShape button;
    button.setSize({ width, height });
    button.setPosition(x, y);

    sf::Color baseColor = enabled ? sf::Color::White : sf::Color(200, 200, 200);
    sf::Color outlineColor = enabled ? color : sf::Color(150, 150, 150);
    sf::Color textColor = enabled ? color : sf::Color(150, 150, 150);

    if (highlight && enabled) {
        button.setFillColor(sf::Color(240, 240, 240));
    }
    else {
        button.setFillColor(baseColor);
    }

    button.setOutlineColor(outlineColor);
    button.setOutlineThickness(2.f);
    window.draw(button);

    sf::Text buttonText;
    buttonText.setFont(font);
    buttonText.setString(text);
    buttonText.setCharacterSize(16);
    buttonText.setFillColor(textColor);

    sf::FloatRect textBounds = buttonText.getLocalBounds();
    buttonText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
    buttonText.setPosition(x + width / 2.0f, y + height / 2.0f - 2);

    window.draw(buttonText);
}

void drawStatusMessage(sf::RenderWindow& window, const sf::Font& font, const std::string& msg, const sf::Color& color, sf::Clock& timer) {
    if (msg.empty()) return;

    if (msg != "PUZZLE COMPLETE!" && timer.getElapsedTime().asSeconds() > 4.0f) {
        return;
    }

    sf::Text statusText;
    statusText.setFont(font);
    statusText.setString(msg);

    if (msg == "PUZZLE COMPLETE!") {
        statusText.setCharacterSize(42);
        statusText.setFillColor(sf::Color(0, 180, 0));
        statusText.setStyle(sf::Text::Bold);


        sf::FloatRect textBounds = statusText.getLocalBounds();
        sf::RectangleShape bg({ textBounds.width + 40, textBounds.height + 20 });
        bg.setFillColor(sf::Color(255, 255, 255, 200));
        bg.setOutlineColor(sf::Color(0, 180, 0));
        bg.setOutlineThickness(3);
        bg.setPosition(WINDOW_SIZE / 2.0f - (textBounds.width + 40) / 2.0f,
            WINDOW_SIZE / 2.0f - (textBounds.height + 20) / 2.0f);
        window.draw(bg);
        statusText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
        statusText.setPosition(WINDOW_SIZE / 2.0f, WINDOW_SIZE / 2.0f);
    }
    else {
        statusText.setCharacterSize(18);
        statusText.setFillColor(color);
        sf::FloatRect textBounds = statusText.getLocalBounds();
        statusText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
        statusText.setPosition(WINDOW_SIZE / 2.0f, WINDOW_SIZE + 70);
    }
    window.draw(statusText);
}