#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_PN532.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include <vector>



// --- ОГОЛОШЕННЯ ОБʼЄКТІВ (extern) ---
extern Adafruit_ILI9341 tft;
extern XPT2046_Touchscreen ts;
extern Adafruit_PN532 nfc;

// --- ГЛОБАЛЬНІ ЗМІННІ (extern) ---
extern String currentResourceName;
extern String currentResourceCategory;
extern String currentResourceQuantity;
extern String currentResourceAddedBy;
extern String currentResourceUID;
extern String lastUpdatedDate;

extern String userToken;
extern String currentUserName;
extern String currentUserRole;
extern bool userLoggedIn;
extern bool resourceDisplayed;
//extern bool isUppercase;

extern bool button_state;
extern unsigned long lastScanTime;
extern unsigned long lastNfcScan;
// ----------------------- ГЛОБАЛЬНІ ЗМІННІ ДЛЯ ДОСЛІДЖЕННЯ -----------------------
extern unsigned long time_end_read;    //
extern unsigned long time_start_http;  //
extern unsigned long time_start_read;  // Початок відліку (одразу після зчитування UID)
extern unsigned long time_end_http;    // Кінець HTTP-запиту/відповіді (T1)
extern unsigned long T_END_TOTAL;      // Кінець всього циклу (T4)

// Змінні для зберігання часу компонентів (у мс)
extern unsigned long T_server;
extern unsigned long T_zagalny;

//extern String userName;
//extern String userRole;
extern String token;
//extern bool loggedIn;
extern String currentUserUID;
extern const int maxBrightness;

extern std::vector<String> categories;
//extern int usButtonX;
//extern int usButtonY;

  enum ScreenState {
    FIRST_SCREEN,
    STATUS_SCREEN,
    USER_SCREEN,
    RESOURCE_INFO_SCREEN,
    ADD_RESOURCE_SCREEN,
    CHANGE_QUANTITY_SCREEN
  };
extern ScreenState currentScreen;


// --- ПРОТОТИПИ ФУНКЦІЙ ---
void drawButton(int x, int y, int w, int h, String text, uint16_t bgColor, uint16_t textColor, uint16_t borderColor, int textSize);
void showUserScreen(String mainMessage, String user, String role);
void showPasswordScreen();
void showMessage(String message, uint16_t color, int textSize, int yPos);
String getPasswordFromScreen();
void authorizeUser(String uid);
void checkResource(String uid);
void showResourceInfoScreen();
void showAddResourceScreen(String uid);
String getInputFromScreen(String prompt, bool isNumeric);
String selectCategoryFromScreen();
void updateResourceQuantity(String uid, String resourceName, String newQuantity);
void postNewResource(String uid, String name, String category, String quantity);
void handleLogoutButton();
void handleAddResourceScreenTouch(String uid, int& stage, String& newResourceName, String& newResourceCategory);
void setBrightness(int newBrightness);
void showChangeQuantityScreen();
void playClickSound();
void playSuccessSound();
void playErrorSound();
void scanNfcTag();
void getCategoriesFromServer();
void updateCategoryButton(int index, bool isSelected);
void showTextKeyboard();
void playStartSound();
void playSuccessAuthSound();
void playEndSound();
void showAddUserScreen();
void postNewUser(String userName, String userPass);
void send_metrics_to_log(unsigned long t_read, unsigned long t_merezha_z_serverom, unsigned long t_server, unsigned long t_zagalny, unsigned long t_merezha);
#endif
