#include <Danich_SSD130x_Fast.h>

// Выберите режим работы библиотеки одним переключателем:
// OLED_NO_BUFFER — 0 байт ОЗУ, прямой потоковый вывод
// OLED_BUFFER    — 1024 байт ОЗУ, попиксельная графика + умный update()
#define DEMO_MODE OLED_NO_BUFFER

Danich_SSD130x_Fast<DEMO_MODE> myOLED(0x3C);

// Битмап 16x16: горячая чашка с паром (формат vertical byte)
static const uint8_t icon16x16[] PROGMEM = {
  0x00, 0x00, 0xE0, 0x20, 0x26, 0x29, 0x20, 0x26, 0x29, 0x20, 0xE0, 0x40, 0x40, 0x80, 0x00, 0x00,
  0x00, 0x20, 0x5F, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x5F, 0x44, 0x44, 0x23, 0x00, 0x00
};

void setup() {
  myOLED.begin(OLED_1309);   // Для экранов на SSD1306 укажите OLED_1306 (I2C уже настроен на 400 кГц)

  // В буферном режиме по умолчанию используются пиксели Y (0..63).
  // Включаем страничную адресацию (0..7), чтобы один и тот же код работал в обоих режимах:
  if (DEMO_MODE == OLED_BUFFER) myOLED.setPageCoord(true);

  // В профиле OLED_1309 уже установлена оптимальная частота развёртки 0x80 (~115 Гц)
  // для плавной работы аппаратной бегущей строки printTickerHW().

  myOLED.setFont(SmallFontRus);

  // --- СЛАЙД 1: Графика и масштаб 2x ---
  myOLED.setScale(2);
  myOLED.print(F("2x \230\220\210\224\222"), OLED_C, 2); // "2x ШРИФТ" в CP866
  myOLED.setScale(1);

  // Три типа горизонтальных линий на разных страницах (стр. 3, 4 и 5)
  myOLED.drawHLine(10, 25, 108);                // Страница 3 (Y=25): сплошная линия
  myOLED.drawHLine(10, 33, 108, 6, 3);          // Страница 4 (Y=33): длинный пунктир (6 и 3)
  myOLED.drawHLine(10, 41, 108, 1, 2);          // Страница 5 (Y=41): точечная линия (1 и 2)

  // Вертикальные пунктирные линии по бокам (X=5 и X=122)
  myOLED.drawVLine(5, 25, 34, 2, 2);
  myOLED.drawVLine(122, 25, 34, 1, 1);

  // Пунктирная рамка внизу + подпись текущего режима на странице 6
  myOLED.drawRect(10, 45, 108, 15, 4, 2);
  if (DEMO_MODE == OLED_BUFFER) {
    myOLED.print(F("\201\343\344\245\340 1024 \201"), OLED_C, 6); // "Буфер 1024 Б"
    myOLED.update();
  } else {
    myOLED.print(F("\203\340\240\344\250\252\240 0 \216\207\223"), OLED_C, 6); // "Графика 0 ОЗУ"
  }

  delay(4000);

  // --- СЛАЙД 2: Рабочий интерфейс с аппаратной бегущей строкой ---
  myOLED.clrScr();
  myOLED.print(F("Danich_SSD130x_Fast"), OLED_C, 0);
  myOLED.drawHLine(8, 10, 113, 1, 1);           // Точечный разделитель под заголовком
  myOLED.drawRect(8, 16, 112, 24, 3, 2);        // Пунктирная рамка для бегущей строки

  myOLED.invText(true);
  myOLED.print(DEMO_MODE == OLED_BUFFER ? F(" BUF ") : F(" RUN "), 8, 6);
  myOLED.invText(false);

  myOLED.drawBitmap(75, OLED_B, icon16x16, 16, 16);

  myOLED.print(F("v2.1.0 "), 40, OLED_B);
  if (DEMO_MODE == OLED_BUFFER) myOLED.update();
}

void loop() {
  // Аппаратная бегущая строка SSD1309 внутри рамки (окно X=10..117, на SSD1306 сама перейдёт в программный режим).
  // Аргументы: (текст, страница=3, скорость=25мс, winX=10, winW=108, toRight=false [влево], gapCols=0 [кольцо без разрыва])
  // Текст: "Аппаратная кольцевая бегущая строка SSD1309! * " в CP866:
  myOLED.printTickerHW(
      F("\200\257\257\240\340\240\342\255\240\357 \252\256\253\354\346\245\242\240\357 \241\245\243\343\351\240\357 \341\342\340\256\252\240 SSD1309! * "),
      3, 25, 10, 108, false, 0);

  // Параллельно обновляем живой счётчик на странице 6.
  // Проверка !myOLED.isBusy() гарантирует 0 мс ожидания при параллельном выводе поверх printTickerHW:
  static uint32_t tCnt = 0;
  static uint16_t cnt = 0;
  if (!myOLED.isBusy() && (millis() - tCnt >= 200)) {
    tCnt = millis();
    myOLED.printPadZero(cnt++, 4, 96, 6);
    if (DEMO_MODE == OLED_BUFFER) myOLED.update();
  }
}
