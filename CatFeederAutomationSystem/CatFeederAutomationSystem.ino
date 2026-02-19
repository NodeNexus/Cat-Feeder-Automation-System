/*
 * ESP32 cat feeder
 * Three daily meals, a top-up when the bowl runs low, and a "feed now" button.
 * A daily limit stops a dirty sensor from emptying the hopper.
 */
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include <time.h>
#include "page.h"
#if __has_include("secrets.h")
#include "secrets.h"  // your Wi-Fi details, kept out of Git
#else
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif

const char *TIMEZONE = "IST-5:30";  // POSIX format, India

constexpr uint8_t SERVO_PIN = 18, TRIG_PIN = 5;
constexpr uint8_t ECHO_PIN = 17;  // through a 1k/2k divider, the HC-SR04 answers at 5 V

constexpr int GATE_CLOSED = 0, GATE_OPEN = 120;  // servo angles
constexpr uint32_t PORTION_MS = 1000;            // how long the gate stays open
constexpr float BOWL_FULL_CM = 5, BOWL_EMPTY_CM = 15;
constexpr float TOP_UP_BELOW_PCT = 20;
constexpr uint32_t TOP_UP_GAP_MS = 60UL * 60000;
constexpr uint8_t MAX_FEEDS_PER_DAY = 6;

struct Meal {
  uint16_t minute;  // after midnight
  bool enabled;
};
Meal meals[3] = {{7 * 60, true}, {13 * 60, true}, {20 * 60, true}};
int servedOn[3] = {-1, -1, -1};  // day of the year each meal was last served

Servo gate;
WebServer server(80);
Preferences prefs;
bool gateOpen = false;
uint32_t openedAt = 0;
float level = NAN;
uint8_t feedsToday = 0;
char lastFeed[48] = "Nothing served yet.";

bool clockNow(struct tm &now) {
  return getLocalTime(&now, 0);
}

bool feed(const char *why) {
  if (gateOpen || feedsToday >= MAX_FEEDS_PER_DAY) return false;
  gate.write(GATE_OPEN);
  gateOpen = true;
  openedAt = millis();
  feedsToday++;

  struct tm now;
  if (clockNow(now)) snprintf(lastFeed, sizeof(lastFeed), "Last: %02d:%02d, %s", now.tm_hour, now.tm_min, why);
  else snprintf(lastFeed, sizeof(lastFeed), "Last: %s", why);
  Serial.println(lastFeed);
  return true;
}

void runGate() {
  if (gateOpen && millis() - openedAt >= PORTION_MS) {
    gate.write(GATE_CLOSED);
    gateOpen = false;
  }
}

void readBowl() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  const unsigned long echo = pulseIn(ECHO_PIN, HIGH, 12000);  // about 2 m, far beyond any bowl
  const float distance = echo * 0.0343f / 2;
  if (echo == 0 || distance > BOWL_EMPTY_CM * 2) level = NAN;
  else level = constrain((BOWL_EMPTY_CM - distance) / (BOWL_EMPTY_CM - BOWL_FULL_CM) * 100.0f, 0.0f, 100.0f);
}

void runMeals() {
  static int today = -1;
  struct tm now;
  if (!clockNow(now)) return;
  if (now.tm_yday != today) {
    today = now.tm_yday;
    feedsToday = 0;
  }
  const uint16_t minute = now.tm_hour * 60 + now.tm_min;
  for (int i = 0; i < 3; i++) {
    if (!meals[i].enabled || meals[i].minute != minute || servedOn[i] == today) continue;
    if (feed("scheduled meal")) servedOn[i] = today;
  }
}

void runTopUp() {
  static uint8_t lowReadings = 0;
  static uint32_t lastTopUp = 0;
  static bool toppedUp = false;
  lowReadings = level <= TOP_UP_BELOW_PCT ? min(lowReadings + 1, 5) : 0;  // NaN counts as not low
  if (lowReadings < 5 || (toppedUp && millis() - lastTopUp < TOP_UP_GAP_MS)) return;
  if (feed("bowl was low")) {
    toppedUp = true;
    lastTopUp = millis();
  }
}

// Reads a whole number from the posted form. False if it is missing or out of range.
bool formNumber(const char *name, long low, long high, long &out) {
  const String text = server.arg(name);
  char *end = nullptr;
  out = strtol(text.c_str(), &end, 10);
  return text.length() > 0 && *end == '\0' && out >= low && out <= high;
}

void sendState() {
  struct tm now;
  const bool timeKnown = clockNow(now);
  char clock[9] = "";
  if (timeKnown) strftime(clock, sizeof(clock), "%H:%M:%S", &now);
  JsonDocument doc;
  doc["level"] = level;
  doc["feedsToday"] = feedsToday;
  doc["maxFeeds"] = MAX_FEEDS_PER_DAY;
  doc["lastFeed"] = lastFeed;
  doc["gateOpen"] = gateOpen;
  doc["timeKnown"] = timeKnown;
  doc["time"] = clock;
  for (int i = 0; i < 3; i++) {
    doc["meals"][i]["minute"] = meals[i].minute;
    doc["meals"][i]["enabled"] = meals[i].enabled;
  }
  String body;
  serializeJson(doc, body);
  server.send(200, "application/json", body);
}

void saveMeal() {
  long slot, minute, enabled;
  if (!formNumber("slot", 0, 2, slot) || !formNumber("minute", 0, 1439, minute) || !formNumber("enabled", 0, 1, enabled)) {
    server.send(400, "text/plain", "Check the meal time.");
    return;
  }
  meals[slot] = {(uint16_t)minute, enabled == 1};
  servedOn[slot] = -1;
  prefs.putBytes("meals", meals, sizeof(meals));
  server.send(200, "text/plain", "Saved.");
}

// Everything else keeps working without Wi-Fi. This only prints the address when it connects.
void reportWifi() {
  static bool wasUp = false;
  const bool up = WiFi.status() == WL_CONNECTED;
  if (up && !wasUp) Serial.printf("Open http://%s\n", WiFi.localIP().toString().c_str());
  wasUp = up;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  gate.attach(SERVO_PIN);
  gate.write(GATE_CLOSED);

  prefs.begin("feeder");
  if (prefs.getBytesLength("meals") == sizeof(meals)) prefs.getBytes("meals", meals, sizeof(meals));

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/meal", HTTP_POST, saveMeal);
  server.on("/api/feed", HTTP_POST, []() {
    if (feed("fed by hand")) server.send(200, "text/plain", "Serving now.");
    else server.send(409, "text/plain", gateOpen ? "Already serving." : "Today's limit has been reached.");
  });
  server.begin();
}

void loop() {
  static uint32_t lastCheck = 0;
  server.handleClient();
  reportWifi();
  runGate();
  if (millis() - lastCheck >= 1000) {
    lastCheck = millis();
    readBowl();
    runMeals();
    runTopUp();
  }
  delay(2);
}
