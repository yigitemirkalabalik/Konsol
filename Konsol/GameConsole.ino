// GameConsole.ino - Ana Dosya
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// Buton pinleri
#define BTN_LEFT 19
#define BTN_RIGHT 5
#define BTN_ROTATE 18
#define BTN_DOWN 14
#define BTN_UPG 32  // Upgrade butonu (GPIO 32)

// Buzzer pin
#define BUZZER_PIN 13
// Potansiyometre pin (analog)
#define POT_PIN 34

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

enum GameState {
  MAIN_MENU,
  TETRIS_GAME,
  TD_GAME
};

GameState currentState = MAIN_MENU;
int selectedGame = 0;
const int totalGames = 2;
int buzzerVolume = 128;  // Ses seviyesi (0-255)

// ============================================
// Buzzer için PWM ton fonksiyonu
// ============================================
void playTone(int baseFrequency, int duration) {
  // Potansiyometreden ses seviyesini oku (0-4095 → 0-255)
  int potValue = analogRead(POT_PIN);
  buzzerVolume = map(potValue, 0, 4095, 0, 255);

  // Değeri sınırla (güvenlik için)
  buzzerVolume = constrain(buzzerVolume, 0, 255);

  // Frekans ayarla
  ledcWriteTone(BUZZER_PIN, baseFrequency);

  // Volume (duty cycle) ayarla
  ledcWrite(BUZZER_PIN, buzzerVolume);

  delay(duration);

  // Sesi kapat
  ledcWrite(BUZZER_PIN, 0);
}

// ============================================
// ANA MENÜ FONKSİYONLARI (Liste Stili)
// ============================================
void showMainMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Başlık
  display.setCursor(20, 10);
  display.println("Games");
  display.drawLine(0, 22, 64, 22, SSD1306_WHITE);

  // Oyun Listesi (numarasız)
  display.setCursor(5, 40);
  if (selectedGame == 0) {
    display.print("> Tower Defense");
  } else {
    display.print("  Tower Defense");
  }

  display.setCursor(5, 55);
  if (selectedGame == 1) {
    display.print("> Tetris");
  } else {
    display.print("  Tetris");
  }

  display.display();
}

void handleMainMenu() {
  static unsigned long lastInput = 0;

  if (millis() - lastInput > 150) {
    // LEFT = Yukarı
    if (digitalRead(BTN_LEFT) == LOW) {
      selectedGame--;
      if (selectedGame < 0) selectedGame = totalGames - 1;
      showMainMenu();
      playTone(400, 80);
      lastInput = millis();
    }
    // RIGHT = Aşağı
    else if (digitalRead(BTN_RIGHT) == LOW) {
      selectedGame++;
      if (selectedGame >= totalGames) selectedGame = 0;
      showMainMenu();
      playTone(400, 80);
      lastInput = millis();
    }
    // DOWN = OYUNU BAŞLAT (TEK TUŞ!)
    else if (digitalRead(BTN_DOWN) == LOW) {
      playTone(600, 100);

      // Önce butonu bekle (oyuna girerken basılı kalmasın)
      while (digitalRead(BTN_DOWN) == LOW) {
        delay(10);
      }
      delay(100);  // Ekstra güvenlik

      // State değiştir (init loop'ta yapılacak)
      if (selectedGame == 0) {
        currentState = TD_GAME;
      } else {
        currentState = TETRIS_GAME;
      }

      lastInput = millis();
    }
  }
}

// ============================================
// OYUN DOSYALARINI DAHİL ET
// ============================================
#include "Tetris.h"
#include "TowerDefense.h"

// ============================================
// ANA SİSTEM
// ============================================
void setup() {
  Serial.begin(115200);
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_ROTATE, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_UPG, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  // PWM setup (ESP32 Core 3.x için - Ses kontrolü)
  ledcAttach(BUZZER_PIN, 2000, 8);  // Pin 13, 2kHz, 8-bit resolution

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED başlatılamadı!");
    while (1)
      ;
  }

  display.setRotation(3);
  EEPROM.begin(64);

  Serial.println("=== GAME CONSOLE ===");
  Serial.println("PWM Volume Control: ACTIVE");

  currentState = MAIN_MENU;
  showMainMenu();
}

void loop() {
  static GameState lastState = MAIN_MENU;

  // State değişti mi kontrol et
  if (currentState != lastState) {
    // Yeni oyuna giriliyorsa init çağır
    if (currentState == TETRIS_GAME && lastState == MAIN_MENU) {
      Tetris::init();
    } else if (currentState == TD_GAME && lastState == MAIN_MENU) {
      TD::init();
    }
    lastState = currentState;
  }

  switch (currentState) {
    case MAIN_MENU:
      handleMainMenu();
      break;
    case TETRIS_GAME:
      Tetris::run();
      // Oyundan çıkıldıysa menüye dön
      if (currentState == MAIN_MENU) {
        // PWM'i yeniden başlat (ses için)
        ledcAttach(BUZZER_PIN, 2000, 8);
        showMainMenu();
        lastState = MAIN_MENU;  // State'i güncelle
      }
      break;
    case TD_GAME:
      TD::run();
      // Oyundan çıkıldıysa menüye dön
      if (currentState == MAIN_MENU) {
        // PWM'i yeniden başlat (ses için)
        ledcAttach(BUZZER_PIN, 2000, 8);
        showMainMenu();
        lastState = MAIN_MENU;  // State'i güncelle
      }
      break;
  }
  delay(10);
}