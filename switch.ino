#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// WiFi 設定
#define WIFI_SSID "TP-LINK_E066"
#define WIFI_PASSWORD "61396111"

// Telegram 設定
#define BOT_TOKEN "8378855220:AAFxRG2YaBkBokeF4Cly0vxOuKSNeurSdGA"
#define CHAT_ID "5628239547"

// 硬體設定
#define TOUCH_PIN 4
#define LED_PIN 2
#define LONG_PRESS_MS 1000
#define COOLDOWN_MS 500

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

bool ledState = false;
bool lastTouched = false;
unsigned long touchStartTime = 0;
bool longPressTriggered = false;
unsigned long lastTriggerTime = 0;
int touchCount = 0;
int THRESHOLD = 0;

void autoCalibrate() {
  Serial.println("自動校準中...");
  long sum = 0;
  for (int i = 0; i < 100; i++) {
    sum += touchRead(TOUCH_PIN);
    delay(20);
  }
  int baseline = sum / 100;
  THRESHOLD = baseline * 0.945;
  Serial.println("基準值：" + String(baseline));
  Serial.println("閾值設定為：" + String(THRESHOLD));
  bot.sendMessage(CHAT_ID, "🔧 自動校準完成\n基準值：" + String(baseline) + "\n閾值：" + String(THRESHOLD), "");
}

void connectWiFi() {
  Serial.print("連接 WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi 連接成功");
  // WiFi 連接成功，LED 閃三下
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
}

void checkTelegram() {
  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  while (numNewMessages) {
    for (int i = 0; i < numNewMessages; i++) {
      String text = bot.messages[i].text;
      String chat_id = bot.messages[i].chat_id;
      
      if (text == "/on") {
        ledState = true;
        digitalWrite(LED_PIN, HIGH);
        bot.sendMessage(chat_id, "💡 燈已開啟", "");
      } else if (text == "/off") {
        ledState = false;
        digitalWrite(LED_PIN, LOW);
        bot.sendMessage(chat_id, "💡 燈已關閉", "");
      } else if (text == "/status") {
        String status = "目前狀態：" + String(ledState ? "開啟" : "關閉") + "\n觸發次數：" + String(touchCount);
        bot.sendMessage(chat_id, status, "");
      } else if (text == "/start") {
        bot.sendMessage(chat_id, "ESP32 隱形觸控系統啟動\n指令：\n/on - 開燈\n/off - 關燈\n/status - 查看狀態\n/reset - 重置觸發次數", "");
      } else if (text == "/reset") {
        touchCount = 0;
        bot.sendMessage(chat_id, "🔄 觸發次數已重置為 0", "");
      }
    }
    numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  connectWiFi();
  client.setInsecure();
  bot.sendMessage(CHAT_ID, "ESP32 系統已上線 ✅", "");
  autoCalibrate();
}

unsigned long lastTelegramCheck = 0;

void loop() {
  int val = touchRead(TOUCH_PIN);
  bool isTouched = val < THRESHOLD;
  unsigned long now = millis();

  // 每 3 秒檢查一次 Telegram 訊息
  if (now - lastTelegramCheck > 5000) {
    checkTelegram();
    lastTelegramCheck = now;
  }

  // 冷卻時間內不處理觸控
  if (now - lastTriggerTime < COOLDOWN_MS) {
    lastTouched = isTouched;
    return;
  }

  if (isTouched && !lastTouched) {
    touchStartTime = now;
    longPressTriggered = false;
  }

  if (isTouched && !longPressTriggered) {
    if (now - touchStartTime >= LONG_PRESS_MS) {
      longPressTriggered = true;
      lastTriggerTime = now;
      touchCount++;
      Serial.println("ALERT");
      bot.sendMessage(CHAT_ID, "⚠️ 長按警示觸發！觸發次數：" + String(touchCount), "");
    }
  }

  if (!isTouched && lastTouched) {
    if (!longPressTriggered) {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      lastTriggerTime = now;
      touchCount++;
      String msg = ledState ? "💡 燈已開啟" : "💡 燈已關閉";
      msg += "\n觸發次數：" + String(touchCount);
      Serial.println(ledState ? "ON" : "OFF");
      bot.sendMessage(CHAT_ID, msg, "");
    }
  }

  lastTouched = isTouched;
  delay(10);
}