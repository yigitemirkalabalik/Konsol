// TowerDefense.h - Tower Defense Oyunu (Güncellenmiş)
#ifndef TOWERDEFENSE_H
#define TOWERDEFENSE_H

namespace TD {
  // Oyun alanı (Dikdörtgen - aşağı uzatılmış)
  #define CENTER_X 32
  #define CENTER_Y 55  // Daha aşağı (52'den 55'e)
  #define CENTER_WIDTH 20   // Genişlik (yatay)
  #define CENTER_HEIGHT 28  // Yükseklik (dikey - uzatıldı!)
  #define ENEMY_ORBIT_SIZE 36
  #define SPAWN_X (CENTER_X - ENEMY_ORBIT_SIZE/2 - 2)
  #define SPAWN_Y (CENTER_Y - ENEMY_ORBIT_SIZE/2 - 2)
  
  enum HeroType {
    HERO_NONE = 0,
    HERO_MELEE,
    HERO_RANGED,
    HERO_WIZARD
  };
  
  struct HeroStats {
    int baseDamage;     // Temel hasar (level 0)
    int attackSpeed;
    int range;
    int cost;
  };
  
  const HeroStats HERO_DATA[4] = {
    {0, 0, 0, 0},
    {30, 1500, 25, 80},      // MELEE
    {8, 900, 30, 80},        // RANGED: Range 38'den 30'a düşürüldü
    {10, 1200, 32, 100}      // WIZARD
  };
  
  struct Hero {
    HeroType type;
    int slotIndex;
    unsigned long lastAttack;
    int level;  // YENİ: 0, 1, 2, 3 (max 3 upgrade)
  };
  
  #define MAX_HERO_SLOTS 12  // 9'dan 12'ye çıkarıldı (4 satır x 3 sütun)
  Hero heroes[MAX_HERO_SLOTS];
  
  // Upgrade text animasyonu için
  struct UpgradeText {
    bool active;
    int heroSlot;
    unsigned long startTime;
  };
  UpgradeText upgradeText;
  
  struct Projectile {
    bool active;
    float x, y;
    int targetEnemy;
    float speed;
    HeroType sourceType;
    int heroLevel;  // Hasar hesabı için
  };
  
  #define MAX_PROJECTILES 15
  Projectile projectiles[MAX_PROJECTILES];
  
  struct MeleeAnim {
    bool active;
    int heroSlot;
    int frame;
  };
  MeleeAnim meleeAnim;
  
  enum EnemyType {
    ENEMY_BASIC,
    ENEMY_BOSS
  };
  
  struct Enemy {
    float position;
    int hp;
    int maxHp;
    bool active;
    float speed;
    EnemyType type;
  };
  
  #define MAX_ENEMIES 12
  Enemy enemies[MAX_ENEMIES];
  
  // Oyun değişkenleri
  int wave = 1;
  int score = 0;
  int money = 80;
  int maxWave = 0;
  bool gameStarted = false;
  bool gameOver = false;
  unsigned long lastSpawn = 0;
  unsigned long waveStartTime = 0;
  int enemiesSpawned = 0;
  int enemiesPerWave = 5;
  bool bossSpawned = false;
  bool waveTransition = false;
  unsigned long waveTransitionStart = 0;
  
  // UI
  int selectedSlot = 0;
  HeroType selectedHeroType = HERO_MELEE;
  
  void spawnEnemy(EnemyType type);
  void updateEnemies();
  void updateHeroes();
  void updateProjectiles();
  void drawGame();
  void drawGameOver();
  void drawWaveTransition();
  int getSlotX(int slot);
  int getSlotY(int slot);
  void getEnemyPosition(float pos, int &x, int &y);
  void fireProjectile(int heroSlot, int enemyIndex, HeroType type, int level);
  void playSound(int freq, int duration);
  void loadMaxWave();
  void saveMaxWave();
  int getHeroDamage(HeroType type, int level);
  void upgradeHero(int slot);
  
  int getHeroDamage(HeroType type, int level) {
    // Her level +%40 hasar artışı
    int baseDmg = HERO_DATA[type].baseDamage;
    return baseDmg + (baseDmg * level * 40 / 100);
  }
  
  void upgradeHero(int slot) {
    if (heroes[slot].type == HERO_NONE) return;
    if (heroes[slot].level >= 3) {
      playSound(200, 100);  // Max level sesi
      return;
    }
    
    int upgradeCost = HERO_DATA[heroes[slot].type].cost / 2;
    if (money < upgradeCost) {
      playSound(200, 100);  // Para yok sesi
      return;
    }
    
    money -= upgradeCost;
    heroes[slot].level++;
    
    // Upgrade text animasyonu başlat
    upgradeText.active = true;
    upgradeText.heroSlot = slot;
    upgradeText.startTime = millis();
    
    playSound(1000, 100);  // Upgrade sesi
  }
  
  void init() {
    loadMaxWave();
    
    for (int i = 0; i < MAX_ENEMIES; i++) {
      enemies[i].active = false;
    }
    for (int i = 0; i < MAX_HERO_SLOTS; i++) {
      heroes[i].type = HERO_NONE;
      heroes[i].slotIndex = i;
      heroes[i].lastAttack = 0;
      heroes[i].level = 0;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
      projectiles[i].active = false;
    }
    
    upgradeText.active = false;
    meleeAnim.active = false;
    wave = 1;
    score = 0;
    money = 80;
    gameStarted = true;  // DİREKT BAŞLA
    gameOver = false;
    enemiesSpawned = 0;
    bossSpawned = false;
    waveTransition = true;  // Wave geçişi ile başla
    waveTransitionStart = millis();
    selectedSlot = 0;
    selectedHeroType = HERO_MELEE;
    
    // Oyun başlama sesi
    playSound(800, 100);
  }
  
  void run() {
    if (waveTransition) {
      drawWaveTransition();
      if (millis() - waveTransitionStart > 2000) {
        waveTransition = false;
        waveStartTime = millis();
      }
      return;
    }
    
    if (gameOver) {
      drawGameOver();
      return;
    }
    
    // ANA MENÜYE DÖN: Rotate + Down
    if (digitalRead(BTN_ROTATE) == LOW && digitalRead(BTN_DOWN) == LOW) {
      delay(200);  // Kazara basma önleme
      
      // Hala ikisi de basılı mı?
      if (digitalRead(BTN_ROTATE) == LOW && digitalRead(BTN_DOWN) == LOW) {
        init();
        currentState = MAIN_MENU;
        
        // Butonlar release edilene kadar bekle
        while(digitalRead(BTN_ROTATE) == LOW || digitalRead(BTN_DOWN) == LOW) {
          delay(10);
        }
        delay(500);  // Ekstra güvenlik (tekrar girme önleme)
        return;
      }
    }
    
    // KONTROLLER
    static unsigned long lastInput = 0;
    if (millis() - lastInput > 150) {
      // Sol/Sağ: Slot seç
      if (digitalRead(BTN_LEFT) == LOW) {
        selectedSlot--;
        if (selectedSlot < 0) selectedSlot = MAX_HERO_SLOTS - 1;
        playSound(400, 30);
        lastInput = millis();
      }
      if (digitalRead(BTN_RIGHT) == LOW) {
        selectedSlot++;
        if (selectedSlot >= MAX_HERO_SLOTS) selectedSlot = 0;
        playSound(400, 30);
        lastInput = millis();
      }
      
      // Rotate: Hero tipi değiştir
      if (digitalRead(BTN_ROTATE) == LOW) {
        if (selectedHeroType == HERO_MELEE) {
          selectedHeroType = HERO_RANGED;
        } else if (selectedHeroType == HERO_RANGED) {
          selectedHeroType = HERO_WIZARD;
        } else {
          selectedHeroType = HERO_MELEE;
        }
        playSound(600, 50);
        lastInput = millis();
      }
      
      // Down: Hero yerleştir/kaldır
      if (digitalRead(BTN_DOWN) == LOW) {
        if (heroes[selectedSlot].type != HERO_NONE) {
          int refund = HERO_DATA[heroes[selectedSlot].type].cost / 2;
          // Upgrade refund ekle
          refund += (heroes[selectedSlot].level * HERO_DATA[heroes[selectedSlot].type].cost / 2);
          money += refund;
          heroes[selectedSlot].type = HERO_NONE;
          heroes[selectedSlot].level = 0;
          playSound(300, 80);
        } else {
          int cost = HERO_DATA[selectedHeroType].cost;
          if (money >= cost) {
            heroes[selectedSlot].type = selectedHeroType;
            heroes[selectedSlot].level = 0;
            money -= cost;
            playSound(700, 80);
          } else {
            playSound(200, 100);
          }
        }
        lastInput = millis();
      }
      
      // UPGRADE butonu (YENİ)
      if (digitalRead(BTN_UPG) == LOW) {
        upgradeHero(selectedSlot);
        lastInput = millis();
      }
    }
    
    // Düşman spawn
    if (enemiesSpawned < enemiesPerWave && millis() - lastSpawn > 2500) {
      spawnEnemy(ENEMY_BASIC);
      enemiesSpawned++;
      lastSpawn = millis();
    }
    
    // Boss spawn
    if (enemiesSpawned >= enemiesPerWave && !bossSpawned) {
      spawnEnemy(ENEMY_BOSS);
      bossSpawned = true;
      playSound(150, 200);
    }
    
    // Wave tamamlandı mı?
    bool allDead = true;
    for (int i = 0; i < MAX_ENEMIES; i++) {
      if (enemies[i].active) {
        allDead = false;
        break;
      }
    }
    if (allDead && bossSpawned) {
      wave++;
      if (wave > maxWave) {
        maxWave = wave;
        saveMaxWave();
      }
      enemiesSpawned = 0;
      bossSpawned = false;
      enemiesPerWave += 1;
      waveTransition = true;
      waveTransitionStart = millis();
      playSound(1000, 150);
    }
    
    updateEnemies();
    updateHeroes();
    updateProjectiles();
    drawGame();
  }
  
  void spawnEnemy(EnemyType type) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
      if (!enemies[i].active) {
        enemies[i].active = true;
        enemies[i].position = 0.0;
        enemies[i].type = type;
        
        if (type == ENEMY_BOSS) {
          enemies[i].maxHp = 120 + (wave * 60);
          // HIZ ARTIŞI DAHA YAVAS (0.001 yerine 0.0005)
          enemies[i].speed = 0.007 + (wave * 0.0005);
        } else {
          enemies[i].maxHp = 50 + (wave * 15);
          // HIZ ARTIŞI DAHA YAVAS (0.003 yerine 0.0015)
          enemies[i].speed = 0.012 + (wave * 0.0015);
        }
        enemies[i].hp = enemies[i].maxHp;
        break;
      }
    }
  }
  
  void getEnemyPosition(float pos, int &x, int &y) {
    int side = (int)pos;
    float t = pos - side;
    int halfSize = ENEMY_ORBIT_SIZE / 2;
    
    if (side == 0) {
      x = CENTER_X - halfSize + t * ENEMY_ORBIT_SIZE;
      y = CENTER_Y - halfSize;
    } else if (side == 1) {
      x = CENTER_X + halfSize;
      y = CENTER_Y - halfSize + t * ENEMY_ORBIT_SIZE;
    } else if (side == 2) {
      x = CENTER_X + halfSize - t * ENEMY_ORBIT_SIZE;
      y = CENTER_Y + halfSize;
    } else {
      x = CENTER_X - halfSize;
      y = CENTER_Y + halfSize - t * ENEMY_ORBIT_SIZE;
    }
  }
  
  void updateEnemies() {
    for (int i = 0; i < MAX_ENEMIES; i++) {
      if (enemies[i].active) {
        enemies[i].position += enemies[i].speed;
        if (enemies[i].position >= 4.0) enemies[i].position -= 4.0;
        
        if (enemies[i].hp <= 0) {
          enemies[i].active = false;
          if (enemies[i].type == ENEMY_BOSS) {
            money += 60;
            score += 100;
          } else {
            money += 12;
            score += 10;
          }
          playSound(250, 60);
        }
      }
    }
  }
  
  int getSlotX(int slot) {
    // 12 slot: 4 satır x 3 sütun (aşağı doğru genişledi)
    int col = slot % 3;
    if (col == 0) return CENTER_X - CENTER_WIDTH/2;
    if (col == 1) return CENTER_X;
    return CENTER_X + CENTER_WIDTH/2;
  }
  
  int getSlotY(int slot) {
    // 4 satır: 0-2 (üst), 3-5 (üst-orta), 6-8 (alt-orta), 9-11 (alt)
    int row = slot / 3;
    int spacing = CENTER_HEIGHT / 3;  // 28/3 ≈ 9 pixel aralık
    if (row == 0) return CENTER_Y - CENTER_HEIGHT/2;
    if (row == 1) return CENTER_Y - CENTER_HEIGHT/2 + spacing;
    if (row == 2) return CENTER_Y - CENTER_HEIGHT/2 + spacing*2;
    return CENTER_Y + CENTER_HEIGHT/2;  // row 3
  }
  
  void fireProjectile(int heroSlot, int enemyIndex, HeroType type, int level) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
      if (!projectiles[i].active) {
        projectiles[i].active = true;
        projectiles[i].x = getSlotX(heroSlot);
        projectiles[i].y = getSlotY(heroSlot);
        projectiles[i].targetEnemy = enemyIndex;
        projectiles[i].speed = 3.0;
        projectiles[i].sourceType = type;
        projectiles[i].heroLevel = level;
        if (type == HERO_WIZARD) {
          playSound(1100, 40);
        } else {
          playSound(900, 30);
        }
        break;
      }
    }
  }
  
  void updateProjectiles() {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
      if (!projectiles[i].active) continue;
      
      int targetIdx = projectiles[i].targetEnemy;
      if (!enemies[targetIdx].active) {
        projectiles[i].active = false;
        continue;
      }
      
      int ex, ey;
      getEnemyPosition(enemies[targetIdx].position, ex, ey);
      
      float dx = ex - projectiles[i].x;
      float dy = ey - projectiles[i].y;
      float dist = sqrt(dx*dx + dy*dy);
      
      if (dist < projectiles[i].speed) {
        // Hedef vuruş
        int damage = getHeroDamage(projectiles[i].sourceType, projectiles[i].heroLevel);
        
        if (projectiles[i].sourceType == HERO_WIZARD) {
          // ALAN HASARI (genişletilmiş: 15'ten 20'ye)
          enemies[targetIdx].hp -= damage;
          for (int e = 0; e < MAX_ENEMIES; e++) {
            if (!enemies[e].active || e == targetIdx) continue;
            int ex2, ey2;
            getEnemyPosition(enemies[e].position, ex2, ey2);
            int areaDist = sqrt(pow(ex2 - ex, 2) + pow(ey2 - ey, 2));
            if (areaDist < 20) {  // 15'ten 20'ye artırıldı
              enemies[e].hp -= damage / 2;
            }
          }
        } else {
          enemies[targetIdx].hp -= damage;
        }
        projectiles[i].active = false;
      } else {
        projectiles[i].x += (dx / dist) * projectiles[i].speed;
        projectiles[i].y += (dy / dist) * projectiles[i].speed;
      }
    }
  }
  
  void updateHeroes() {
    if (meleeAnim.active) {
      meleeAnim.frame++;
      if (meleeAnim.frame > 5) meleeAnim.active = false;
    }
    
    for (int h = 0; h < MAX_HERO_SLOTS; h++) {
      if (heroes[h].type == HERO_NONE) continue;
      
      HeroStats stats = HERO_DATA[heroes[h].type];
      if (millis() - heroes[h].lastAttack < stats.attackSpeed) continue;
      
      int hx = getSlotX(h);
      int hy = getSlotY(h);
      
      int closestEnemy = -1;
      int minDist = 999;
      
      for (int e = 0; e < MAX_ENEMIES; e++) {
        if (!enemies[e].active) continue;
        
        int ex, ey;
        getEnemyPosition(enemies[e].position, ex, ey);
        
        int dist = sqrt(pow(ex - hx, 2) + pow(ey - hy, 2));
        
        if (dist <= stats.range && dist < minDist) {
          minDist = dist;
          closestEnemy = e;
        }
      }
      
      if (closestEnemy != -1) {
        heroes[h].lastAttack = millis();
        
        if (heroes[h].type == HERO_MELEE) {
          int damage = getHeroDamage(HERO_MELEE, heroes[h].level);
          enemies[closestEnemy].hp -= damage;
          meleeAnim.active = true;
          meleeAnim.heroSlot = h;
          meleeAnim.frame = 0;
          playSound(500, 40);
        } else {
          fireProjectile(h, closestEnemy, heroes[h].type, heroes[h].level);
        }
      }
    }
  }
  
  void drawWaveTransition() {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 40);
    display.print("WAVE");
    display.setCursor(25, 70);
    display.print(wave);
    display.display();
  }
  
  void drawGame() {
    display.clearDisplay();
    
    // ÜST HUD: Wave ve Score
    display.setTextSize(1);
    display.setCursor(2, 2);
    display.print("W:");
    display.print(wave);
    
    display.setCursor(28, 2);
    display.print("S:");
    display.print(score);
    
    // ALT HUD: Money ve Hero Cost
    display.setCursor(2, 118);
    display.print("$:");
    display.print(money);
    
    display.setCursor(28, 118);
    if (selectedHeroType == HERO_MELEE) {
      display.print("M");
      display.print(HERO_DATA[HERO_MELEE].cost);
    } else if (selectedHeroType == HERO_RANGED) {
      display.print("R");
      display.print(HERO_DATA[HERO_RANGED].cost);
    } else {
      display.print("W");
      display.print(HERO_DATA[HERO_WIZARD].cost);
    }
    
    // Merkez dikdörtgen (aşağı uzatılmış)
    int cx = CENTER_X - CENTER_WIDTH/2;
    int cy = CENTER_Y - CENTER_HEIGHT/2;
    display.drawRect(cx, cy, CENTER_WIDTH, CENTER_HEIGHT, SSD1306_WHITE);
    
    // Sol üst kapı
    display.fillRect(SPAWN_X, SPAWN_Y, 3, 3, SSD1306_WHITE);
    
    // Hero slotları (12 slot) - Optimized loop
    for (int i = 0; i < MAX_HERO_SLOTS; i++) {
      int sx = getSlotX(i);
      int sy = getSlotY(i);
      
      // Seçili slot vurgula
      if (i == selectedSlot) {
        display.drawCircle(sx, sy, 5, SSD1306_WHITE);
        
        // Preview (tek çizim)
        if (selectedHeroType == HERO_MELEE) {
          display.fillRect(sx - 1, sy - 1, 2, 2, SSD1306_WHITE);
        } else if (selectedHeroType == HERO_RANGED) {
          display.drawRect(sx - 1, sy - 1, 2, 2, SSD1306_WHITE);
        } else {
          display.drawCircle(sx, sy, 1, SSD1306_WHITE);
        }
      }
      
      // Yerleştirilmiş hero
      if (heroes[i].type == HERO_MELEE) {
        display.fillRect(sx - 2, sy - 2, 4, 4, SSD1306_WHITE);
      } else if (heroes[i].type == HERO_RANGED) {
        display.drawRect(sx - 2, sy - 2, 4, 4, SSD1306_WHITE);
      } else if (heroes[i].type == HERO_WIZARD) {
        display.drawCircle(sx, sy, 2, SSD1306_WHITE);
      }
    }
    
    // Upgrade text animasyonu
    if (upgradeText.active) {
      unsigned long elapsed = millis() - upgradeText.startTime;
      if (elapsed < 2000) {
        int hx = getSlotX(upgradeText.heroSlot);
        int hy = getSlotY(upgradeText.heroSlot);
        display.setTextSize(1);
        display.setCursor(hx - 6, hy - 10);
        display.print("+1");
      } else {
        upgradeText.active = false;
      }
    }
    
    // Melee animasyon
    if (meleeAnim.active) {
      int hx = getSlotX(meleeAnim.heroSlot);
      int hy = getSlotY(meleeAnim.heroSlot);
      float dx = hx - CENTER_X;
      float dy = hy - CENTER_Y;
      float baseAngle = atan2(dy, dx) * 180 / PI;
      int swingAngle = baseAngle + (meleeAnim.frame * 15) - 45;
      int len = 7;
      int ex = hx + cos(swingAngle * PI / 180) * len;
      int ey = hy + sin(swingAngle * PI / 180) * len;
      display.drawLine(hx, hy, ex, ey, SSD1306_WHITE);
    }
    
    // Mermiler - Optimized
    for (int i = 0; i < MAX_PROJECTILES; i++) {
      if (projectiles[i].active) {
        display.fillRect((int)projectiles[i].x - 1, (int)projectiles[i].y - 1, 2, 2, SSD1306_WHITE);
      }
    }
    
    // Düşmanlar - Optimized
    for (int i = 0; i < MAX_ENEMIES; i++) {
      if (enemies[i].active) {
        int ex, ey;
        getEnemyPosition(enemies[i].position, ex, ey);
        
        if (enemies[i].type == ENEMY_BOSS) {
          display.fillRect(ex - 4, ey - 4, 8, 8, SSD1306_WHITE);
          display.drawRect(ex - 4, ey - 4, 8, 8, SSD1306_WHITE);
          // Boss HP bar
          int hpWidth = map(enemies[i].hp, 0, enemies[i].maxHp, 0, 10);
          display.drawLine(ex - 5, ey - 6, ex - 5 + hpWidth, ey - 6, SSD1306_WHITE);
        } else {
          display.fillRect(ex - 2, ey - 2, 4, 4, SSD1306_WHITE);
          // Basic HP bar
          int hpWidth = map(enemies[i].hp, 0, enemies[i].maxHp, 0, 6);
          display.drawLine(ex - 3, ey - 4, ex - 3 + hpWidth, ey - 4, SSD1306_WHITE);
        }
      }
    }
    
    display.display();
  }
  
  void drawGameOver() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(5, 30);
    display.println("Oyun Bitti!");
    display.setCursor(2, 50);
    display.print("Max W: ");
    display.print(maxWave);
    display.setCursor(2, 62);
    display.print("Wave: ");
    display.print(wave);
    display.setCursor(2, 74);
    display.print("Score: ");
    display.print(score);
    display.setCursor(2, 95);
    display.println("Rotate+Down: Exit");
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
          
          init();
          currentState = MAIN_MENU;
          return;
        }
      }
      delay(50);
    }
  }
  
  void loadMaxWave() {
    byte magic = EEPROM.read(12);
    if (magic != 0xCD) {
      EEPROM.write(12, 0xCD);
      EEPROM.writeInt(16, 0);
      EEPROM.commit();
      maxWave = 0;
    } else {
      maxWave = EEPROM.readInt(16);
      if (maxWave < 0 || maxWave > 9999) maxWave = 0;
    }
  }
  
  void saveMaxWave() {
    EEPROM.writeInt(16, maxWave);
    EEPROM.commit();
  }
  
  void playSound(int freq, int duration) {
    playTone(freq, duration);
  }
}

#endif