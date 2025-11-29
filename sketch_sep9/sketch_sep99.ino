#include "functions.h"
// --- Глобальна змінна для регістру клавіатури ---
bool isUppercase = false;

const char* WIFI_SSID = "MikroTik2.5G";
const char* WIFI_PASSWORD = "0o9i8u7y";

void setup() {
  Serial.begin(115200);
  delay(10);

  // Ініціалізація TFT
  tft.begin();
  tft.setRotation(0);  // Портретний режим
  // Ініціалізація тачскріна
  ts.begin();
  ts.setRotation(2);  // Важливо, щоб орієнтація тачскріна збігалася з екраном!

  // Встановлюємо пін підсвічування в режим виходу
  pinMode(TFT_LED, OUTPUT);
  pinMode(ledpin, OUTPUT);

  pinMode(button, INPUT_PULLUP);
  //pinMode(button, INPUT);

  analogWrite(TFT_LED, maxBrightness);

  // Екран привітання
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(2);
  tft.setCursor(20, 100);
  tft.println("RFID SYSTEM CHECK");
  tft.setCursor(0, 130);
  tft.println("    developed by");
  tft.setCursor(20, 150);
  tft.println("Valerii Dikhtiaruk");
  delay(3000);

  tft.fillScreen(BG_COLOR);
  tft.setCursor(10, 10);
  tft.setTextColor(TEXT_COLOR);
  tft.println("connection to Wi-Fi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long wifiStartTime = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - wifiStartTime < 20000)) {  // Тайм-аут 20 секунд
    delay(500);
    tft.print(".");
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi підключено!");
    tft.setTextColor(SUCCESS_COLOR);
    tft.println("  WiFi connected!");
  } else {
    Serial.println("\n не вдалося підключитися до WiFi!");
    tft.setTextColor(ERROR_COLOR);
    tft.println("    WiFi error!");
  }
  delay(2000);

  // Ініціалізація NFC
  Serial.println("Ініціалізація NFC-модуля...");
  nfc.begin();
  uint32_t versiondata = nfc.getFirmwareVersion();
  if (!versiondata) {
    Serial.println("PN532 не знайдено!");
    showMessage("  PN532 not found!", ERROR_COLOR, 2, 20);
    while (1) {
      delay(10);
    }
  }
  nfc.setPassiveActivationRetries(0x50);  //кількість nfc сканувань
  nfc.SAMConfig();
  Serial.println("PN532 готовий ✅");
  // Відтворення звуку запуску
  playStartSound();
}

////////////////
void loop() {

  //Serial.println(button);

  if (digitalRead(button) == LOW) {
    digitalWrite(ledpin, HIGH);

    delay(10);
    scanNfcTag();
    Serial.println("кніпка натиснута");

    // Serial.println(button);
  } else {
    digitalWrite(ledpin, LOW);
  }
  if (WiFi.status() != WL_CONNECTED) {
    playErrorSound();
    playErrorSound();

    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    tft.setCursor(0, 180);

    tft.println("  WiFi connected!");
  }
  // Перемальовуємо екран, якщо змінився його стан
  if (currentScreen == FIRST_SCREEN) {

    if (userLoggedIn) {
      showUserScreen("Authorized: " + currentUserRole, currentUserName, "");
      currentScreen = USER_SCREEN;
    } else {
      showUserScreen("The system is ready", "", "");
      currentScreen = STATUS_SCREEN;
    }
  }

  // Обробка дотиків
  if (ts.touched()) {
    Serial.println("---Дотик зареєстровано!---");
    // Перевірка часу бездіяльності
    setBrightness(255);
    if (userLoggedIn && (millis() - lastScanTime) > 180000) {  // 10 хвилин
      Serial.println("яскравість екрану після 3 хвилин бездіяльності.");
      setBrightness(100);
      playClickSound();
    }
    TS_Point p = ts.getPoint();

    if (p.z > TS_MIN_PRESSURE) {
      p.x = map(p.x, TS_MINX, TS_MAXX, 0, tft.width());
      p.y = map(p.y, TS_MINY, TS_MAXY, 0, tft.height());

      //Serial.print("Touch x: ");
      // Serial.print(p.x);
      //Serial.print(", y: ");
      //Serial.println(p.y);

      // Визначаємо область дотику для кнопки "Вийти", розширюючи її
      int logoutButtonX = SCREEN_WIDTH / 2 - UI_BUTTON_WIDTH / 2;  //240/2 - 100/2 = 70
      int logoutButtonY = 150;                                     //SCREEN_HEIGHT - UI_BUTTON_HEIGHT - 20;   //320 - 40 -20 = 260

      // Обробка кнопки "Exit" (якщо користувач авторизований) //  (true && true != USER_SCREEN && 68 > (70 - 10) && 68 < (70 + 100) && 268 > (260 - 10) && 268 < (268 + 40 + 10))
      if (userLoggedIn && currentScreen == USER_SCREEN && p.x > (logoutButtonX - 10)
          && p.x < (logoutButtonX + UI_BUTTON_WIDTH + 10) && p.y > (logoutButtonY - 10)
          && p.y < (logoutButtonY + UI_BUTTON_HEIGHT + 10)) {
        Serial.println("Кнопку 'Вийти' натиснуто");
        playClickSound();

        currentScreen = STATUS_SCREEN;
        handleLogoutButton();
        delay(200);
        while (ts.touched()) delay(50);
      }
      // Обробка кнопок на екрані інформації про ресурс
      else if (currentScreen == RESOURCE_INFO_SCREEN) {
        // Кнопка "Назад"
        if (p.x > (SCREEN_WIDTH / 4 - UI_BUTTON_WIDTH / 2)
            && p.x < (SCREEN_WIDTH / 4 + UI_BUTTON_WIDTH / 2)
            && p.y > (SCREEN_HEIGHT - UI_BUTTON_HEIGHT - 20)
            && p.y < (SCREEN_HEIGHT - 20)) {
          playClickSound();
          showUserScreen("The system is ready", currentUserName, currentUserRole);

          currentScreen = USER_SCREEN;
          resourceDisplayed = false;
          Serial.println("Кнопка 'Назад' натиснута");
        }
        // Кнопка "Змінити"
        else if (p.x > (3 * SCREEN_WIDTH / 4 - UI_BUTTON_WIDTH / 2)
                 && p.x < (3 * SCREEN_WIDTH / 4 + UI_BUTTON_WIDTH / 2)
                 && p.y > (SCREEN_HEIGHT - UI_BUTTON_HEIGHT - 20)
                 && p.y < (SCREEN_HEIGHT - 20)) {
          Serial.println("Кнопка 'Змінити' натиснута");
          playClickSound();
          currentScreen = CHANGE_QUANTITY_SCREEN;
          showChangeQuantityScreen();
        }
      }


      // Обробка клавіатури на екрані зміни кількості ресурсу
      else if (currentScreen == CHANGE_QUANTITY_SCREEN) {
        static String newQuantity = "";
        int startX = 20, startY = 100;  //int startX = 20, startY = 100; = showChangeQuantityScreen

        // Перевіряємо натискання на клавіатуру
        for (int i = 0; i < 10; i++) {
          String key = String(i);
          int row = (i - 1) / 3;
          int col = (i - 1) % 3;
          int x = startX + col * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
          int y = startY + row * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
          if (i == 0) {
            x = startX + KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X;
            y = startY + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
          }
          if (p.x > x && p.x < x + KEYPAD_BUTTON_WIDTH && p.y > y
              && p.y < y + KEYPAD_BUTTON_HEIGHT) {
            newQuantity += key;
            tft.fillRect(10, 65, SCREEN_WIDTH - 20, 30, BG_COLOR);
            tft.setTextColor(TEXT_COLOR);
            tft.setTextSize(2);
            tft.setCursor(10, 65);
            tft.println("New: " + newQuantity);
            playClickSound();
            delay(200);
            while (ts.touched()) delay(50);
          }
        }

        // Перевіряємо кнопку "Видалити"
        int backspaceX = startX;
        int backspaceY = startY + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
        if (p.x > backspaceX && p.x < backspaceX + KEYPAD_BUTTON_WIDTH
            && p.y > backspaceY && p.y < backspaceY + KEYPAD_BUTTON_HEIGHT) {
          if (newQuantity.length() > 0) {
            newQuantity.remove(newQuantity.length() - 1);
          }
          tft.fillRect(10, 65, SCREEN_WIDTH - 20, 30, BG_COLOR);
          tft.setTextColor(TEXT_COLOR);
          tft.setTextSize(2);
          tft.setCursor(10, 65);
          tft.println("New: " + newQuantity);
          playClickSound();
          delay(200);
          while (ts.touched()) delay(50);
        }

        // Перевіряємо кнопку "OK"
        int okX = startX + 2 * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
        int okY = startY + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
        if (p.x > okX && p.x < okX + KEYPAD_BUTTON_WIDTH && p.y > okY
            && p.y < okY + KEYPAD_BUTTON_HEIGHT) {
          if (newQuantity.length() > 0) {
            updateResourceQuantity(currentResourceUID, currentResourceName, newQuantity);
            playSuccessSound();
          }
          newQuantity = "";
          currentScreen = RESOURCE_INFO_SCREEN;
        }

        // Перевіряємо кнопку "Відміна"
        int cancelX = 175;
        int cancelY = 30;
        int cancelWidth = UI_BUTTON_WIDTH / 2;
        int cancelHeight = UI_BUTTON_HEIGHT - 10;

        if (p.x > cancelX && p.x < cancelX + cancelWidth
            && p.y > cancelY && p.y < cancelY + cancelHeight) {
          playClickSound();
          newQuantity = "";
          showUserScreen("Authorized: " + currentUserName, currentUserName, currentUserRole);
          currentScreen = USER_SCREEN;
        }
      }
    } else {
      Serial.println("Тиск недостатній");
    }
  }

  // Перевірка часу бездіяльності
  if (userLoggedIn && (millis() - lastScanTime) > 600000) {  // 10 хвилин
    Serial.println("Сесія завершена через 10 хвилин бездіяльності.");
    userLoggedIn = false;
    userToken = "";
    currentUserName = "";
    currentUserRole = "";
    currentResourceUID = "";
    playErrorSound();
    showUserScreen("Session ended", "", "");
    delay(3000);
    showUserScreen("The system is ready", "", "");
  }
}

////////////////
void checkResource(String uid) {
  if (WiFi.status() == WL_CONNECTED) {
    showMessage("Resource check...", ACCENT_COLOR, 1, 30);
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    String postData = "action=check&uid=" + uid + "&token=" + userToken;
    time_start_http = millis();

    Serial.println("Відправка на сервер: " + postData);
    int httpResponseCode = http.POST(postData);
    if (httpResponseCode > 0) {
      String response = http.getString();
      time_end_http = millis();

      // ----------------------- ПАРСИНГ T_SERVER З ВІДПОВІДІ -----------------------
      int index = response.indexOf("|T_SERVER=");
      if (index != -1) {
        // Вилучаємо число після =
        String serverTimeStr = response.substring(index + 10);
        T_server = serverTimeStr.toInt();
        // Обрізаємо час, щоб отримати чисту відповідь
        response = response.substring(0, index);
      } else {
        T_server = 0;  // Якщо час не отримано
      }

      Serial.println("Відповідь сервера: " + response);

      int dbIndex = response.indexOf("DB|");
      if (dbIndex != -1) {
        String finalResponse = response.substring(dbIndex);
        String parts[14];  // розмір масиву для полів
        int partCount = 0;
        int lastIndex = 0;
        for (int i = 0; i < finalResponse.length(); i++) {
          if (finalResponse.charAt(i) == '|') {
            parts[partCount++] = finalResponse.substring(lastIndex, i);
            lastIndex = i + 1;
          }
        }
        parts[partCount++] = finalResponse.substring(lastIndex);

        if (parts[6] == "RESOURCE") {
          currentResourceName = parts[7];
          currentResourceCategory = parts[8];
          currentResourceQuantity = parts[9];
          currentResourceAddedBy = parts[11];  // індекс для імені автора
          lastUpdatedDate = parts[13];         // отримуємо дату
          T_END_TOTAL = millis();

          showResourceInfoScreen();
          playSuccessSound();
        } else if (parts[6] == "RESOURCE_NOT_FOUND") {
          T_END_TOTAL = millis();

          showMessage("UID not found", ERROR_COLOR, 2, 20);
          playErrorSound();
          delay(2000);
          showAddResourceScreen(uid);  // Пропонуємо додати новий ресурс
        } else {
          T_END_TOTAL = millis();

          showMessage("Unknown server response!", ERROR_COLOR, 1, 30);
          playErrorSound();
        }
      } else if (response.indexOf("INVALID_TOKEN_OR_UID") != -1) {
        T_END_TOTAL = millis();

        userLoggedIn = false;
        userToken = "";
        currentUserName = "";
        currentUserRole = "";
        currentUserUID = "";

        showMessage("Session is invalid! Log in again.", ERROR_COLOR, 1, 30);
        playErrorSound();
      } else {
        T_END_TOTAL = millis();

        showMessage("Unknown server response!", ERROR_COLOR, 1, 30);
        playErrorSound();
      }
    } else {
      T_END_TOTAL = millis();

      showMessage("No connection to the server.", ERROR_COLOR, 1, 30);
      currentScreen = USER_SCREEN;

      playErrorSound();
    }
    http.end();
    // ----------------------- РОЗРАХУНКИ ТА ЛОГУВАННЯ ДЛЯ ДОСЛІДЖЕННЯ -----------------------
    unsigned long T_READ = time_end_read - time_start_read;                  // Т1 точка часу виявлення мітки - точка часу закінчення зчитування
    unsigned long T_MEREZHA_Z_SERVEROM = time_end_http - time_start_http;    // Т5 точка часу  прийняття передачі з серверу - точка часу початку передачі http
    unsigned long T_MEREZHA = (time_end_http - time_start_http) - T_server;  // Т2 точка часу  прийняття передачі з серверу - точка часу початку передачі http
    unsigned long T_ZAGALNYI = 0;

    T_ZAGALNYI = T_END_TOTAL - time_start_read;  // Т4 точка часу виводу інфо на екрані - точка часу початку зчитування + час зчитування

    Serial.println("\n--- РЕЗУЛЬТАТ ЦИКЛУ ДОСЛІДЖЕННЯ ---");
    Serial.print("T_ZAGALNYI (T4): ");
    Serial.print(T_ZAGALNYI);
    Serial.println(" ms");
    Serial.print("T_MEREZHA_Z_SERVEROM (T5): ");
    Serial.print(T_MEREZHA_Z_SERVEROM);
    Serial.println(" ms");
    Serial.print("T_MEREZHA (T2): ");
    Serial.print(T_MEREZHA);
    Serial.println(" ms");
    Serial.print("T_SERVER (T3): ");
    Serial.print(T_server);
    Serial.println(" ms");
    Serial.print("T_READ (T1): ");
    Serial.print(T_READ);
    Serial.println(" ms");
    Serial.println("-------------------------------------");

    Serial.print(" time_start_http ");
    Serial.print(time_start_http);

    Serial.print(" time_end_http ");
    Serial.print(time_end_http);

    Serial.print(" T_END_TOTAL ");
    Serial.println(T_END_TOTAL);

    Serial.print("time_start_read ");
    Serial.print(time_start_read);

    Serial.print(" time_end_read ");
    Serial.println(time_end_read);
    Serial.println("-------------------------------------");
    send_metrics_to_log(T_READ, T_MEREZHA_Z_SERVEROM, T_server, T_ZAGALNYI, T_MEREZHA);

    delay(3000);

    if (userLoggedIn && !resourceDisplayed) {
      showUserScreen("Authorized: " + currentUserName, currentUserName, currentUserRole);
    }
  } else {
    showMessage("WiFi not connected!", ERROR_COLOR, 2, 140);
    playErrorSound();
    delay(3000);
    if (userLoggedIn) {
      showUserScreen("Authorized: " + currentUserName, currentUserName, currentUserRole);
    } else {
      showUserScreen("The system is ready", "", "");
    }
  }
}
//////////////////
// інтерфейс інфо ресурсу, кнопки back та change
void showResourceInfoScreen() {

  tft.fillScreen(BG_COLOR);
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(2);  //ширина 12, висота 16
  tft.setCursor(10, 10);
  tft.println("Info resource:");
  tft.drawRect(5, 5, SCREEN_WIDTH - 10, SCREEN_HEIGHT - 10, ACCENT_COLOR);  // Рамка

  // Виведення імені
  tft.setCursor(10, 40);
  tft.setTextSize(1);  //ширина 6, висота 8
  tft.setTextColor(ACCENT_COLOR);
  tft.print("Name:      ");
  tft.setTextColor(TEXT_COLOR);
  tft.println(currentResourceName);

  // Виведення категорії
  tft.setCursor(10, 52);
  tft.setTextColor(ACCENT_COLOR);
  tft.print("Category:  ");
  tft.setTextColor(TEXT_COLOR);
  tft.println(currentResourceCategory);

  // Виведення кількості
  tft.setCursor(10, 64);
  tft.setTextColor(ACCENT_COLOR);
  tft.print("QTY:       ");
  tft.setTextColor(TEXT_COLOR);
  tft.println(currentResourceQuantity);

  // Виведення автора
  tft.setCursor(10, 76);
  tft.setTextColor(ILI9341_BLUE);
  tft.print("Added by:  ");
  tft.setTextColor(TEXT_COLOR);
  tft.println(currentResourceAddedBy);
  tft.setTextSize(1);
  tft.setCursor(10, 88);
  tft.println(lastUpdatedDate);
  // Кнопка "Назад" (розташована зліва внизу)
  drawButton(SCREEN_WIDTH / 4 - UI_BUTTON_WIDTH / 2, SCREEN_HEIGHT - UI_BUTTON_HEIGHT - 20,
             UI_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "Back", BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  // Кнопка "Змінити кількість" (розташована справа внизу)
  drawButton(3 * SCREEN_WIDTH / 4 - UI_BUTTON_WIDTH / 2, SCREEN_HEIGHT - UI_BUTTON_HEIGHT - 20,
             UI_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "Change", BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  resourceDisplayed = true;  // Встановлюємо прапорець, що ресурс відображається
}
////////////////

// Функція для малювання клавіатури з літерами (портретний режим)
void showTextKeyboard() {
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("Enter name :");
  tft.setCursor(10, 40);

  String keyboardRows[] = {
    "1234567890",
    "qwertyuiop",
    "asdfghjkl",
    "zxcvbnm",
  };

  int buttonW = KEYPAD_BUTTON_WIDTH_PORTRAIT;
  int buttonH = KEYPAD_BUTTON_HEIGHT_PORTRAIT;
  int spacingX = KEYPAD_SPACING_X_PORTRAIT;
  int spacingY = KEYPAD_SPACING_Y_PORTRAIT;
  int startY = KEYPAD_START_Y_PORTRAIT;

  for (int i = 0; i < 4; i++) {
    int rowLen = keyboardRows[i].length();
    int rowStartX = (SCREEN_WIDTH - (rowLen * buttonW + (rowLen - 1) * spacingX)) / 2;
    int rowY = startY + i * (buttonH + spacingY);

    if (i == 2) rowStartX += 10;
    if (i == 3) rowStartX += 30;

    for (int j = 0; j < rowLen; j++) {
      char keyChar = isUppercase ? toupper(keyboardRows[i].charAt(j)) : keyboardRows[i].charAt(j);
      String key = String(keyChar);
      drawButton(rowStartX + j * (buttonW + spacingX), rowY, buttonW, buttonH, key, BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
    }
  }

  // Малюємо функціональні кнопки в одному нижньому ряду
  int specialKeyY = startY + 4 * (buttonH + spacingY);
  int specialButtonWidth = 50;

  drawButton(5, specialKeyY, specialButtonWidth, buttonH, "Shift", isUppercase ? OK_COLOR : BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 1);
  drawButton(5 + specialButtonWidth + 5, specialKeyY, 70, buttonH, "Space", BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 1);
  drawButton(5 + specialButtonWidth + 5 + 70 + 5, specialKeyY, 50, buttonH, "OK", SUCCESS_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 1);

  drawButton(5, specialKeyY - 45, 60, buttonH, "Back", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 1);
  drawButton(5 + specialButtonWidth + 5 + 70 + 5 + 50 + 5, specialKeyY, 50, buttonH, "<-", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 1);
}

// Функція для введення тексту/чисел з клавіатури
String getInputFromScreen(String prompt, bool isNumeric) {
  String input = "";  // Ініціалізація порожнього рядка для зберігання введених даних

  // Вибір клавіатури: числова або текстова
  if (isNumeric) {
    showPasswordScreen();  // Відображаємо числову клавіатуру для введення пароля/чисел
  } else {
    showTextKeyboard();  // Відображаємо текстову (буквенну) клавіатуру
  }

  // Налаштування та відображення підказки (prompt) на екрані
  tft.setCursor(10, 10);
  tft.fillRect(0, 10, SCREEN_WIDTH - 20, 20, BG_COLOR);

  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(2);
  tft.println(prompt);

  // Очищення області для відображення введеного тексту та налаштування курсора
  tft.fillRect(10, 40, SCREEN_WIDTH - 20, 30, BG_COLOR);
  tft.setCursor(10, 40);
  tft.setTextSize(3);  // Розмір шрифту для введеного тексту (початковий)

  // Нескінченний цикл для очікування натискань на сенсорний екран
  while (true) {
    if (ts.touched()) {
      TS_Point p = ts.getPoint();  // Отримання координат натискання
      // Перетворення координат з сенсорного контролера у координати екрану TFT
      int x = map(p.x, TS_MINX, TS_MAXX, 0, tft.width());
      int y = map(p.y, TS_MINY, TS_MAXY, 0, tft.height());

      // Обробка натискань для числової клавіатури
      if (isNumeric) {
        int startX = 20, startY = 70;
        int buttonW = KEYPAD_BUTTON_WIDTH;
        int buttonH = KEYPAD_BUTTON_HEIGHT;
        int spacingX = KEYPAD_BUTTON_SPACING_X;
        int spacingY = KEYPAD_BUTTON_SPACING_Y;

        int buttonIndex = -1;

        // Пошук натиснутої кнопки в сітці 3x3 (1-9)
        for (int row = 0; row < 3; row++) {
          for (int col = 0; col < 3; col++) {
            int buttonX = startX + col * (buttonW + spacingX);
            int buttonY = startY + row * (buttonH + spacingY);
            if (x > buttonX && x < buttonX + buttonW && y > buttonY && y < buttonY + buttonH) {
              buttonIndex = row * 3 + col + 1;  // 1, 2, 3...9
              playClickSound();                 // Відтворення звуку натискання
              break;
            }
          }
          if (buttonIndex != -1) break;
        }

        // Кнопки нижнього ряду: 0, Del, OK
        int bottomY = startY + 3 * (buttonH + spacingY);

        // Кнопка '0'
        if (x > startX + (buttonW + spacingX) && x < startX + 2 * (buttonW + spacingX) && y > bottomY && y < bottomY + buttonH) {
          playClickSound();
          buttonIndex = 0;
        }
        // Кнопка 'Del'
        else if (x > startX && x < startX + buttonW && y > bottomY && y < bottomY + buttonH) {
          playClickSound();
          buttonIndex = 10;
        }
        // Кнопка 'OK'
        else if (x > startX + 2 * (buttonW + spacingX) && x < startX + 3 * (buttonW + spacingX) && y > bottomY && y < bottomY + buttonH) {
          playClickSound();
          buttonIndex = 11;
        }

        // Обробка натискання на кнопку
        if (buttonIndex != -1) {
          if (buttonIndex >= 0 && buttonIndex <= 9) {
            input += String(buttonIndex);
          } else if (buttonIndex == 10) {  // Del
            if (input.length() > 0) input.remove(input.length() - 1);
          } else if (buttonIndex == 11) {  // OK
            return input;                  // Повертаємо введений рядок
          }
        }
        // Обробка натискань для текстової клавіатури
      } else {
        String keyboardRows[] = {
          "1234567890",
          "qwertyuiop",
          "asdfghjkl",
          "zxcvbnm",
        };

        int buttonW = KEYPAD_BUTTON_WIDTH_PORTRAIT;
        int buttonH = KEYPAD_BUTTON_HEIGHT_PORTRAIT;
        int spacingX = KEYPAD_SPACING_X_PORTRAIT;
        int spacingY = KEYPAD_SPACING_Y_PORTRAIT;
        int startY = KEYPAD_START_Y_PORTRAIT;

        bool handled = false;

        // Перевірка функціональних кнопок
        int specialKeyY = startY + 4 * (buttonH + spacingY);

        // Shift
        if (x > 5 && x < 5 + 50 && y > specialKeyY && y < specialKeyY + buttonH) {
          isUppercase = !isUppercase;  // Зміна регістру
          playClickSound();
          // Оновлення клавіатури з новим регістром
          showTextKeyboard();
          handled = true;
        }
        // Пробіл
        else if (x > 5 + 50 + 5 && x < 5 + 50 + 5 + 70 && y > specialKeyY && y < specialKeyY + buttonH) {
          input += " ";
          handled = true;
          playClickSound();
        }
        // OK
        else if (x > 5 + 50 + 5 + 70 + 5 && x < 5 + 50 + 5 + 70 + 5 + 50 && y > specialKeyY && y < specialKeyY + buttonH) {
          playClickSound();
          return input;
        }

        // Back (Оновлені координати спрацювання)
        else if (x > 5 && x < 5 + 60 && y > specialKeyY - 45 && y < specialKeyY - 45 + buttonH) {
          playClickSound();
          return "BACK";
        }
        // <- (Оновлені координати спрацювання)
        else if (x > (5 + 50 + 5 + 70 + 5 + 50 + 5) && x < (5 + 50 + 5 + 70 + 5 + 50 + 5) + 50 && y > specialKeyY && y < specialKeyY + buttonH) {
          if (input.length() > 0) input.remove(input.length() - 1);
          playClickSound();
          handled = true;
        }

        // Обробка літер і цифр
        if (!handled) {
          for (int i = 0; i < 4; i++) {
            int rowLen = keyboardRows[i].length();
            int rowStartX = (SCREEN_WIDTH - (rowLen * buttonW + (rowLen - 1) * spacingX)) / 2;

            if (i == 2) rowStartX += 10;
            if (i == 3) rowStartX += 30;

            int rowY = startY + i * (buttonH + spacingY);

            for (int j = 0; j < rowLen; j++) {
              int buttonX = rowStartX + j * (buttonW + spacingX);
              if (x > buttonX && x < buttonX + buttonW && y > rowY && y < rowY + buttonH) {
                // Визначення символу: якщо isUppercase = true, використовуємо великі літери
                char c = isUppercase ? toupper(keyboardRows[i].charAt(j)) : keyboardRows[i].charAt(j);
                input += c;
                handled = true;
                playClickSound();
                break;
              }
            }
            if (handled) break;
          }
        }
      }

      // Очищення та відображення поточного введеного тексту на екрані
      tft.fillRect(10, 40, SCREEN_WIDTH - 20, 30, BG_COLOR);
      tft.setCursor(10, 40);
      tft.setTextSize(2);

      tft.print(input);
      delay(200);
      while (ts.touched()) delay(50);
    }
  }
}


//  Отримання категорій з сервера ---
void getCategoriesFromServer() {
  Serial.println("Fetching categories from server...");
  categories.clear();  // Очищаємо старий список
  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int httpResponseCode = http.POST("action=get_categories");

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("Server response (categories): " + response);

    int lastIndex = 0;
    int nextIndex = 0;
    while (nextIndex != -1) {
      nextIndex = response.indexOf('|', lastIndex);
      if (nextIndex != -1) {
        categories.push_back(response.substring(lastIndex, nextIndex));
        lastIndex = nextIndex + 1;
      } else {
        categories.push_back(response.substring(lastIndex));
      }
    }
    Serial.print("Categories fetched: ");
    Serial.println(categories.size());
  } else {
    Serial.print("Error fetching categories! HTTP response code: ");
    Serial.println(httpResponseCode);
    categories.push_back("Error");  // Додаємо категорію "Error"
  }
  http.end();
}
// User, Resource, ні
void showAddResourceScreen(String uid) {
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(2);
  tft.setCursor(0, 10);
  tft.println("    UID not found");
  tft.println("      Add  new?");


  int usButtonX = (SCREEN_WIDTH / 2) - ((UI_BUTTON_WIDTH + 40) / 2);
  int usButtonY = SCREEN_HEIGHT - (125 + 5 + UI_BUTTON_HEIGHT);

  if (currentUserRole == "admin") {
    // Малюємо верхню кнопку ("ADD_User")
    drawButton(usButtonX, usButtonY, UI_BUTTON_WIDTH + 40, UI_BUTTON_HEIGHT, "User", SUCCESS_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
  }

  // Малюємо верхню кнопку ("ADD_Resource")
  int resButtonX = (SCREEN_WIDTH / 2) - ((UI_BUTTON_WIDTH + 40) / 2);
  int resButtonY = SCREEN_HEIGHT - (80 + 5 + UI_BUTTON_HEIGHT);
  drawButton(resButtonX, resButtonY, UI_BUTTON_WIDTH + 40, UI_BUTTON_HEIGHT, "Resource", SUCCESS_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  // Малюємо нижню кнопку ("No")
  int noButtonX = (SCREEN_WIDTH / 2) - ((UI_BUTTON_WIDTH + 40) / 2);
  int noButtonY = SCREEN_HEIGHT - (UI_BUTTON_HEIGHT + 40);
  drawButton(noButtonX, noButtonY, UI_BUTTON_WIDTH + 40, UI_BUTTON_HEIGHT, "No", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  while (true) {
    if (ts.touched()) {
      TS_Point p = ts.getPoint();
      int x = map(p.x, TS_MINX, TS_MAXX, 0, tft.width());
      int y = map(p.y, TS_MINY, TS_MAXY, 0, tft.height());

      // Перевіряємо натискання кнопки "ADD_User"
      if (x > usButtonX && x < usButtonX + UI_BUTTON_WIDTH
          && y > usButtonY && y < usButtonY + UI_BUTTON_HEIGHT && currentUserRole == "admin") {
        playClickSound();
        delay(300);
        while (ts.touched()) delay(50);
        showAddUserScreen();  // Викликаємо нову функцію
        return;               // Повертаємось з поточної функції, щоб уникнути подальшої обробки
      }


      // Перевіряємо натискання кнопки "ADD_resource"
      if (x > resButtonX && x < resButtonX + UI_BUTTON_WIDTH
          && y > resButtonY && y < resButtonY + UI_BUTTON_HEIGHT) {
        playClickSound();
        delay(300);
        while (ts.touched()) delay(50);

        currentScreen = ADD_RESOURCE_SCREEN;
        getCategoriesFromServer();

        String newResourceCategory = "";
        String newResourceName = "";
        String newResourceQuantity = "";

        while (true) {
          newResourceCategory = selectCategoryFromScreen();
          if (newResourceCategory == "") {
            break;
          }

          delay(200);
          while (ts.touched()) delay(50);

          newResourceName = getInputFromScreen("Enter a name:", false);
          if (newResourceName == "BACK") {
            continue;
          } else if (newResourceName == "") {
            break;
          }

          delay(200);
          while (ts.touched()) delay(50);

          newResourceQuantity = getInputFromScreen("Enter the quantity:", true);
          if (newResourceQuantity == "") {
            break;
          }

          postNewResource(uid, newResourceName, newResourceCategory, newResourceQuantity);
          currentScreen = RESOURCE_INFO_SCREEN;
          checkResource(uid);
          return;
        }
        break;
      }
      // Перевіряємо натискання кнопки "No"
      else if (x > noButtonX && x < noButtonX + UI_BUTTON_WIDTH
               && y > noButtonY && y < noButtonY + UI_BUTTON_HEIGHT) {
        playClickSound();
        currentScreen = USER_SCREEN;
        showUserScreen("Authorized UID:    " + currentUserUID, currentUserName, currentUserRole);
        break;
      }

      delay(200);
      while (ts.touched()) delay(50);
    }
  }
}

//  кнопки ок, cancel, клава вибору кількості
String selectCategoryFromScreen() {
  int numCategories = categories.size();
  int selectedCategoryIndex = -1;
  int prevSelectedCategoryIndex = -1;

  // --- Початкове малювання екрана ---
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("Choose a category:");
  tft.drawRect(5, 5, SCREEN_WIDTH - 10, SCREEN_HEIGHT - 10, ACCENT_COLOR);

  const int categoryX = (SCREEN_WIDTH / 2 - CATEGORY_BUTTON_WIDTH) / 2;                        // Центруємо категорію в лівій половині екрану
  const int actionX = (SCREEN_WIDTH / 2 + (SCREEN_WIDTH / 4 - ACTION_BUTTON_WIDTH / 2) + 13);  // Центруємо дію в правій половині екрану

  // Малюємо кнопки категорій зліва
  for (int i = 0; i < numCategories; i++) {
    const int buttonY = 50 + i * (UI_BUTTON_HEIGHT + UI_BUTTON_SPACING);
    drawButton(13, buttonY, CATEGORY_BUTTON_WIDTH, UI_BUTTON_HEIGHT, categories[i], BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
  }

  // Малюємо кнопки "OK" та "Cancel" справа
  const int okButtonY = 50;
  drawButton(actionX, okButtonY, ACTION_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "OK", OK_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  const int cancelButtonY = okButtonY + UI_BUTTON_HEIGHT + UI_BUTTON_SPACING;
  drawButton(actionX, cancelButtonY, ACTION_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "Cancel", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  // --- Цикл обробки торкань ---
  while (true) {
    if (ts.touched()) {
      TS_Point p = ts.getPoint();
      int x = map(p.x, TS_MINX, TS_MAXX, 0, tft.width());
      int y = map(p.y, TS_MINY, TS_MAXY, 0, tft.height());

      // Перевіряємо торкання кнопок категорій
      for (int i = 0; i < numCategories; i++) {
        const int buttonY = 50 + i * (UI_BUTTON_HEIGHT + UI_BUTTON_SPACING);
        if (x > 13 && x < (13 + CATEGORY_BUTTON_WIDTH) && y > buttonY && y < (buttonY + UI_BUTTON_HEIGHT)) {
          selectedCategoryIndex = i;
          playClickSound();
          // Оновлюємо колір вибраної кнопки
          updateCategoryButton(selectedCategoryIndex, true);

          // Якщо була обрана інша категорія, повертаємо її до початкового кольору
          if (prevSelectedCategoryIndex != -1 && prevSelectedCategoryIndex != selectedCategoryIndex) {
            updateCategoryButton(prevSelectedCategoryIndex, false);
          }
          prevSelectedCategoryIndex = selectedCategoryIndex;
          break;
        }
      }

      // Перевіряємо торкання кнопки "OK"
      if (selectedCategoryIndex != -1 && x > actionX && x < (actionX + ACTION_BUTTON_WIDTH) && y > okButtonY && y < (okButtonY + UI_BUTTON_HEIGHT)) {
        playClickSound();
        // Візуальна реакція на натискання
        drawButton(actionX, okButtonY, ACTION_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "OK", PRESSED_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
        delay(100);
        while (ts.touched()) delay(50);
        return categories[selectedCategoryIndex];
      }

      // Перевіряємо торкання кнопки "Cancel"
      if (x > actionX && x < (actionX + ACTION_BUTTON_WIDTH) && y > cancelButtonY && y < (cancelButtonY + UI_BUTTON_HEIGHT)) {
        playClickSound();
        // Візуальна реакція на натискання
        drawButton(actionX, cancelButtonY, ACTION_BUTTON_WIDTH, UI_BUTTON_HEIGHT, "Cancel", PRESSED_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
        delay(100);
        while (ts.touched()) delay(50);
        currentScreen = USER_SCREEN;
        showUserScreen("Authorized UID:     " + currentUserUID, currentUserName, currentUserRole);
        //showUserScreen("Authorized: " + currentUserRole, currentUserName, "");
        return "";
      }
    }
    delay(50);
  }
}

// Функція для додавання нового ресурсу на сервер
void postNewResource(String uid, String name, String category, String quantity) {
  if (WiFi.status() == WL_CONNECTED) {
    showMessage("Adding a resource...", ACCENT_COLOR, 1, 30);
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    //
    String postData = "action=add_resource&uid=" + uid + "&name=" + name + "&category=" + category + "&quantity=" + quantity + "&token=" + userToken + "&user_uid=" + currentUserUID;

    Serial.println("Sending to the server: " + postData);

    int httpResponseCode = http.POST(postData);
    if (httpResponseCode > 0) {
      String payload = http.getString();
      Serial.println("Server response: " + payload);
      if (payload.indexOf("RESOURCE_ADDED") != -1) {
        showMessage("Resource added successfully!", SUCCESS_COLOR, 1, 30);
        playSuccessSound();
      } else {
        showMessage("Error adding resource!", ERROR_COLOR, 1, 30);
        playErrorSound();
      }
    } else {
      showMessage("Server connection error!", ERROR_COLOR, 1, 30);
      playErrorSound();
    }
    http.end();
    delay(2000);
  } else {
    showMessage("WiFi not connected!", ERROR_COLOR, 2, 30);
    playErrorSound();
    delay(2000);
  }
  showResourceInfoScreen();
  currentScreen = RESOURCE_INFO_SCREEN;
}
//////////--------/////////


//////////////////////// Функція для оновлення кількості ресурсу на сервері
void updateResourceQuantity(String uid, String resourceName, String newQuantity) {
  if (WiFi.status() == WL_CONNECTED) {
    showMessage("Update quantity...", ACCENT_COLOR, 1, 30);
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    String postData = "action=update_quantity&uid=" + uid + "&name=" + resourceName + "&quantity=" + newQuantity + "&token=" + userToken + "&user_uid=" + currentUserUID;
    Serial.println("Sending to the server: " + postData);

    int httpResponseCode = http.POST(postData);
    if (httpResponseCode > 0) {
      String payload = http.getString();
      Serial.println("Respond сервера: " + payload);
      if (payload.indexOf("QUANTITY_UPDATED") != -1) {
        showMessage("Quantity updated successfully!", SUCCESS_COLOR, 1, 30);
        currentResourceQuantity = newQuantity;  // Оновлюємо локальне значення
        playSuccessSound();
      } else {
        showMessage("Quantity update error!", ERROR_COLOR, 1, 30);
        playErrorSound();
      }
    } else {
      showMessage("Error connecting to the server!", ERROR_COLOR, 1, 30);
      playErrorSound();
    }
    http.end();
    delay(2000);
  } else {
    showMessage("WiFi not connected!", ERROR_COLOR, 2, 140);
    playErrorSound();
    delay(2000);
  }

  showResourceInfoScreen();
  // Повернутись до екрану інформації про ресурс
}
/////////////

//////////////////////
//клавіатура цифрова зміни кількості ресурсу tft екран
void showChangeQuantityScreen() {
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(ILI9341_CYAN);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("Change in quantity");
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(1);
  tft.setCursor(10, 30);
  tft.println("resource: " + currentResourceName);
  tft.setCursor(10, 45);
  tft.println("current: " + currentResourceQuantity);

  String newQuantity = "";
  tft.setTextSize(2);
  tft.setCursor(10, 65);
  tft.println("New: " + newQuantity);

  // Малюємо клавіатуру
  tft.setTextSize(2);
  int startX = 20, startY = 100;  // int startX = 20, startY = 100; = void loop()  int startX = 20, startY = 100;

  for (int i = 0; i < 10; i++) {
    String key = String(i);
    int row = (i - 1) / 3;
    int col = (i - 1) % 3;
    int x = startX + col * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X);
    int y = startY + row * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
    if (i == 0) {  // кнопка "0" окремо
      x = startX + KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X;
      y = startY + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y);
    }
    drawButton(x, y, KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, key, BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
  }

  // Кнопки "Видалити" та "Готово"
  drawButton(startX, startY + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y), KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, "<-", BUTTON_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);
  drawButton(startX + 2 * (KEYPAD_BUTTON_WIDTH + KEYPAD_BUTTON_SPACING_X), startY + 3 * (KEYPAD_BUTTON_HEIGHT + KEYPAD_BUTTON_SPACING_Y), KEYPAD_BUTTON_WIDTH, KEYPAD_BUTTON_HEIGHT, "OK", SUCCESS_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 2);

  // Кнопка "Відміна"
  drawButton(175, 30, UI_BUTTON_WIDTH / 2, UI_BUTTON_HEIGHT - 10, "cancel", ERROR_COLOR, BUTTON_TEXT_COLOR, BUTTON_BORDER_COLOR, 1);
}
/////////////////
// Функція для оновлення кольору кнопки категорії
void updateCategoryButton(int index, bool isSelected) {
  const int buttonX = 13;  //(SCREEN_WIDTH / 2 - CATEGORY_BUTTON_WIDTH) / 2;
  const int buttonY = 50 + index * (UI_BUTTON_HEIGHT + UI_BUTTON_SPACING);

  uint16_t color = isSelected ? PRESSED_COLOR : BUTTON_COLOR;

  // Малюємо лише фон
  tft.fillRoundRect(buttonX, buttonY, CATEGORY_BUTTON_WIDTH, UI_BUTTON_HEIGHT, 8, color);
  tft.drawRoundRect(buttonX, buttonY, CATEGORY_BUTTON_WIDTH, UI_BUTTON_HEIGHT, 8, BUTTON_BORDER_COLOR);

  // Малюємо текст
  tft.setTextColor(BUTTON_TEXT_COLOR);
  tft.setTextSize(2);
  int16_t x1, y1;
  uint16_t textWidth, textHeight;
  tft.getTextBounds(categories[index], 0, 0, &x1, &y1, &textWidth, &textHeight);
  tft.setCursor(buttonX + (CATEGORY_BUTTON_WIDTH - textWidth) / 2, buttonY + (UI_BUTTON_HEIGHT - textHeight) / 2);
  tft.println(categories[index]);
}

// функція для екрану додавання користувача
void showAddUserScreen() {
  String newUserName = "";
  String newUserPass = "";

  // Початкове відображення екрану
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(TEXT_COLOR);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("Add New User");

  // Введення імені користувача
  newUserName = getInputFromScreen("Enter name:", false);  //false символьна клавіатура
  if (newUserName == "BACK" || newUserName == "") {
    return;
  }

  // Введення пароля
  newUserPass = getInputFromScreen("Enter password:", true);  //true цифрова клавіатура
  if (newUserPass == "BACK" || newUserPass == "") {
    return;
  }

  // Відправлення даних на сервер
  postNewUser(newUserName, newUserPass);
}

void postNewUser(String userName, String userPass) {
  if (WiFi.status() == WL_CONNECTED) {
    showMessage("Adding a user...", ACCENT_COLOR, 1, 30);
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    // Оновлено: додано відсканований UID нового користувача до postData
    String postData = "action=add_user&uid=" + currentResourceUID + "&name=" + userName + "&password=" + userPass + "&token=" + userToken + "&user_uid=" + currentUserUID;

    Serial.println("Sending to the server: " + postData);

    int httpResponseCode = http.POST(postData);
    if (httpResponseCode > 0) {
      String payload = http.getString();
      Serial.println("Server response: " + payload);
      if (payload.indexOf("USER_ADDED") != -1) {
        showMessage("User added successfully!", SUCCESS_COLOR, 1, 30);
        playSuccessSound();
      } else {
        showMessage("Error adding user! " + payload, ERROR_COLOR, 1, 30);
        playErrorSound();
      }
    } else {
      showMessage("Server connection error!", ERROR_COLOR, 1, 30);
      playErrorSound();
    }
    http.end();
    delay(2000);
  } else {
    showMessage("WiFi not connected!", ERROR_COLOR, 2, 30);
    playErrorSound();
    delay(2000);
  }

  showUserScreen("Authorized: " + currentUserRole, currentUserName, "");
  currentScreen = USER_SCREEN;
}