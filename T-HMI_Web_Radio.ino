#include <WiFiManager.h>
#include <HTTPClient.h>
#include <Audio.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>

// --- Pin Definitions ---
// Touch screen controller
#define SCLK_PIN 1
#define MISO_PIN 4
#define MOSI_PIN 3
#define CS_PIN   2
#define TIRQ_PIN 9

// Power enable for the display and touch controller
#define PWR_EN_PIN 10
#define PWR_ON_PIN 14

// I2S audio pins
#define I2S_DOUT 43
#define I2S_BCLK 44
#define I2S_LRC  18

// --- WiFi & Radio ---
WiFiManager myWiFi;

// List of web radio stream URLs
const char* radioURLs[] = {
  "http://stream.otvoreni.hr/otvoreni",
  "http://live.electricfm.com/electricfm",
  "http://stream2.radiotransilvania.ro/Oradea",
  "http://stream2.radiotransilvania.ro/Nagyvarad",
  "http://icecast.luxnet.ua/lux",
  "http://nl.ah.fm/live",
  "http://s4-webradio.rockantenne.de/90er-rock/stream/mp3",
  "https://punk.stream.laut.fm/punk",
  "http://edge76.rdsnet.ro:84/digifm/digifm.mp3",
  "http://edge126.rdsnet.ro:84/profm/profm.mp3",
  "http://edge126.rdsnet.ro:84/profm/dancefm.mp3",
  "http://144.76.106.52:7000/chillout.mp3",
  "https://streaming.radiostreamlive.com/radionylive_devices",
  "http://stream.104.6rtl.com/dance-hits/mp3-192/"

};

// --- Global State Variables ---
const int numberOfChannels = sizeof(radioURLs) / sizeof(radioURLs[0]);
int currentChannel = 0;
int volume = 5;

// --- System Objects & Instances ---
Preferences preferences; // For saving settings to non-volatile storage
TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen ts(CS_PIN, TIRQ_PIN);
Audio audio; // Audio decoder

// --- UI & Layout Constants ---

// Screen dimensions
const int SCREEN_WIDTH = 240;
const int SCREEN_HEIGHT = 320;

// Button dimensions and positions
const int BTN_W = 100;
const int BTN_H = 50;
const int BTN_PADDING = 10;
const int BTN_Y1 = 200;
const int BTN_Y2 = 260;
const int BTN_X1 = 10;
const int BTN_X2 = 130;

// A simple struct to define a rectangular area
struct Rect {
  int x, y, w, h;
};

// Define button areas
Rect prevButton = {BTN_X1, BTN_Y1, BTN_W, BTN_H};
Rect nextButton = {BTN_X2, BTN_Y1, BTN_W, BTN_H};
Rect volDownButton = {BTN_X1, BTN_Y2, BTN_W, BTN_H};
Rect volUpButton = {BTN_X2, BTN_Y2, BTN_W, BTN_H};

// Color palette
#define COLOR_BG      TFT_BLACK
#define COLOR_BTN     TFT_BLUE
#define COLOR_BTN_ALT TFT_DARKGREEN
#define COLOR_BTN_FG  TFT_WHITE
#define COLOR_BTN_PRESSED TFT_DARKGREY
#define COLOR_TEXT    TFT_WHITE
#define COLOR_INFO    TFT_YELLOW

// --- Radio & Audio Functions ---

// Connect to the specified radio stream URL
void connectToRadio(const char* url) {
  Serial.print("Connecting to radio: ");
  Serial.println(url);
  audio.connecttohost(url);
}

// Change the radio channel, save the new station, and connect
void changeChannel(int direction) {
  currentChannel = (currentChannel + direction + numberOfChannels) % numberOfChannels;  // Cycle channels

  // Save the current channel index to NVS
  preferences.begin("radio", false);  // Open in read-write mode
  preferences.putInt("lastStation", currentChannel);  // Save the current channel
  preferences.end();  // Close the preferences

  connectToRadio(radioURLs[currentChannel]);
}

// --- UI Drawing Functions ---

// Draw a button on the screen
void drawButton(const Rect& r, const char* label, uint16_t color) {
  tft.fillRect(r.x, r.y, r.w, r.h, color);
  tft.setCursor(r.x + 25, r.y + 25);
  tft.setTextColor(TFT_WHITE);
  tft.setFreeFont(&FreeMonoBold9pt7b);
  tft.println(label);
}

// Draw all buttons on the screen
void drawButtons() {
  drawButton(prevButton, "Prev", COLOR_BTN);
  drawButton(nextButton, "Next", COLOR_BTN);
  drawButton(volDownButton, "Vol -", COLOR_BTN_ALT);
  drawButton(volUpButton, "Vol +", COLOR_BTN_ALT);
}

// Display current volume level
void displayVolume() {
  tft.fillRect(0, 160, SCREEN_WIDTH, 40, COLOR_BG);  // Clear volume area
  tft.setCursor(10, 175);
  tft.setTextColor(COLOR_TEXT);
  tft.setFreeFont(&FreeMonoBold9pt7b);
  tft.printf("Volume: %d\n", volume);
}

// --- Touch Handling ---

// Helper function to check if a touch point is inside a given rectangle
bool isTouchInside(int x, int y, const Rect& r) {
  return (x >= r.x && x <= (r.x + r.w) && y >= r.y && y <= (r.y + r.h));
}

// Handle touch events
void handleTouchEvent(int x, int y) {
  if (isTouchInside(x, y, prevButton)) {
    drawButton(prevButton, "Prev", COLOR_BTN_PRESSED); // Feedback
    changeChannel(-1); // Prev channel
  } else if (isTouchInside(x, y, nextButton)) {
    drawButton(nextButton, "Next", COLOR_BTN_PRESSED); // Feedback
    changeChannel(1); // Next channel
  } else if (isTouchInside(x, y, volDownButton)) {
    if (volume > 0) {
      volume--;
      audio.setVolume(volume);
      displayVolume();
      drawButton(volDownButton, "Vol -", COLOR_BTN_PRESSED); // Feedback
    }
  } else if (isTouchInside(x, y, volUpButton)) {
    if (volume < 21) {
      volume++;
      audio.setVolume(volume);
      displayVolume();
      drawButton(volUpButton, "Vol +", COLOR_BTN_PRESSED); // Feedback
    }
  }
}

// Check for touch input and handle it
void checkTouch() {
  if (ts.touched()) {
    TS_Point p = ts.getPoint();

    // Raw touch coordinates can be noisy; a small delay can help debounce.
    delay(50);

    // Get a second point to see if the touch is stable
    TS_Point p2 = ts.getPoint();
    if (abs(p.x - p2.x) > 20 || abs(p.y - p2.y) > 20) {
        // Not a stable touch, likely a swipe or noise, so ignore
        return;
    }

    // Map the touch coordinates to the screen coordinates
    // Note: The mapping values might need calibration for your specific screen.
    // XPT2046 min/max are ~180-3850, TFT is 0-240
    // YPT2046 min/max are ~240-3850, TFT is 0-320
    int x = map(p.x, 200, 3800, 0, SCREEN_WIDTH);
    int y = map(p.y, 200, 3800, 0, SCREEN_HEIGHT);

    handleTouchEvent(x, y);

    // Redraw buttons to restore their original color after feedback
    delay(100); // Wait a moment to show the pressed color
    drawButtons();
  }
}

// --- Core Functions ---

// Callback function to handle audio stream metadata
void audio_info(const char* info) {
  Serial.print("Info: ");
  Serial.println(info);

  const char* nameTag = "icy-name:";
  char* nameStart = strstr((char*)info, nameTag);
  if (nameStart) {
    nameStart += strlen(nameTag);
    char* nameEnd = strstr(nameStart, "\n");
    if (nameEnd) *nameEnd = '\0';
    Serial.print("Channel Name: ");
    Serial.println(nameStart);

    tft.fillRect(0, 20, SCREEN_WIDTH, 50, COLOR_BG);  // Clear area
    tft.setCursor(0, 30);
    tft.setTextColor(COLOR_TEXT);
    tft.setFreeFont(&FreeMonoBold9pt7b);
    tft.println(nameStart);
  }

  const char* titleTag = "StreamTitle=";
  char* titleStart = strstr((char*)info, titleTag);
  if (titleStart) {
    titleStart += strlen(titleTag);
    char* titleEnd = strstr(titleStart, ";");
    if (titleEnd) *titleEnd = '\0';
    Serial.print("Stream Title: ");
    Serial.println(titleStart);

    tft.fillRect(0, 80, SCREEN_WIDTH, 70, COLOR_BG);  // Clear area
    tft.setCursor(0, 90);
    tft.setTextColor(COLOR_INFO);
    tft.setFreeFont(&FreeMono9pt7b);
    tft.println(titleStart);
  }
}
// Show message for no Wi-Fi connection
void show_Message_No_Connection(WiFiManager* myWiFi) {
  tft.fillScreen(TFT_NAVY);
  tft.setTextColor(COLOR_INFO);
  tft.setCursor(10, 10);
  tft.setFreeFont(&FreeMono9pt7b);
  tft.println(F("WiFi: no connection.\nConnect to hotspot 'My_Radio'\nand open a browser\nat 192.168.4.1\nto enter network credentials."));
}

// Initial setup function, runs once at startup
void setup() {
  // Power on the display and touch controller
  pinMode(PWR_ON_PIN, OUTPUT);
  digitalWrite(PWR_ON_PIN, HIGH);
  
  Serial.begin(115200);
  delay(1000);

  pinMode(PWR_EN_PIN, OUTPUT);
  digitalWrite(PWR_EN_PIN, HIGH);

  // SPI initialization for touch screen
  SPI.begin(SCLK_PIN, MISO_PIN, MOSI_PIN);
  ts.begin();

  ts.setRotation(0);
  while (!Serial && (millis() <= 1000));

  // TFT display setup
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_TEXT);

  // Wi-Fi setup
  myWiFi.setAPCallback(show_Message_No_Connection);
  myWiFi.autoConnect("My_Radio");

  // Initialize Preferences
  preferences.begin("radio", true);  // "radio" is the namespace, true means read-only mode

  // Load the last saved station index (default to 0 if not set)
  currentChannel = preferences.getInt("lastStation", 0);
  preferences.end();  // Close the preferences to save memory

  // I2S setup for audio
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(volume);

  // Connect to the last saved radio station
  connectToRadio(radioURLs[currentChannel]);

  // Draw buttons on screen
  drawButtons();
  displayVolume();
}

// Main loop, runs repeatedly
void loop() {
  audio.loop();  // Must be called regularly to keep audio playing
  checkTouch();  // Check for and handle touch screen inputs
}

