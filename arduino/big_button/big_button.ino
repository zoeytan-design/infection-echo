/*
  人類 vs AI 面試｜實體大按鈕（自動判斷板子）

  同一份程式，上傳到哪種板子都可以用：
    - Leonardo、Micro、Pro Micro（能當 USB 鍵盤）
        → 每按一下送出「空白鍵」，插上電腦就能用，網頁不用設定
    - Uno、Nano（不能當鍵盤）
        → 每按一下透過序列埠送出一行「P」
        → 網頁要按 Shift + D →「連接 Arduino 按鈕（序列埠版）」連接一次

  接線（所有板子都一樣）：
    大按鈕一腳 → D2
    大按鈕另一腳 → GND
    （不用另外接電阻，程式會開啟內建上拉電阻）

    如果大按鈕裡面有 LED（選用）：
    LED 正極（長腳）→ 220Ω 電阻 → D9
    LED 負極（短腳）→ GND

  按鈕功能由網頁依照流程圖決定：
    - 回答時（麥克風階段）：按一下 = 下一步（回答完畢）
    - 搶答時：連按 10 下 = 搶答
    - 播放影片時：按兩下 = 跳過
    所以 Arduino 只要負責「偵測按下」，不需要知道現在進行到哪一步。
*/

// 能當 USB 鍵盤的板子（Leonardo、Micro、Pro Micro）會自動定義 USBCON
#if defined(USBCON)
  #include <Keyboard.h>
  #define USE_KEYBOARD 1
#else
  #define USE_KEYBOARD 0
#endif

const int BUTTON_PIN = 2;               // 按鈕接在 D2
const int LED_PIN = 9;                  // 按鈕燈接在 D9（沒有燈可以不接）
const unsigned long DEBOUNCE_MS = 15;   // 防彈跳時間（毫秒）。太大會漏掉快速連按
const unsigned long LED_FLASH_MS = 80;  // 按下時燈亮多久（毫秒）

bool stableState = HIGH;     // 確認過的按鈕狀態（HIGH = 沒按，LOW = 按下）
bool lastReading = HIGH;     // 上一次讀到的原始狀態
unsigned long lastChangeTime = 0;
unsigned long ledOffTime = 0;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

#if USE_KEYBOARD
  Keyboard.begin();
  delay(1000);         // 等電腦認得這個鍵盤
#else
  Serial.begin(9600);  // 鮑率要跟網頁一樣（9600）
#endif
}

// 按下按鈕的那一瞬間要做的事
void sendPress() {
#if USE_KEYBOARD
  Keyboard.write(' ');   // 送出空白鍵
#else
  Serial.println("P");   // 告訴網頁：按了一下
#endif
}

void loop() {
  bool reading = digitalRead(BUTTON_PIN);

  // 原始狀態一有變化就重新計時
  if (reading != lastReading) {
    lastReading = reading;
    lastChangeTime = millis();
  }

  // 狀態穩定超過防彈跳時間，才算真的改變
  if (millis() - lastChangeTime > DEBOUNCE_MS && reading != stableState) {
    stableState = reading;

    if (stableState == LOW) {      // 從「沒按」變成「按下」的那一瞬間
      sendPress();
      digitalWrite(LED_PIN, HIGH); // 按鈕燈閃一下
      ledOffTime = millis() + LED_FLASH_MS;
    }
  }

  // 時間到就把燈關掉
  if (ledOffTime != 0 && millis() > ledOffTime) {
    digitalWrite(LED_PIN, LOW);
    ledOffTime = 0;
  }
}
