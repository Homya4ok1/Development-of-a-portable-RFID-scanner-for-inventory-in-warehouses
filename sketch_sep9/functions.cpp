#include "esp32-hal.h"
#include "functions.h"
#include "config.h"



//Adafruit_PN532 nfc(SDA_PIN, SCL_PIN);
Adafruit_PN532 nfc(PN532_SCK, PN532_MISO, PN532_MOSI, PN532_CS);

// --- ІНІЦІАЛІЗАЦІЯ ОБʼЄКТІВ ---
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);


// --- ГЛОБАЛЬНІ ЗМІННІ ---
String currentResourceName;
String currentResourceCategory;
String currentResourceQuantity;
String currentResourceAddedBy;
String currentResourceUID = "";
String lastUpdatedDate;  // дата оновленння

String userToken = "";
String currentUserName = "";
String currentUserRole = "";
String currentUserUID = "";

bool userLoggedIn = false;
bool resourceDisplayed = false;
bool button_state = false;
bool loggedIn = false;

unsigned long lastScanTime = 0;
unsigned long lastNfcScan = 0;
// ----------------------- ГЛОБАЛЬНІ ЗМІННІ ДЛЯ ДОСЛІДЖЕННЯ -----------------------
unsigned long time_end_read;    //
unsigned long time_start_http;  //
unsigned long time_start_read;  // Початок відліку (одразу після зчитування UID)
unsigned long time_end_http;    // Кінець HTTP-запиту/відповіді (T1)
unsigned long T_END_TOTAL;      // Кінець всього циклу (T4)
// Змінні для зберігання часу компонентів (у мс)
//unsigned long T_zchytuvannya = 0;
unsigned long T_server = 0;
unsigned long T_zagalny = 0;

std::vector<String> categories;
ScreenState currentScreen = FIRST_SCREEN;


////////////////
// --- Допоміжні функції для малювання UI кнопок---
void drawButton(int x, int y, int w, int h, String text, uint16_t bgColor, uint16_t textColor, uint16_t borderColor = BUTTON_BORDER_COLOR, int textSize = 2) {
  tft.fillRect(x, y, w, h, bgColor);
  tft.drawRect(x, y, w, h, borderColor);
  tft.setCursor(x + (w - text.length() * (textSize * 6)) / 2, y + (h - textSize * 8) / 2);  // Центрування тексту
  tft.setTextColor(textColor);
  tft.setTextSize(textSize);
  tft.print(text);
}

/////////////// EXIT
void showUserScreen(String mainMessage = "System is ready", String user = "", String role = "") {
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(2);
  tft.setCursor(2, 10);
  tft.println("    RFID Scaner");
  tft.setCursor(10, 40);
  tft.setTextColor(SUCCESS_COLOR);
  tft.println(mainMessage);

  if (userLoggedIn) {
    tft.setTextColor(ACCENT_COLOR);
    tft.setCursor(10, 80);
    tft.println("User: " + user);
    tft.setCursor(10, 100);
    tft.println("Status: " + role);

    // Кнопка Вийти
    drawButton(SCREEN_WIDTH / 2 - UI_BUTTON_WIDTH / 2, 150 /*SCREEN_HEIGHT - UI_BUTTON_HEIGHT - 20*/,
               UI_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "Exit", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
  } else {
    tft.setTextColor(ERROR_COLOR);
    tft.setCursor(0, 80);
    tft.println("   Not authorized");
  }
}
//////////////////
void showPasswordScreen() {
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(ACCENT_COLOR);
  tft.setTextSize(2);
  tft.setCursor(0, 10);
  tft.println("Enter your password:");

  for (int i = 1; i <= 9; i++) {
    int x = KEYPAD_START_X + ((i - 1) % 3) * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
    int y = KEYPAD_START_Y + ((i - 1) / 3) * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
    drawButton(x, y, KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, String(i), BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 3);
  }

  int x0 = KEYPAD_START_X + (1) * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
  int y0 = KEYPAD_START_Y + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
  drawButton(x0, y0, KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, "0", BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 3);

  int delX = KEYPAD_START_X;
  drawButton(delX, y0, KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, "DEL", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  int okX = KEYPAD_START_X + 2 * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
  drawButton(okX, y0, KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, "OK", SUCCESS_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
}

////////////////// функція відображення паролю
String getPasswordFromScreen() {

  String password = "";
  // Заповнюємо поле для введення чорним кольором, щоб очистити його
  tft.fillRect(10, 35, SCREEN_WIDTH - 20, 30, BG_COLOR);
  tft.setCursor(10, 35);
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(3);

  // Оголошення змінних для координат тачскріна
  int x, y;

  // Змінні для позицій кнопок
  int x0 = KEYPAD_START_X + (1) * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
  int y0 = KEYPAD_START_Y + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
  int delX = KEYPAD_START_X;
  int okX = KEYPAD_START_X + 2 * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
  int bottomY = KEYPAD_START_Y + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);

  while (true) {
    if (ts.touched()) {
      playClickSound();

      TS_Point p = ts.getPoint();
      // Мапуємо необроблені координати тачскріна до пікселів екрана
      x = map(p.x, TS_MINX, TS_MAXX, 0, tft.width());
      y = map(p.y, TS_MINY, TS_MAXY, 0, tft.height());

      // Обробка кнопки "DEL" (видалити)
      if (x > delX && x < delX + KEYPAD_BUTTON_WIDTH && y > bottomY && y < bottomY + KEYPAD_BUTTON_HEIGHT) {
        if (password.length() > 0) {
          password.remove(password.length() - 1);
          tft.fillRect(10, 35, SCREEN_WIDTH - 20, 30, BG_COLOR);
          tft.setCursor(10, 35);
          tft.print(password);
        }
      }
      // Обробка кнопки "OK"
      else if (x > okX && x < okX + KEYPAD_BUTTON_WIDTH && y > bottomY && y < bottomY + KEYPAD_BUTTON_HEIGHT) {
        delay(200);                      // Затримка для уникнення подвійного натискання
        while (ts.touched()) delay(50);  // Чекаємо, поки палець буде відпущено
        return password;
      }
      // Обробка цифрових кнопок
      else {
        int digit = -1;
        // Кнопки 1-9
        for (int i = 1; i <= 9; i++) {
          //Serial.println("тиц6");

          int buttonX = KEYPAD_START_X + ((i - 1) % 3) * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
          int buttonY = KEYPAD_START_Y + ((i - 1) / 3) * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
          if (x > buttonX && x < buttonX + KEYPAD_BUTTON_WIDTH && y > buttonY && y < buttonY + KEYPAD_BUTTON_HEIGHT) {
            digit = i;
            break;
          }
        }
        // Кнопка 0
        if (x > x0 && x < x0 + KEYPAD_BUTTON_WIDTH && y > y0 && y < y0 + KEYPAD_BUTTON_HEIGHT) {
          digit = 0;
        }

        if (digit != -1 && password.length() < 10) {  // Обмеження довжини пароля
          password += String(digit);
          tft.fillRect(10, 35, SCREEN_WIDTH - 20, 30, BG_COLOR);
          tft.setCursor(10, 35);
          tft.print(password);
        }
      }
      delay(200);  // Затримка для уникнення подвійного натискання
      while (ts.touched())
        delay(50);  // Чекаємо, поки палець буде відпущено
    }
  }
}
//////////////////

void authorizeUser(String uid) {

  // Перевіряємо, чи підключено Wi-Fi. Якщо ні, виводимо помилку і виходимо.
  if (WiFi.status() == WL_CONNECTED) {
    // Показуємо екран для введення пароля і зчитуємо його.
    showPasswordScreen();
    String userPassword = getPasswordFromScreen();

    // Виводимо повідомлення про підключення до сервера.
    showMessage("Connecting to the server...", ACCENT_COLOR, 1, 30);

    // Ініціалізуємо об'єкт для HTTP-запитів.
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    // Формуємо дані для відправки на сервер.
    String postData = "action=login&uid=" + uid + "&password=" + userPassword;
    Serial.println("Sending to the server: " + postData);
    // Виконуємо POST-запит і отримуємо код відповіді.
    int httpResponseCode = http.POST(postData);

    // Перевіряємо, чи запит був успішним (код > 0).
    if (httpResponseCode > 0) {
      // Якщо так, зчитуємо тіло відповіді сервера.
      String payload = http.getString();

      Serial.println("Server response: " + payload);
      Serial.println(payload);
      /*// ----------------------- ПАРСИНГ T_SERVER З ВІДПОВІДІ -----------------------
      int index = payload.indexOf("|T_SERVER=");
      if (index != -1) {
        // Вилучаємо число після =
        String serverTimeStr = payload.substring(index + 10);
        T_server = serverTimeStr.toInt();
        // Обрізаємо час, щоб отримати чисту відповідь
        payload = payload.substring(0, index);
      } else {
        T_server = 0;  // Якщо час не отримано
      }
  */
      // Шукаємо в рядку відповіді маркер "DB|".
      int dbIndex = payload.indexOf("DB|");
      if (dbIndex != -1) {
        // Обробляємо відповідь, яка починається з "DB|".
        String finalResponse = payload.substring(dbIndex);
        String parts[10];
        int partCount = 0;
        int lastIndex = 0;

        // Розбиваємо рядок на частини за допомогою роздільника "|".
        for (int i = 0; i < finalResponse.length(); i++) {
          if (finalResponse.charAt(i) == '|') {
            parts[partCount++] = finalResponse.substring(lastIndex, i);
            lastIndex = i + 1;
          }
        }
        parts[partCount++] = finalResponse.substring(lastIndex);

        // Перевіряємо, чи є в частинах маркер "TOKEN".
        if (parts[6] == "TOKEN") {
          // Якщо так, авторизація успішна. Зберігаємо дані.
          userToken = parts[7];
          currentUserName = parts[8];
          currentUserRole = parts[9];
          userLoggedIn = true;
          currentScreen = USER_SCREEN;  //;


          // Показуємо екран успішної авторизації і відтворюємо звук.
          tft.setTextSize(1);
          showUserScreen("   Authorization        successful!", currentUserName, currentUserRole);
          Serial.println("Підключення до бази даних успішне ✅");
          delay(100);
          currentUserUID = uid;
          playSuccessAuthSound();
        } else {
          // Якщо маркер токена не знайдено.
          Serial.println("Невідомий формат токена ❌");
          showMessage("Authorization error! Invalid token format", ERROR_COLOR, 1, 30);
          playErrorSound();
          userLoggedIn = false;
          currentScreen = STATUS_SCREEN;  //
        }
      } else if (payload.indexOf("INVALID_PASSWORD") != -1) {
        // Обробляємо помилку невірного пароля.
        Serial.println("Невірний пароль. Спробуйте ще раз. ❌");
        showMessage("Incorrect password! Try again.", ERROR_COLOR, 1, 30);
        playErrorSound();
        userLoggedIn = false;
        currentScreen = STATUS_SCREEN;
      } else if (payload.indexOf("ACCESS_DENIED") != -1) {
        // Обробляємо помилку, коли UID не знайдено.
        Serial.println("UID не знайдено. Доступ заборонено ❌");
        showMessage("UID not found! Access denied", ERROR_COLOR, 1, 30);
        playErrorSound();
        userLoggedIn = false;
        currentScreen = STATUS_SCREEN;

      } else {
        // Обробляємо інші невідомі помилки сервера.
        Serial.println("Помилка: невідома відповідь сервера ❌");
        showMessage("Server error! Unknown answer", ERROR_COLOR, 1, 30);
        playErrorSound();
        userLoggedIn = false;
        currentScreen = STATUS_SCREEN;  //
      }
    } else {
      // Обробляємо помилку з'єднання з сервером.
      Serial.print("Помилка з'єднання з сервером, код: ");
      Serial.println(httpResponseCode);
      // tft.setCursor(12, 30);
      showMessage("No connection      to the server.", ERROR_COLOR, 1, 30);
      playErrorSound();
      userLoggedIn = false;
      currentScreen = STATUS_SCREEN;
    }
    

    // Закриваємо з'єднання.
    http.end();
    // Затримка, щоб користувач встиг побачити повідомлення.
    delay(3000);

    // Оновлюємо статус на екрані залежно від результату авторизації.
    if (!userLoggedIn) {
      showUserScreen("The system is ready", "", "");  //

    } else {
      showUserScreen("Authorized UID:     " + currentUserUID, currentUserName, currentUserRole);
    }
  } else {
    // Якщо Wi-Fi не підключено, виводимо відповідну помилку.
    Serial.println("WiFi не підключено ❌");
    showMessage("WiFi not connected!", ERROR_COLOR, 2, 140);
    playErrorSound();
    userLoggedIn = false;
    currentScreen = STATUS_SCREEN;  //

    delay(3000);
    showUserScreen("The system is ready", "", "");
  }
}

//логіка для виходу користувача.
void handleLogoutButton() {
  userLoggedIn = false;  // Виправлено: використано userLoggedIn
  userToken = "";
  currentUserUID = "";
  currentUserName = "";
  currentUserRole = "";
  currentResourceUID = "";
  Serial.println("Користувач вийшов з системи.");
  playEndSound();
  showMessage("You have successfully exited!", ACCENT_COLOR, 1, 20);
  delay(2000);
  showUserScreen("The system is ready", "", "");  //
}
/////////////////////
//вивід повідомлення на екран
void showMessage(String message, uint16_t color, int textSize, int yPos) {
  tft.fillRect(0, yPos - 25, SCREEN_WIDTH, 60 * textSize, BG_COLOR);  // Очистка області
  tft.setTextColor(color);
  tft.setTextSize(textSize);
  tft.setCursor(SCREEN_WIDTH / 2 - (message.length() * 6 * textSize) / 2, yPos);
  tft.println(message);
}

void setBrightness(int newBrightness) {
  // Перевіряємо, щоб значення було в діапазоні від 0 до 255
  if (newBrightness >= 0 && newBrightness <= maxBrightness) {
    analogWrite(TFT_LED, newBrightness);
    Serial.print("Яскравість встановлена на: ");
    Serial.println(newBrightness);
  }
}
//////////////////
void playClickSound() {
  tone(buzzerPin, 800);
  delay(100);
  noTone(buzzerPin);
}
////////////////
void playSuccessSound() {
  tone(buzzerPin, 1000);
  delay(100);
  noTone(buzzerPin);
}
////////////////
void playErrorSound() {
  tone(buzzerPin, 500);
  delay(200);
  noTone(buzzerPin);
  delay(100);
  tone(buzzerPin, 500);
  delay(200);
  noTone(buzzerPin);
}

// Функція для відтворення мелодії запуску
void playStartSound() {
  // Висхідна мелодія (як привітальний сигнал)
  tone(buzzerPin, 880);  // Високий тон (A5)
  delay(150);
  noTone(buzzerPin);
  delay(50);
  tone(buzzerPin, 1320);  // Ще вищий тон (E6)
  delay(200);
  noTone(buzzerPin);
}
// Функція для відтворення звуку успішної авторизації
void playSuccessAuthSound() {
  // Коротка мелодія для успішного входу
  tone(buzzerPin, 1047);  // Високий тон (C6)
  delay(100);
  noTone(buzzerPin);
  delay(50);
  tone(buzzerPin, 1319);  // Ще вищий тон (E6)
  delay(150);
  noTone(buzzerPin);
}
// Функція для відтворення мелодії завершення
void playEndSound() {
  // Низхідна мелодія (як сигнал завершення)
  tone(buzzerPin, 1320);  // Високий тон (E6)
  delay(200);
  noTone(buzzerPin);
  delay(50);
  tone(buzzerPin, 880);  // Нижчий тон (A5)
  delay(150);
  noTone(buzzerPin);
}
////////////////
// Реалізація функції зчитування NFC-мітки
void scanNfcTag() {
  // Код для неблокуючого зчитування з NFC
  uint8_t uid[10];
  uint8_t uidLength;
  // ----------------------- ТОЧКА СТАРТУ ВИМІРЮВАННЯ T_зчитування (T1) -----------------------
  // Фіксуємо час перед викликом функції зчитування, яка чекає на мітку.
  time_start_read = millis();

  if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, &uid[0], &uidLength)) {
    // ----------------------- ТОЧКА ЗУПИНКИ ВИМІРЮВАННЯ T_зчитування (T1) -----------------------
    // Фіксуємо час одразу після успішного отримання UID.

    time_end_read = millis();


    // ----------------------------------------------------------------------------------------
    lastScanTime = millis();
    String cardUID = "";
    for (uint8_t i = 0; i < uidLength; i++) {
      String hexByte = String(uid[i], HEX);
      if (hexByte.length() < 2) {
        cardUID += "0";
      }
      cardUID += hexByte;
    }
    cardUID.toLowerCase();  //повертає UID в нижньому регистрі
    Serial.println("Зчитано UID: " + cardUID);
    playSuccessSound();

    if (!userLoggedIn) {  // Якщо користувач не авторизований, намагаємося авторизувати
      // Очищаємо екран і виводимо UID
      tft.fillScreen(BG_COLOR);
      tft.setTextColor(SUCCESS_COLOR);
      tft.setTextSize(2);
      tft.setCursor(5, 10);
      tft.println("Scaning is complete");
      tft.setTextColor(TEXT_COLOR);
      tft.print("UID: ");
      tft.println(cardUID);

      // Затримка, щоб користувач встиг побачити UID
      delay(2000);
      // Тут буде викликана функція, яка містить вимірювання T_мережа (T2)
      authorizeUser(cardUID);

    } else {                         // Якщо користувач авторизований, перевіряємо ресурс
      currentResourceUID = cardUID;  // Зберігаємо UID в глобальній змінній
      currentScreen = RESOURCE_INFO_SCREEN;
      checkResource(cardUID);
    }
  }
  lastNfcScan = millis();  // Оновлюємо час останнього сканування
}
// функція відправки дослідницької метрики 
void send_metrics_to_log(unsigned long t_read, unsigned long t_merezha_z_serverom, unsigned long t_server, unsigned long t_zagalny, unsigned long t_merezha) {

   

  // Формуємо POST-запит з усіма метриками
  String payload = "T_READ=" + String(t_read) + 
                   "&T_NET_TOTAL=" + String(t_merezha_z_serverom) + 
                   "&T_SERVER=" + String(t_server) + 
                   "&T_ZAGALNYI=" + String(t_zagalny) +
                   "&T_MEREZHA=" + String(t_merezha); 

  // Ініціалізуємо об'єкт для HTTP-запитів.
    HTTPClient http;
    http.begin(serverUrl);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  
  // Відправляємо дані (відповідь не очікуємо, якщо не потрібне підтвердження)
  int httpCode = http.POST(payload); 

  if (httpCode > 0) {
    Serial.println("Метрики успішно відправлено на логування.");
  } else {
    Serial.print("Помилка відправки метрик: ");
    Serial.println(httpCode);
  }
  
  http.end();
}
