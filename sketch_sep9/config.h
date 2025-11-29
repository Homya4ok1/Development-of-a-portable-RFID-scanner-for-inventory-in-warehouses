#ifndef CONFIG_H
#define CONFIG_H

#define serverUrl "http://192.168.1.154:8080/index.php"
#define SERVER_PORT 8080

const int buzzerPin = 32; //27
const int maxBrightness = 255;
const int button = 27; //27
const int ledpin = 33; //27

// Timeouts in milliseconds
#define INACTIVITY_TIMEOUT_MS 60000  // 60 секунд бездіяльності

// Піни для PN532 (I2C)
#define SDA_PIN 12  // 33
#define SCL_PIN 13  // 32
// GPIOs
#define TFT_CS 17
#define TFT_DC 16
#define TFT_RST 4
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_MISO 19
#define TOUCH_CS 5
#define TOUCH_IRQ 15

#define PN532_SCK 12 //21
#define PN532_MISO 13 //14
#define PN532_MOSI 14 //13
#define PN532_CS 21 //12

#define TS_MINX 230
#define TS_MINY 195
#define TS_MAXX 3720
#define TS_MAXY 3720
#define TS_MIN_PRESSURE 10

//#define button 25  // GPIO 0 кнопки
#define TFT_LED 26

// Кнопки
#define UI_BUTTON_WIDTH 100
#define UI_BUTTON_HEIGHT 40
#define UI_BUTTON_SPACING 10
#define KEYPAD_BUTTON_WIDTH 65
#define KEYPAD_BUTTON_HEIGHT 50
#define KEYPAD_BUTTON_SPACING_X 5
#define KEYPAD_BUTTON_SPACING_Y 5
#define KEYPAD_START_X 20
#define KEYPAD_START_Y 80
#define EXIT_BUTTON_X 240
#define EXIT_BUTTON_Y 0
#define EXIT_BUTTON_WIDTH 80
#define EXIT_BUTTON_HEIGHT 50
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define CATEGORY_BUTTON_WIDTH 130
#define ACTION_BUTTON_WIDTH 80

// Кольори
#define SUCCESS_COLOR ILI9341_GREEN
#define ERROR_COLOR 0xE122  // Коралово-червоний для помилок та "Cancel"
#define OK_COLOR 0x0AE1     // Дуже темний сірий для неактивних кнопок
#define TEXT_COLOR 0xE6F9
#define BUTTON_TEXT_COLOR 0xE6F9

#define BG_COLOR 0x1082      // Темно-синій фон
#define ACCENT_COLOR 0x6538  // Небесно-блакитний для акцентів та виділення
#define BUTTON_COLOR 0x3022
#define BUTTON_BORDER_COLOR 0x119C
//#define BUTTON_COLOR 0x39A4    // Темний сіро-синій для кнопок
#define PRESSED_COLOR 0xAC23  // Дещо світліший сірий для натиснутих кнопок

// ---розміри для портретної qwerty клавіатури ---
#define KEYPAD_BUTTON_WIDTH_PORTRAIT 22
#define KEYPAD_BUTTON_HEIGHT_PORTRAIT 40
#define KEYPAD_SPACING_X_PORTRAIT 2
#define KEYPAD_SPACING_Y_PORTRAIT 5
#define KEYPAD_START_X_PORTRAIT 10
#define KEYPAD_START_Y_PORTRAIT 100



#endif
