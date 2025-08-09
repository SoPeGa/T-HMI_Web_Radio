#include <WiFiManager.h>
#include <HTTPClient.h>
#include <Audio.h>
#include <TFT_eSPI.h>   // TFT display library
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>  // Biblioteca pentru stocarea in NVS (non-volatile storage)

// Pin definitions
#define SCLK_PIN 1
#define MISO_PIN 4
#define MOSI_PIN 3
#define CS_PIN   2
#define TIRQ_PIN 9
#define PWR_EN_PIN 10
#define PWR_ON_PIN 14
#define I2S_DOUT 43
#define I2S_BCLK 44
#define I2S_LRC 18

// Color constants
#define COLOR_BACKGROUND TFT_BLACK
#define COLOR_BUTTON_PREV_NEXT TFT_BLUE
#define COLOR_BUTTON_VOL TFT_DARKGREEN
#define COLOR_BUTTON_FEEDBACK TFT_DARKBLUE
#define COLOR_TEXT TFT_WHITE
#define COLOR_TITLE TFT_YELLOW
#define COLOR_STATION TFT_WHITE

// Touch calibration constants
// These values may need to be adjusted for your specific display
#define X_MIN 200
#define X_MAX 3800
#define Y_MIN 200
#define Y_MAX 3800

// Debounce delay for touch input
#define DEBOUNCE_DELAY 250

// WiFi Connection
WiFiManager myWiFi;

// Radio URLs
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

//Constant definitions
const int numberOfChannels = sizeof(radioURLs) / sizeof(radioURLs[0]);
int currentChannel = 0;
int volume = 5;
unsigned long lastTouchTime = 0;

// Button structure
struct Button {
  int x, y, w, h;
  const char* label;
  uint16_t color;
  void (*action)();
};

// Forward declaration of button actions
void prevChannelAction();
void nextChannelAction();
void volDownAction();
void volUpAction();

// Button definitions
Button buttons[] = {
  {10, 200, 100, 50, "Prev", COLOR_BUTTON_PREV_NEXT, prevChannelAction},
  {130, 200, 100, 50, "Next", COLOR_BUTTON_PREV_NEXT, nextChannelAction},
  {10, 260, 100, 50, "Vol -", COLOR_BUTTON_VOL, volDownAction},
  {130, 260, 100, 50, "Vol +", COLOR_BUTTON_VOL, volUpAction}
};
const int numButtons = sizeof(buttons) / sizeof(buttons[0]);

// Preferences object for saving the last station
Preferences preferences;

// TFT display and touch screen instances
TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen ts(CS_PIN, TIRQ_PIN);

// Audio object for decoding
Audio audio;

// Draw a single button
void drawButton(const Button& b, uint16_t color) {
  tft.fillRect(b.x, b.y, b.w, b.h, color);
  tft.setCursor(b.x + (b.w - strlen(b.label) * 12) / 2, b.y + (b.h - 16) / 2); // Centered text
  tft.setTextColor(COLOR_TEXT);
  tft.setFreeFont(&FreeMonoBold9pt7b);
  tft.print(b.label);
}

// Draw all buttons
void drawButtons() {
  for (int i = 0; i < numButtons; i++) {
    drawButton(buttons[i], buttons[i].color);
  }
}

// Display current volume level
void displayVolume() {
  tft.fillRect(0, 160, tft.width(), 40, COLOR_BACKGROUND);  // Clear volume area
  tft.setCursor(10, 175);
  tft.setTextColor(COLOR_TEXT);
  tft.setFreeFont(&FreeMonoBold9pt7b);
  tft.printf("Volume: %d", volume);
}

// Connect to the current radio stream
void connectToRadio(const char* url) {
  Serial.print("Connecting to radio: ");
  Serial.println(url);
  audio.connecttohost(url);
}

// Change the radio channel
void changeChannel(int direction) {
  currentChannel = (currentChannel + direction + numberOfChannels) % numberOfChannels;  // Cycle channels

  // Save the current channel index to NVS
  preferences.begin("radio", false);  // Open in read-write mode
  preferences.putInt("lastStation", currentChannel);  // Save the current channel
  preferences.end();  // Close the preferences

  connectToRadio(radioURLs[currentChannel]);
}

// Button action functions
void prevChannelAction() {
  changeChannel(-1);
}

void nextChannelAction() {
  changeChannel(1);
}

void volDownAction() {
  if (volume > 0) {
    volume--;
    audio.setVolume(volume);
    displayVolume();
  }
}

void volUpAction() {
  if (volume < 21) {
    volume++;
    audio.setVolume(volume);
    displayVolume();
  }
}

// Check for touch input and handle it
void checkTouch() {
  if (millis() - lastTouchTime > DEBOUNCE_DELAY && ts.touched()) {
    lastTouchTime = millis();
    TS_Point p = ts.getPoint();

    // Map the touch coordinates to the screen coordinates
    int x = map(p.x, X_MIN, X_MAX, 0, tft.width());
    int y = map(p.y, Y_MIN, Y_MAX, 0, tft.height());

    for (int i = 0; i < numButtons; i++) {
      if (x >= buttons[i].x && x <= (buttons[i].x + buttons[i].w) &&
          y >= buttons[i].y && y <= (buttons[i].y + buttons[i].h)) {

        drawButton(buttons[i], COLOR_BUTTON_FEEDBACK); // Visual feedback
        buttons[i].action();
        delay(100); // Keep feedback visible for a short time
        drawButton(buttons[i], buttons[i].color); // Restore button color
        break; // Exit after finding the first button
      }
    }
  }
}

// Handle metadata from audio stream
void audio_info(const char* info) {
  Serial.print("info: ");
  Serial.println(info);

  // Helper function to extract metadata
  auto extractMetadata = [&](const char* tag, char* buffer, size_t bufferSize) {
    const char* start = strstr(info, tag);
    if (start) {
      start += strlen(tag);
      const char* end = strstr(start, tag == "StreamTitle=" ? ";" : "\n");
      if (!end) end = start + strlen(start);

      size_t len = end - start;
      if (len > bufferSize - 1) len = bufferSize - 1;

      strncpy(buffer, start, len);
      buffer[len] = '\0';
      return true;
    }
    return false;
  };

  char stationName[64];
  if (extractMetadata("icy-name:", stationName, sizeof(stationName))) {
    Serial.print("Channel Name: ");
    Serial.println(stationName);

    tft.fillRect(0, 20, tft.width(), 50, COLOR_BACKGROUND);  // Clear area
    tft.setCursor(0, 30);
    tft.setTextColor(COLOR_STATION);
    tft.setFreeFont(&FreeMonoBold9pt7b);
    tft.println(stationName);
  }

  char streamTitle[128];
  if (extractMetadata("StreamTitle=", streamTitle, sizeof(streamTitle))) {
    Serial.print("Stream Title: ");
    Serial.println(streamTitle);

    tft.fillRect(0, 80, tft.width(), 70, COLOR_BACKGROUND);  // Clear area
    tft.setCursor(0, 90);
    tft.setTextColor(COLOR_TITLE);
    tft.setFreeFont(&FreeMono9pt7b);
    tft.println(streamTitle);
  }
}
// Show message for no Wi-Fi connection
void show_Message_No_Connection(WiFiManager* myWiFiManager) {
  tft.fillScreen(TFT_NAVY);
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(10, 10);
  tft.setFreeFont(&FreeMono9pt7b);
  tft.println(F("WiFi: no connection.\nConnect to hotspot 'My_Radio'\nand open a browser\nat 192.168.4.1\nto enter network credentials."));
}

// Setup function
void setup() {
  // Power pin enable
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

  // TFT display setup
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(COLOR_BACKGROUND);
  tft.setTextColor(COLOR_TEXT);

  // Wi-Fi setup
  myWiFi.setAPCallback(show_Message_No_Connection);
  if (!myWiFi.autoConnect("My_Radio")) {
    Serial.println("Failed to connect and hit timeout");
    ESP.restart();
  }

  // Initialize Preferences and load last station
  preferences.begin("radio", true);  // "radio" is the namespace, read-only
  currentChannel = preferences.getInt("lastStation", 0);
  preferences.end();

  // I2S setup for audio
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(volume);

  // Connect to the last saved radio station
  connectToRadio(radioURLs[currentChannel]);

  // Draw UI
  drawButtons();
  displayVolume();
}

// Main loop function
void loop() {
  audio.loop();  // Audio playback loop
  checkTouch();  // Check for touch inputs
}

