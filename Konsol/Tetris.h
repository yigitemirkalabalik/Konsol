// Tetris.h - Tetris Oyunu
#ifndef TETRIS_H
#define TETRIS_H

namespace Tetris {
  #define GRID_WIDTH 10
  #define GRID_HEIGHT 18
  #define BLOCK_SIZE 6
  #define GRID_X 2
  #define GRID_Y 10
  
  byte grid[GRID_HEIGHT][GRID_WIDTH];
  
  const byte SHAPES[7][4][4] = {
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
    {{0,0,0,0},{0,1,1,0},{0,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{0,1,0,0},{1,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{1,0,0,0},{1,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{0,0,1,0},{1,1,1,0},{0,0,0,0}}
  };
  
  int currentShape, pieceX, pieceY, nextShape, score;
  byte currentPiece[4][4];
  bool gameOver, gameStarted;
  unsigned long lastFall;
  int shakeOffsetY;
  bool showMotionTrail;
  int trailY;
  int highScore, lastScore;
  
  void spawnPiece();
  bool movePiece(int dx, int dy);
  bool checkCollision(int x, int y);
  void rotatePiece();
  void lockPiece();
  void clearLines();
  void drawGame();
  void showGameOver();
  void screenShake(int intensity);
  void resetGame();
  void wipeAnimation();
  void loadScores();
  void saveScores();
  
  void init() {
    unsigned long seed = 0;
    for (int i = 0; i < 32; i++) {
      seed = seed * 31 + analogRead(0);
      seed ^= (analogRead(1) << 8);
      seed += micros();
      delayMicroseconds(37);
    }
    randomSeed(seed);
    for (int i = 0; i < 50; i++) random(10000);
    
    loadScores();
    memset(grid, 0, sizeof(grid));
    score = 0;
    gameOver = false;
    gameStarted = true;  // DİREKT BAŞLA
    nextShape = random(7);
    shakeOffsetY = 0;
    showMotionTrail = false;
    
    // İlk parçayı spawn et
    spawnPiece();
    lastFall = millis();
    
    // Oyun başlama sesi
    playTone(600, 80);
    delay(100);
    playTone(800, 100);
  }
  
  void run() {
    if (gameOver) {
      showGameOver();
      return;
    }
    
    // ANA MENÜYE DÖN: Rotate + Down
    if (digitalRead(BTN_ROTATE) == LOW && digitalRead(BTN_DOWN) == LOW) {
      delay(200);  // Kazara basma önleme
      
      // Hala ikisi de basılı mı?
      if (digitalRead(BTN_ROTATE) == LOW && digitalRead(BTN_DOWN) == LOW) {
        currentState = MAIN_MENU;
        gameStarted = false;
        
        // Butonlar release edilene kadar bekle
        while(digitalRead(BTN_ROTATE) == LOW || digitalRead(BTN_DOWN) == LOW) {
          delay(10);
        }
        delay(500);  // Ekstra güvenlik (tekrar girme önleme)
        return;
      }
    }
    
    // RESET: Sol + Sağ
    if (digitalRead(BTN_LEFT) == LOW && digitalRead(BTN_RIGHT) == LOW) {
      resetGame();
      return;
    }
    
    static unsigned long lastInput = 0;
    if (millis() - lastInput > 120) {
      if (digitalRead(BTN_LEFT) == LOW) {
        if (movePiece(-1, 0)) {
          playTone(300, 30);  // Hareket sesi
        }
        lastInput = millis();
      }
      if (digitalRead(BTN_RIGHT) == LOW) {
        if (movePiece(1, 0)) {
          playTone(300, 30);  // Hareket sesi
        }
        lastInput = millis();
      }
      if (digitalRead(BTN_ROTATE) == LOW) {
        rotatePiece();
        playTone(500, 40);  // Döndürme sesi
        lastInput = millis();
      }
    }
    
    if (digitalRead(BTN_DOWN) == LOW) {
      showMotionTrail = true;
      while (movePiece(0, 1)) {
        trailY = pieceY - 1;
        drawGame();
        delay(15);
      }
      showMotionTrail = false;
      screenShake(1);
      playTone(400, 60);  // Drop sesi
      lockPiece();
      clearLines();
      spawnPiece();
      if (checkCollision(pieceX, pieceY)) gameOver = true;
      lastFall = millis();
      delay(200);
    }
    
    if (millis() - lastFall > 500) {
      if (!movePiece(0, 1)) {
        playTone(350, 50);  // Auto-lock sesi
        lockPiece();
        clearLines();
        spawnPiece();
        if (checkCollision(pieceX, pieceY)) gameOver = true;
      }
      lastFall = millis();
    }
    
    drawGame();
  }
  
  void spawnPiece() {
    currentShape = nextShape;
    nextShape = random(7);
    memcpy(currentPiece, SHAPES[currentShape], sizeof(currentPiece));
    pieceX = GRID_WIDTH / 2 - 2;
    pieceY = 0;
  }
  
  bool movePiece(int dx, int dy) {
    if (checkCollision(pieceX + dx, pieceY + dy)) return false;
    pieceX += dx;
    pieceY += dy;
    return true;
  }
  
  bool checkCollision(int x, int y) {
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        if (currentPiece[i][j]) {
          int newX = x + j;
          int newY = y + i;
          if (newX < 0 || newX >= GRID_WIDTH || newY >= GRID_HEIGHT) return true;
          if (newY >= 0 && grid[newY][newX]) return true;
        }
      }
    }
    return false;
  }
  
  void rotatePiece() {
    byte temp[4][4];
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        temp[i][j] = currentPiece[3-j][i];
      }
    }
    byte backup[4][4];
    memcpy(backup, currentPiece, sizeof(backup));
    memcpy(currentPiece, temp, sizeof(currentPiece));
    if (checkCollision(pieceX, pieceY)) {
      memcpy(currentPiece, backup, sizeof(currentPiece));
    }
  }
  
  void lockPiece() {
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        if (currentPiece[i][j]) {
          int gridY = pieceY + i;
          int gridX = pieceX + j;
          if (gridY >= 0 && gridY < GRID_HEIGHT && gridX >= 0 && gridX < GRID_WIDTH) {
            grid[gridY][gridX] = 1;
          }
        }
      }
    }
  }
  
  void clearLines() {
    int linesCleared = 0;
    for (int y = GRID_HEIGHT - 1; y >= 0; y--) {
      bool fullLine = true;
      for (int x = 0; x < GRID_WIDTH; x++) {
        if (grid[y][x] == 0) {
          fullLine = false;
          break;
        }
      }
      if (fullLine) {
        linesCleared++;
        for (int yy = y; yy > 0; yy--) {
          for (int x = 0; x < GRID_WIDTH; x++) {
            grid[yy][x] = grid[yy-1][x];
          }
        }
        for (int x = 0; x < GRID_WIDTH; x++) {
          grid[0][x] = 0;
        }
        y++;
      }
    }
    if (linesCleared > 0) {
      score += linesCleared * 10;
      screenShake(1);
      
      // Satır silinme sesi
      if (linesCleared == 1) {
        playTone(600, 80);
      } else if (linesCleared == 2) {
        playTone(700, 100);
      } else if (linesCleared == 3) {
        playTone(800, 120);
      } else {  // 4 satır (Tetris!)
        playTone(1000, 150);
      }
    }
  }
  
  void drawGame() {
    display.clearDisplay();
    int offsetY = GRID_Y + shakeOffsetY;
    
    display.setTextSize(1);
    byte nextPiece[4][4];
    memcpy(nextPiece, SHAPES[nextShape], sizeof(nextPiece));
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        if (nextPiece[i][j]) {
          display.fillRect(2 + j * 2, 1 + i * 2, 1, 1, SSD1306_WHITE);
        }
      }
    }
    
    display.setCursor(42, 1);
    display.print(score);
    
    int gridPixelWidth = GRID_WIDTH * BLOCK_SIZE;
    int gridPixelHeight = GRID_HEIGHT * BLOCK_SIZE;
    display.drawRect(GRID_X - 1, offsetY - 1, gridPixelWidth + 2, gridPixelHeight + 2, SSD1306_WHITE);
    
    for (int y = 0; y < GRID_HEIGHT; y++) {
      for (int x = 0; x < GRID_WIDTH; x++) {
        if (grid[y][x]) {
          display.fillRect(GRID_X + x * BLOCK_SIZE, offsetY + y * BLOCK_SIZE, BLOCK_SIZE - 1, BLOCK_SIZE - 1, SSD1306_WHITE);
        }
      }
    }
    
    int ghostY = pieceY;
    while (!checkCollision(pieceX, ghostY + 1)) {
      ghostY++;
    }
    
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        if (currentPiece[i][j]) {
          int drawX = GRID_X + (pieceX + j) * BLOCK_SIZE;
          int drawY = offsetY + (ghostY + i) * BLOCK_SIZE;
          if (drawY >= offsetY && ghostY != pieceY) {
            display.drawRect(drawX, drawY, BLOCK_SIZE - 1, BLOCK_SIZE - 1, SSD1306_WHITE);
          }
        }
      }
    }
    
    if (showMotionTrail && trailY != pieceY) {
      for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
          if (currentPiece[i][j]) {
            int drawX = GRID_X + (pieceX + j) * BLOCK_SIZE;
            int drawY = offsetY + (trailY + i) * BLOCK_SIZE;
            if (drawY >= offsetY) {
              display.drawPixel(drawX + 2, drawY + 2, SSD1306_WHITE);
            }
          }
        }
      }
    }
    
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        if (currentPiece[i][j]) {
          int drawX = GRID_X + (pieceX + j) * BLOCK_SIZE;
          int drawY = offsetY + (pieceY + i) * BLOCK_SIZE;
          if (drawY >= offsetY) {
            display.fillRect(drawX, drawY, BLOCK_SIZE - 1, BLOCK_SIZE - 1, SSD1306_WHITE);
          }
        }
      }
    }
    
    display.display();
  }
  
  void screenShake(int intensity) {
    for (int i = 0; i < 2; i++) {
      shakeOffsetY = intensity;
      drawGame();
      delay(30);
      shakeOffsetY = 0;
      drawGame();
      delay(30);
    }
  }
  
  void resetGame() {
    wipeAnimation();
    score = 0;
    memset(grid, 0, sizeof(grid));
    gameOver = false;
    randomSeed(micros() * analogRead(0));
    for (int i = 0; i < 30; i++) random(1000);
    nextShape = random(7);
    spawnPiece();
    lastFall = millis();
  }
  
  void wipeAnimation() {
    for (int y = 0; y < 128; y += 4) {
      display.clearDisplay();
      display.fillRect(0, 0, 64, y, SSD1306_BLACK);
      display.display();
      delay(8);
    }
    display.clearDisplay();
    display.display();
  }
  
  void loadScores() {
    byte magic = EEPROM.read(0);
    if (magic != 0xAB) {
      EEPROM.write(0, 0xAB);
      EEPROM.writeInt(4, 0);
      EEPROM.writeInt(8, 0);
      EEPROM.commit();
      highScore = 0;
      lastScore = 0;
    } else {
      highScore = EEPROM.readInt(4);
      lastScore = EEPROM.readInt(8);
      if (highScore < 0 || highScore > 9999) highScore = 0;
      if (lastScore < 0 || lastScore > 9999) lastScore = 0;
    }
  }
  
  void saveScores() {
    lastScore = score;
    if (score > highScore) {
      highScore = score;
    }
    EEPROM.writeInt(4, highScore);
    EEPROM.writeInt(8, lastScore);
    EEPROM.commit();
  }
  
  void showGameOver() {
    saveScores();
    
    // Game Over sesi
    playTone(200, 100);
    delay(100);
    playTone(150, 150);
    
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(2, 15);
    display.println("GAME");
    display.setCursor(2, 35);
    display.println("OVER");
    display.setTextSize(1);
    display.setCursor(2, 60);
    display.print("High: ");
    display.print(highScore);
    display.setCursor(2, 72);
    display.print("Last: ");
    display.print(lastScore);
    display.setCursor(2, 90);
    display.print("Rotate+Down: Exit");
    display.display();
    
    // Rotate + Down ile çık
    while(true) {
      if (digitalRead(BTN_ROTATE) == LOW && digitalRead(BTN_DOWN) == LOW) {
        delay(200);  // Kazara basma önleme
        if (digitalRead(BTN_ROTATE) == LOW && digitalRead(BTN_DOWN) == LOW) {
          // Butonlar release edilene kadar bekle
          while(digitalRead(BTN_ROTATE) == LOW || digitalRead(BTN_DOWN) == LOW) {
            delay(10);
          }
          delay(500);  // Ekstra güvenlik
          
          currentState = MAIN_MENU;
          return;
        }
      }
      delay(50);
    }
  }
}

#endif