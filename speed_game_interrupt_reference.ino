/*
 * Speed Game - Horizontal Split Screen Edition
 * For Arduino Nano Every - uses attachInterrupt on pins 7 and 8 (supported on Nano Every)
 * Interrupts for both false starts and reactions
 * No reaction time display
 */

#include <Wire.h>
#include <U8g2lib.h>

// Pin Definitions
const int BUTTON_P1 = 7;   // Player 1 button
const int BUTTON_P2 = 8;   // Player 2 button
const int LED_RED   = 3;
const int LED_GREEN = 5;
const int LED_BLUE  = 6;

// LCD I2C Addresses
const int LCD_ADDR_P1 = 0x3C;
const int LCD_ADDR_P2 = 0x3D;

// Displays
U8G2_SSD1306_128X64_NONAME_F_HW_I2C lcd1(U8G2_R0, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C lcd2(U8G2_R0, U8X8_PIN_NONE);

// Win messages - full list
const char* winMessages[] = {
  "BEAST", "FIRE", "INSANE", "SAVAGE", "GODLY",
  "ELITE", "LEGEND", "CLUTCH", "PERFECT", "MONSTER",
  "SICK", "NASTY", "NUCLEAR", "FLAWLESS", "EPIC",
  "SUPREME", "CRUSHING", "RUTHLESS", "DEADLY", "DEMON",
  "UNSTOP", "BLAZING", "KING", "GOAT", "CRACKED",
  "CHAMP", "ACE", "BOSS", "ALPHA", "APEX",
  "ON FIRE", "TOO GOOD", "BUILT", "HIM", "SNIPER",
  "LASER", "MACHINE", "TURBO", "ROCKET", "LIGHTNING",
  "THUNDER", "GENIUS", "WIZARD", "MASTER", "LORD",
  "GOD", "TITAN", "PHENOM", "PRODIGY", "NATURAL",
  "GIFTED", "BLESSED", "CHOSEN", "ANOINTED", "DIVINE",
  "HOLY", "SACRED", "IMMORTAL", "ETERNAL", "INFINITE",
  "OMEGA", "SUPREME", "ULTRA", "MEGA", "HYPER",
  "SUPER", "PRIME", "PEAK", "ZENITH", "SUMMIT",
  "HERO", "WARRIOR", "GLADIATOR", "SPARTAN", "VIKING",
  "SAMURAI", "NINJA", "ASSASSIN", "HUNTER", "PREDATOR",
  "SHARK", "WOLF", "LION", "TIGER", "DRAGON",
  "PHOENIX", "RAPTOR", "VIPER", "COBRA", "SCORPION",
  "LETHAL", "VICIOUS", "BRUTAL", "FIERCE", "MENACE",
  "TERROR", "CHAOS", "HAVOC", "MAYHEM", "CARNAGE",
  "RAMPAGE", "ONSLAUGHT", "BLITZ", "STORM", "TSUNAMI",
  "QUAKE", "ERUPTION", "VOLCANIC", "ATOMIC", "COSMIC"
};

// Lose messages - full list
const char* loseMessages[] = {
  "TRASH", "GARBAGE", "PATHETIC", "WEAK", "SCRUB",
  "AWFUL", "TERRIBLE", "USELESS", "HOPELESS", "SAD",
  "SHAMEFUL", "DISASTER", "JOKE", "CLOWN", "NOOB",
  "WRECKED", "DESTROYED", "OWNED", "BODIED", "SMOKED",
  "FRIED", "COOKED", "BURNT", "TOASTED", "ROASTED",
  "CHOKED", "FUMBLED", "EXPOSED", "FINISHED", "DONE",
  "WASHED", "MID", "BASIC", "BOT", "NPC",
  "GET GOOD", "QUIT", "DELETE", "RETIRE", "YIKES",
  "CRINGE", "L BOZO", "RATIO", "CRY", "COPE",
  "SEETHE", "MAD?", "TILTED", "BRONZE", "PLASTIC",
  "HARDSTUCK", "STUCK", "DOG", "GAPPED", "DIFF",
  "FREE", "EZ", "TOO EZ", "EASY", "CHILD",
  "BABY", "SLOW", "TURTLE", "SNAIL", "FROZEN",
  "BLIND", "ASLEEP", "AFK", "LUCKY", "CARRIED",
  "BOOSTED", "SIT DOWN", "QUIET", "HUSH", "SILENCE",
  "BUSTED", "FAULTY", "FAKE", "PHONY", "FRAUD",
  "FLUKE", "DUSTY", "ANCIENT", "FOSSIL", "RELIC",
  "MUSEUM", "ANTIQUE", "VINTAGE", "DATED", "EXPIRED",
  "MOLDY", "STALE", "ROTTEN", "SPOILED", "SOUR",
  "BITTER", "SALTY", "TOXIC", "VILE", "PUTRID",
  "FOUL", "RANK", "GROSS", "NASTY", "GRIMY",
  "FILTHY", "DIRTY", "MUDDY", "CRUSTY", "RUSTY",
  "DULL", "BLUNT", "SOFT", "LIMP", "FLACCID",
  "FEEBLE", "FRAIL", "FRAGILE", "BRITTLE", "HOLLOW",
  "EMPTY", "VACANT", "VOID", "NULL", "ZERO",
  "ZILCH", "NADA", "NOTHING", "NOBODY", "IRRELEVANT",
  "FORGETTABLE", "INVISIBLE", "PHANTOM", "GHOST", "SHADOW",
  "PEASANT", "SERVANT", "MINION", "PAWN", "FODDER",
  "CANNON", "TARGET", "DUMMY", "PRACTICE", "WARMUP",
  "APPETIZER", "SNACK", "MORSEL", "CRUMB", "DUST",
  "ATOM", "SPECK", "MITE", "GNAT", "FLEA",
  "WORM", "MAGGOT", "SLUG", "LEECH", "PARASITE",
  "FUNGUS", "MOLD", "BACTERIA", "VIRUS", "PLAGUE",
  "DISEASE", "SYMPTOM", "RASH", "ITCH", "BURDEN",
  "ANCHOR", "DEADWEIGHT", "BAGGAGE", "LUGGAGE", "CARGO",
  "FREIGHT", "PACKAGE", "PARCEL", "DELIVERED", "SENT",
  "MAILED", "POSTED", "STAMPED", "SEALED", "PACKED"
};

const int WIN_MSG_COUNT = sizeof(winMessages) / sizeof(winMessages[0]);
const int LOSE_MSG_COUNT = sizeof(loseMessages) / sizeof(loseMessages[0]);

enum GameState {
  GAME_REACTION, GAME_OVER
};

GameState currentState = GAME_REACTION;

int scoreP1 = 0;
int scoreP2 = 0;
int currentRound = 1;
const int MAX_ROUNDS = 10;

// Interrupt variables
volatile bool p1Triggered = false;
volatile bool p2Triggered = false;
volatile bool greenPhaseActive = false;  // Flag for green phase

void p1ButtonISR() {
  if (greenPhaseActive && !p1Triggered) {
    p1Triggered = true;
  }
}

void p2ButtonISR() {
  if (greenPhaseActive && !p2Triggered) {
    p2Triggered = true;
  }
}

// Helpers
void setRGB(int r, int g, int b) {
  analogWrite(LED_RED, r);
  analogWrite(LED_GREEN, g);
  analogWrite(LED_BLUE, b);
}

void initDisplay(U8G2_SSD1306_128X64_NONAME_F_HW_I2C &display, uint8_t address) {
  display.setI2CAddress(address * 2);
  display.begin();
  display.setContrast(128);
}

void drawDivider(U8G2_SSD1306_128X64_NONAME_F_HW_I2C &disp) {
  disp.drawHLine(0, 32, 128);
}

void drawCentered(U8G2_SSD1306_128X64_NONAME_F_HW_I2C &disp, int y, const char* text) {
  int width = disp.getStrWidth(text);
  int x = (128 - width) / 2;
  disp.drawStr(x, y, text);
}

void drawScoreBar(U8G2_SSD1306_128X64_NONAME_F_HW_I2C &disp, int y, int yourScore, int theirScore) {
  const int barWidth = 100;
  const int barHeight = 8;
  const int barX = (128 - barWidth) / 2;
  const int segmentWidth = barWidth / MAX_ROUNDS;

  disp.drawFrame(barX, y, barWidth, barHeight);
  for (int i = 0; i < yourScore; i++) {
    disp.drawBox(barX + i * segmentWidth + 1, y + 1, segmentWidth - 1, barHeight - 2);
  }

  disp.drawFrame(barX, y + barHeight + 4, barWidth, barHeight);
  for (int i = 0; i < theirScore; i++) {
    disp.drawBox(barX + i * segmentWidth + 1, y + barHeight + 5, segmentWidth - 1, barHeight - 2);
  }

  disp.setFont(u8g2_font_5x7_tr);
  disp.drawStr(barX - 14, y + 7, "You");
  disp.drawStr(barX - 14, y + barHeight + 11, "Opp");
}

// Setup
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(BUTTON_P1, INPUT_PULLUP);
  pinMode(BUTTON_P2, INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(BUTTON_P1), p1ButtonISR, FALLING);
  attachInterrupt(digitalPinToInterrupt(BUTTON_P2), p2ButtonISR, FALLING);

  Wire.begin();
  initDisplay(lcd1, LCD_ADDR_P1);
  initDisplay(lcd2, LCD_ADDR_P2);

  setRGB(128, 0, 128);

  lcd1.clearBuffer();
  lcd1.setFont(u8g2_font_6x10_tr);
  drawCentered(lcd1, 15, "REACTION GAME");
  drawDivider(lcd1);
  drawCentered(lcd1, 45, "Player 1");
  lcd1.sendBuffer();

  lcd2.clearBuffer();
  lcd2.setFont(u8g2_font_6x10_tr);
  drawCentered(lcd2, 15, "REACTION GAME");
  drawDivider(lcd2);
  drawCentered(lcd2, 45, "Player 2");
  lcd2.sendBuffer();

  delay(2000);

  randomSeed(millis());

  scoreP1 = 0;
  scoreP2 = 0;
  currentRound = 1;
}

// Loop
void loop() {
  switch (currentState) {
    case GAME_REACTION: playReactionGame(); break;
    case GAME_OVER: handleGameOver(); break;
  }
}

void playReactionGame() {
  static int gamePhase = 0;
  static unsigned long phaseStartTime = 0;
  static unsigned long phaseDelay = 0;

  if (gamePhase == 0) {
    char buf[16];
    sprintf(buf, "Round %d/%d", currentRound, MAX_ROUNDS);

    lcd1.clearBuffer();
    lcd1.setFont(u8g2_font_helvB10_tr);
    drawCentered(lcd1, 15, "REACT!");
    lcd1.setFont(u8g2_font_6x10_tr);
    drawCentered(lcd1, 24, buf);
    drawDivider(lcd1);
    drawScoreBar(lcd1, 38, scoreP1, scoreP2);
    lcd1.sendBuffer();

    lcd2.clearBuffer();
    lcd2.setFont(u8g2_font_helvB10_tr);
    drawCentered(lcd2, 15, "REACT!");
    lcd2.setFont(u8g2_font_6x10_tr);
    drawCentered(lcd2, 24, buf);
    drawDivider(lcd2);
    drawScoreBar(lcd2, 38, scoreP2, scoreP1);
    lcd2.sendBuffer();

    setRGB(255, 0, 0);
    phaseStartTime = millis();
    phaseDelay = random(1500, 2500);
    gamePhase = 1;
    p1Triggered = false;
    p2Triggered = false;
    greenPhaseActive = false;
  } else if (gamePhase == 1) {
    if (p1Triggered || p2Triggered) {
      handleFalseStart();
      gamePhase = 4;
    } else if (millis() - phaseStartTime > phaseDelay) {
      setRGB(255, 255, 0);
      phaseStartTime = millis();
      phaseDelay = random(800, 1500);
      gamePhase = 2;
      p1Triggered = false;
      p2Triggered = false;
    }
  } else if (gamePhase == 2) {
    if (p1Triggered || p2Triggered) {
      handleFalseStart();
      gamePhase = 4;
    } else if (millis() - phaseStartTime > phaseDelay) {
      setRGB(0, 255, 0);
      phaseStartTime = millis();
      gamePhase = 3;
      p1Triggered = false;
      p2Triggered = false;
      greenPhaseActive = true;
    }
  } else if (gamePhase == 3) {
    if (p1Triggered || p2Triggered) {
      greenPhaseActive = false;
      if (p1Triggered && p2Triggered) {
        if (random(2) == 0) {
          scoreP1++;
          showRoundResult(1);
        } else {
          scoreP2++;
          showRoundResult(2);
        }
      } else if (p1Triggered) {
        scoreP1++;
        showRoundResult(1);
      } else {
        scoreP2++;
        showRoundResult(2);
      }
      gamePhase = 4;
    } else if (millis() - phaseStartTime > 3000) {
      greenPhaseActive = false;
      showRoundResult(-1);
      gamePhase = 4;
    }
  } else if (gamePhase = 4) {
    delay(2000);
    currentRound++;
    if (currentRound > MAX_ROUNDS) {
      currentState = GAME_OVER;
    }
    gamePhase = 0;
  }
}

// False start handler
void handleFalseStart() {
  setRGB(255, 0, 0);

  char p1Top[32], p1Bottom[32], p2Top[32], p2Bottom[32];

  if (p1Triggered) {
    if (scoreP1 > 0) scoreP1--;
    sprintf(p1Top, "FALSE START!");
    sprintf(p1Bottom, "Lost point!");
    sprintf(p2Top, "P1 jumped!");
    sprintf(p2Bottom, "Wait...");
  } else if (p2Triggered) {
    if (scoreP2 > 0) scoreP2--;
    sprintf(p1Top, "P2 jumped!");
    sprintf(p1Bottom, "Wait...");
    sprintf(p2Top, "FALSE START!");
    sprintf(p2Bottom, "Lost point!");
  }

  lcd1.clearBuffer();
  lcd1.setFont(u8g2_font_6x10_tr);
  drawCentered(lcd1, 10, p1Top);
  drawDivider(lcd1);
  drawCentered(lcd1, 45, p1Bottom);
  lcd1.sendBuffer();

  lcd2.clearBuffer();
  lcd2.setFont(u8g2_font_6x10_tr);
  drawCentered(lcd2, 10, p2Top);
  drawDivider(lcd2);
  drawCentered(lcd2, 45, p2Bottom);
  lcd2.sendBuffer();
}

// Round result
void showRoundResult(int winner) {
  const char* p1Word;
  const char* p2Word;

  if (winner == 1) {
    p1Word = winMessages[random(WIN_MSG_COUNT)];
    p2Word = loseMessages[random(LOSE_MSG_COUNT)];
  } else if (winner == 2) {
    p1Word = loseMessages[random(LOSE_MSG_COUNT)];
    p2Word = winMessages[random(WIN_MSG_COUNT)];
  } else {
    p1Word = "SLOW";
    p2Word = "SLOW";
  }

  lcd1.clearBuffer();
  lcd1.setFont(strlen(p1Word) > 7 ? u8g2_font_helvB12_tr : u8g2_font_helvB18_tr);
  drawCentered(lcd1, 45, p1Word);
  lcd1.sendBuffer();

  lcd2.clearBuffer();
  lcd2.setFont(strlen(p2Word) > 7 ? u8g2_font_helvB12_tr : u8g2_font_helvB18_tr);
  drawCentered(lcd2, 45, p2Word);
  lcd2.sendBuffer();
}

// Game over
void handleGameOver() {
  char p1Top[32], p1Bottom[32], p2Top[32], p2Bottom[32];

  if (scoreP1 > scoreP2) {
    setRGB(0, 255, 0);
    sprintf(p1Top, "CHAMPION!");
    sprintf(p1Bottom, "%s", winMessages[random(WIN_MSG_COUNT)]);
    sprintf(p2Top, "DEFEATED!");
    sprintf(p2Bottom, "%s", loseMessages[random(LOSE_MSG_COUNT)]);
  } else if (scoreP2 > scoreP1) {
    setRGB(0, 255, 255);
    sprintf(p1Top, "DEFEATED!");
    sprintf(p1Bottom, "%s", loseMessages[random(LOSE_MSG_COUNT)]);
    sprintf(p2Top, "CHAMPION!");
    sprintf(p2Bottom, "%s", winMessages[random(WIN_MSG_COUNT)]);
  } else {
    setRGB(255, 255, 0);
    sprintf(p1Top, "TIE GAME!");
    sprintf(p1Bottom, "Even match");
    sprintf(p2Top, "TIE GAME!");
    sprintf(p2Bottom, "Even match");
  }

  lcd1.clearBuffer();
  lcd1.setFont(u8g2_font_6x10_tr);
  drawCentered(lcd1, 10, p1Top);
  drawDivider(lcd1);
  char score[20];
  sprintf(score, "Final: %d-%d", scoreP1, scoreP2);
  drawCentered(lcd1, 45, score);
  lcd1.sendBuffer();

  lcd2.clearBuffer();
  lcd2.setFont(u8g2_font_6x10_tr);
  drawCentered(lcd2, 10, p2Top);
  drawDivider(lcd2);
  drawCentered(lcd2, 45, score);
  lcd2.sendBuffer();

  delay(3000);

  lcd1.clearBuffer();
  drawCentered(lcd1, 20, p1Bottom);
  lcd1.sendBuffer();

  lcd2.clearBuffer();
  drawCentered(lcd2, 20, p2Bottom);
  lcd2.sendBuffer();

  delay(3000);

  scoreP1 = 0;
  scoreP2 = 0;
  currentRound = 1;
  currentState = GAME_REACTION;
}
