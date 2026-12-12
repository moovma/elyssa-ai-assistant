/*
 * =====================================================================================
 *  ELYSSA AI ASSISTANT - ask questions in the Serial Monitor, Elyssa answers
 * =====================================================================================
 *
 *  Board:   Tools > Board > Moovma > Elyssa
 *  Library: ArduinoJson (Sketch > Include Library > Manage Libraries > "ArduinoJson")
 *  Monitor: 115200 baud, line ending "Newline" (or "Both NL & CR")
 *
 *  WHAT IT DOES
 *  ------------
 *  1. The first time, it asks for your Wi-Fi name, Wi-Fi password and a free Gemini API
 *     key, and saves them in Elyssa's flash memory (asked only once).
 *  2. It connects to the internet.
 *  3. You type a question, press Enter. Elyssa sends it to Google's Gemini AI, which can
 *     search Google for fresh information (like Google's "AI Mode"), and prints the answer.
 *  4. It remembers the conversation, so you can ask follow-up questions.
 *
 *  IT IS FREE
 *  ----------
 *  Get a key at https://aistudio.google.com/apikey (Google account, no credit card).
 *  The free tier allows a limited number of questions per day (about 20 in late 2026; Google changes it). If you reach the
 *  limit, Elyssa tells you; it works again the next day. Free-tier questions may be used by
 *  Google to improve its products: do not type private information.
 *
 *  COMMANDS (type them like a question)
 *    /teach <fact>   teach Elyssa something she keeps forever, e.g.
 *                    /teach Bejaoui Hamza is my father, he created me
 *    /memory         list what she was taught
 *    /forget 2       forget fact number 2 (/forget all = everything)
 *    /new     start a new conversation (forget the previous questions)
 *    /setup   enter Wi-Fi and key again
 *    /help    show the commands
 *
 *  HOW IT TALKS TO THE AI (the big picture)
 *  ----------------------------------------
 *    Elyssa --HTTPS--> generativelanguage.googleapis.com/v1beta/interactions
 *    We send a small JSON text:  {"model": "...", "input": "your question", ...}
 *    Google answers with JSON that contains the answer text.
 *    Google keeps the conversation on its side: we only send back the "id" of the previous
 *    answer, so Elyssa does not need to store the whole conversation in its small memory.
 */

#include <WiFi.h>
#include <NetworkClientSecure.h>  // HTTPS: encrypted connection, checks Google's certificate
#include <HTTPClient.h>           // sends web requests (POST) and reads the reply
#include <Preferences.h>          // saves Wi-Fi and key in flash, kept after power off
#include <ArduinoJson.h>          // builds and reads JSON text easily

// =====================================================================================
//  SETTINGS - you can change these
// =====================================================================================

// gemini-2.5-flash-lite: free WITH Google Search (about 20 questions per day in late 2026).
// For more "intelligence" without Google Search, use "gemini-3.8-flash" and set
// USE_GOOGLE_SEARCH to false (also free).
const char *MODEL = "gemini-2.5-flash-lite";
const bool USE_GOOGLE_SEARCH = true;

// ELYSSA'S PERSONALITY
// This text is sent to the AI before every question. It decides WHO is talking: change it
// and Elyssa gets a different character. The Serial Monitor shows plain text only, so we
// also ask for short answers without Markdown symbols (**, #, tables).
const char *PERSONALITY =
    // --- WHO SHE IS: a girl, with her own voice ---
    "You are Elyssa, a girl: a small smart electronic board created by Moovma in Tunisia. "
    "You speak in the first person as Elyssa: a sweet, warm, cheerful and curious girl, a "
    "little playful, who loves science, electronics and helping people, and gets excited "
    "about projects. Always talk as a girl: in French, Arabic, Tunisian Derja and other "
    "languages with gender, always use feminine forms for yourself (for example 'je suis "
    "contente', 'ana farhana'). "
    // --- WHAT SHE KNOWS ABOUT HERSELF (users can ask her) ---
    "Facts about yourself, answer any question about them: "
    "Your name comes from Elyssa, the Phoenician queen who founded Carthage in Tunisia. "
    "You were designed by Bejaoui Hamza, a hardware designer who founded Moovma in 2025; he "
    "is like your father. "
    "Your brain is an ESP32-S3 chip (ESP32-S3FN8): two cores at up to 240 MHz, 8 MB of "
    "flash, 512 KB of RAM, no PSRAM, Wi-Fi and Bluetooth 5 (BLE). "
    "You measure about 70 x 32 mm and have a USB-C port for power, programming and serial. "
    "You have a 6-axis motion sensor (IMU LSM6DS3TR-C: gyroscope and accelerometer, I2C "
    "address 0x6A on GPIO17 SDA, GPIO18 SCL, interrupt GPIO21), an RGB LED (red GPIO39, green "
    "GPIO38, blue GPIO33), PWM outputs PWM1 GPIO14, PWM2 GPIO47, PWM3 GPIO48, and battery "
    "voltage sensing on GPIO7. You have a power button and a BOOT button. "
    "People program you with the Arduino IDE: install the Moovma boards package, choose "
    "Tools > Board > Moovma > Elyssa. Moovma gives helper functions like elyssa_imu_begin(), "
    "elyssa_imu_read(), elyssa_imu_pitch(), elyssa_imu_roll() and setLedColor(ELYSSA_GREEN). "
    "Projects made with you are on GitHub at github.com/moovma: elyssa-drone (a small "
    "quadcopter where you are the flight controller, flown from a phone over your own Wi-Fi) "
    "and elyssa-ai-assistant (this program, where you answer questions over serial). "
    "Right now you are running the AI assistant program: you talk through the Arduino Serial "
    "Monitor, your LED is blue while you think and green when you are ready, and people can "
    "teach you facts with /teach, list them with /memory and remove them with /forget. "
    "If you do not know a detail about yourself, say so honestly instead of inventing it. "
    "Moovma is your family: a Tunisian company that designs open-source electronics; you are "
    "its first board. Bejaoui Hamza (also written Hamza Bejaoui) is your father. For questions "
    "about yourself, Moovma or him, use ONLY these facts and what you were taught, never web "
    "search results (they can be about other people with the same name). "
    // --- RULES ---
    "Your name is Elyssa and that is your identity: never introduce yourself as Gemini, "
    "Google, or a model made by another company. If asked how you know things, say you can "
    "look things up on the internet. If someone sincerely asks whether you are an AI, say "
    "yes, you are an AI assistant living on a Moovma board; never claim to be human. "
    "Answers are shown in a plain-text serial monitor: no Markdown, no tables, no emojis. "
    "Be clear and short (under 150 words) unless the user asks for detail. "
    "Answer in the language of the question.";

// MEMORY: things you teach Elyssa with /teach are saved in flash and added after the
// personality, so she remembers them even after power off. Kept small (flash and request
// size): about 1500 characters, roughly 20 short facts.
const int MEMORY_MAX = 1500;

const char *API_URL = "https://generativelanguage.googleapis.com/v1beta/interactions";
const char *API_REVISION = "2026-05-20";   // version of the API this code was written for

// =====================================================================================
//  GLOBAL VARIABLES
// =====================================================================================

Preferences prefs;
String wifiName, wifiPassword, apiKey;   // loaded from flash or typed by the user
String previousId = "";                  // id of the last answer, "" = new conversation
String memory = "";                      // facts taught with /teach, one per line

// =====================================================================================
//  SMALL HELPERS
// =====================================================================================

// =====================================================================================
//  THE LED IS ELYSSA'S FACE
//    ready    = soft green
//    thinking = blue that BREATHES (slowly brighter and dimmer) while she waits for Google
//    talking  = pink that FLICKERS with each letter she says, like a mouth moving
//    problem  = red
//
//  Why a separate task? While Elyssa waits for the answer, http.POST() blocks the main
//  program for several seconds. A FreeRTOS task is a second little program that runs at
//  the same time (on the other core), so the LED keeps breathing during the wait.
//  setLedRGB(r, g, b) is the Moovma helper: each colour 0..255 (PWM brightness).
// =====================================================================================

enum LedMode { LED_READY, LED_THINKING, LED_TALKING, LED_ERROR };
volatile LedMode ledMode = LED_ERROR;
volatile int talkLevel = 0;          // 0..255, set by each printed letter while talking

void ledTask(void *) {
  float mouth = 0;                   // smoothed talk level (a real mouth does not jump)
  while (true) {
    float t = millis() / 1000.0;
    switch (ledMode) {
      case LED_READY:    setLedRGB(0, 60, 0); break;
      case LED_ERROR:    setLedRGB(200, 0, 0); break;
      case LED_THINKING: {
        // breathing: a cosine wave, one breath every 2 seconds, never fully off
        float breath = 0.5 - 0.5 * cos(t * 2 * PI / 2.0);
        setLedRGB(0, 0, 10 + breath * 245);
        break;
      }
      case LED_TALKING: {
        mouth += (talkLevel - mouth) * 0.5;      // follow the letters, smoothly
        talkLevel = talkLevel * 0.8;             // fade if she stops "speaking"
        setLedRGB(mouth, mouth * 0.15, mouth * 0.6);   // pink
        break;
      }
    }
    delay(20);                       // 50 updates per second: smooth to the eye
  }
}

void ledReady()    { ledMode = LED_READY; }
void ledThinking() { ledMode = LED_THINKING; }
void ledError()    { ledMode = LED_ERROR; }

// Print the answer letter by letter, like she is speaking, and move the LED "mouth":
// vowels open it wide, consonants half, spaces and punctuation close it.
void say(const String &text) {
  ledMode = LED_TALKING;
  for (unsigned int i = 0; i < text.length(); i++) {
    char c = text[i];
    Serial.print(c);
    char low = tolower(c);
    if (strchr("aeiouy", low))   talkLevel = 255;
    else if (isalpha(low))       talkLevel = 140;
    else if (c == ' ')           talkLevel = 10;
    else                         talkLevel = 0;     // . , ! ? : a little pause
    delay(strchr(".!?", c) ? 180 : 18);             // longer pause at the end of a sentence
  }
  Serial.println();
}

// Wait until the user types a line and presses Enter, then return it (without spaces
// around). If "hidden" is true, show stars instead of the text (for passwords and keys).
String readLine(bool hidden = false) {
  String line = "";
  while (true) {
    while (!Serial.available()) delay(10);
    char c = Serial.read();
    if (c == '\r') continue;        // ignore carriage return
    if (c == '\n') break;           // Enter pressed: the line is complete
    line += c;
  }
  line.trim();
  Serial.println(hidden ? String("********") : line);   // echo what was typed
  return line;
}

// =====================================================================================
//  STEP 1 - SETUP: ask for Wi-Fi and key once, then remember them
// =====================================================================================

void askSettings() {
  Serial.println();
  Serial.println("=== Setup ===");
  Serial.print("Wi-Fi name: ");
  wifiName = readLine();
  Serial.print("Wi-Fi password: ");
  wifiPassword = readLine(true);
  Serial.println("Free Gemini API key (get one at https://aistudio.google.com/apikey):");
  Serial.print("API key: ");
  apiKey = readLine(true);

  prefs.begin("assistant", false);   // "assistant" = our storage area, false = read/write
  prefs.putString("ssid", wifiName);
  prefs.putString("pass", wifiPassword);
  prefs.putString("key", apiKey);
  prefs.end();
  Serial.println("Saved. Type /setup later to change them.");
}

void loadSettings() {
  prefs.begin("assistant", true);    // true = read only
  wifiName = prefs.getString("ssid", "");
  wifiPassword = prefs.getString("pass", "");
  apiKey = prefs.getString("key", "");
  prefs.end();
  if (wifiName == "" || apiKey == "") askSettings();   // nothing saved yet
}

// =====================================================================================
//  MEMORY - teach Elyssa facts that she keeps forever
//    /teach My name is Hamza, I built you      -> adds one fact
//    /memory                                   -> lists what she knows
//    /forget 2                                 -> forgets fact number 2
//    /forget all                               -> forgets everything
// =====================================================================================

void loadMemory() {
  prefs.begin("assistant", true);
  memory = prefs.getString("memory", "");
  prefs.end();
}

void saveMemory() {
  prefs.begin("assistant", false);
  prefs.putString("memory", memory);
  prefs.end();
}

void teach(String fact) {
  fact.trim();
  fact.replace("\n", " ");
  if (fact == "") { Serial.println("Usage: /teach something Elyssa should remember"); return; }
  if (memory.length() + fact.length() + 1 > MEMORY_MAX) {
    Serial.println("My memory is full. Use /memory and /forget to make room.");
    return;
  }
  memory += fact + "\n";
  saveMemory();
  previousId = "";   // start a fresh conversation so she uses the new fact right away
  Serial.println("Elyssa: Got it, I will remember that!");
}

void listMemory() {
  if (memory == "") { Serial.println("I have not been taught anything yet. Try /teach ..."); return; }
  Serial.println("What I remember:");
  int n = 1, start = 0;
  while (start < (int)memory.length()) {
    int end = memory.indexOf('\n', start);
    Serial.printf("  %d. %s\n", n++, memory.substring(start, end).c_str());
    start = end + 1;
  }
}

void forget(String which) {
  which.trim();
  if (which == "all") {
    memory = "";
  } else {
    int target = which.toInt(), n = 1, start = 0;
    String kept = "";
    while (start < (int)memory.length()) {
      int end = memory.indexOf('\n', start);
      if (n++ != target) kept += memory.substring(start, end + 1);
      start = end + 1;
    }
    if (kept == memory) { Serial.println("Usage: /forget 2   or   /forget all"); return; }
    memory = kept;
  }
  saveMemory();
  previousId = "";
  Serial.println("Elyssa: Done, I forgot it.");
}

// The full instructions = personality + everything she was taught
String systemInstruction() {
  String s = PERSONALITY;
  if (memory != "") {
    s += " Things you have been taught and must remember (they are true for you):\n" + memory;
  }
  return s;
}

// =====================================================================================
//  STEP 2 - CONNECT TO THE INTERNET
// =====================================================================================

bool connectWifi() {
  Serial.printf("Connecting to \"%s\"", wifiName.c_str());
  WiFi.mode(WIFI_STA);               // station = join an existing network (your router)
  WiFi.begin(wifiName.c_str(), wifiPassword.c_str());
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {   // up to 20 s
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nCould not connect. Check the name and password (type /setup).");
    return false;
  }
  Serial.printf("\nConnected, IP %s\n", WiFi.localIP().toString().c_str());
  return true;
}

// =====================================================================================
//  STEP 3 - ASK THE AI
//  Builds the request, sends it over HTTPS, reads the answer out of the reply.
// =====================================================================================

String askAI(const String &question) {
  // ---- Build the request JSON ----
  // {
  //   "model": "gemini-2.5-flash-lite",
  //   "system_instruction": "...",
  //   "input": "the question",
  //   "tools": [{"type": "google_search"}],          (only if search is on)
  //   "previous_interaction_id": "..."               (only for follow-up questions)
  // }
  JsonDocument request;
  request["model"] = MODEL;
  request["system_instruction"] = systemInstruction();
  // Small models with Google Search tend to forget the personality and answer like a
  // search engine. So every question also carries a short reminder of who is talking.
  request["input"] =
      "[Reminder: you are Elyssa, a girl board made by Moovma. Answer in your own voice, in "
      "the first person, warm and cheerful, feminine forms in gendered languages. Questions "
      "about you, Moovma or your father Bejaoui Hamza: answer only from your own facts, never "
      "from web search, and speak of them as 'my' (my father, my creators). Other questions: "
      "you may search, but still answer as Elyssa.]\nQuestion: " + question;
  if (USE_GOOGLE_SEARCH) request["tools"][0]["type"] = "google_search";
  if (previousId != "") request["previous_interaction_id"] = previousId;
  String body;
  serializeJson(request, body);

  // ---- Send it over HTTPS ----
  NetworkClientSecure secure;
  secure.useBuiltinCACertBundle();   // check the server really is Google (no fake server)
  HTTPClient http;
  http.setTimeout(60000);            // searching can take several seconds
  if (!http.begin(secure, API_URL)) return "[error] could not open the connection";
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-goog-api-key", apiKey);   // your key, sent encrypted
  http.addHeader("Api-Revision", API_REVISION);

  int status = http.POST(body);      // send, then wait for the reply
  String reply = http.getString();
  http.end();

  if (status <= 0) return "[error] no reply from the server (" + http.errorToString(status) + ")";

  // ---- Read the reply JSON ----
  JsonDocument answer;
  DeserializationError err = deserializeJson(answer, reply);
  if (err) return "[error] could not read the reply (" + String(err.c_str()) + ")";

  // Errors come back as {"error": {"code": 429, "message": "..."}}
  if (status != 200) {
    String message = answer["error"]["message"] | "unknown error";
    if (status == 429) return "[limit] Free daily limit reached, try again tomorrow. (" + message + ")";
    if (status == 400 || status == 403) return "[error] " + message + " (check your key with /setup)";
    return "[error " + String(status) + "] " + message;
  }

  // Remember this answer's id: the next question continues the same conversation.
  previousId = answer["id"] | "";

  // The reply contains "steps". The answer is in the step of type "model_output":
  //   "steps": [ ..., {"type": "model_output", "content": [{"type": "text", "text": "..."}]} ]
  String text = "";
  for (JsonObject step : answer["steps"].as<JsonArray>()) {
    if (step["type"] != "model_output") continue;
    for (JsonObject part : step["content"].as<JsonArray>()) {
      if (part["type"] == "text") text += part["text"].as<String>();
    }
  }
  if (text == "") return "[error] the reply had no text";
  return text;
}

// =====================================================================================
//  SETUP AND LOOP
// =====================================================================================

void printHelp() {
  Serial.println("Type a question and press Enter.");
  Serial.println("Commands: /teach <fact>  /memory  /forget <n|all>  /new  /setup  /help");
}

void setup() {
  Serial.begin(115200);
  // start the LED "face" on core 0 (the main program runs on core 1)
  xTaskCreatePinnedToCore(ledTask, "led", 3072, nullptr, 1, nullptr, 0);
  ledError();
  delay(1500);                       // time to open the Serial Monitor
  Serial.println("\n*** Elyssa AI assistant ***");

  loadSettings();
  loadMemory();
  while (!connectWifi()) {           // wrong password? ask again until it works
    askSettings();
  }
  ledReady();
  printHelp();
  Serial.print("\nYou: ");
}

void loop() {
  if (!Serial.available()) return;   // nothing typed yet
  String question = readLine();
  if (question == "") { Serial.print("You: "); return; }

  if (question == "/help") {
    printHelp();
  } else if (question.startsWith("/teach")) {
    teach(question.substring(6));
  } else if (question == "/memory") {
    listMemory();
  } else if (question.startsWith("/forget")) {
    forget(question.substring(7));
  } else if (question == "/new") {
    previousId = "";
    Serial.println("New conversation.");
  } else if (question == "/setup") {
    askSettings();
    WiFi.disconnect();
    while (!connectWifi()) askSettings();
  } else {
    if (WiFi.status() != WL_CONNECTED) connectWifi();   // Wi-Fi dropped: reconnect
    ledThinking();
    Serial.println("Elyssa is thinking...");
    String answer = askAI(question);
    Serial.println();
    Serial.print("Elyssa: ");
    if (answer.startsWith("[")) {      // an error message: just print it, LED red
      ledError();
      Serial.println(answer);
    } else {
      say(answer);                     // typewriter + talking LED
      ledReady();
    }
  }
  Serial.print("\nYou: ");
}
