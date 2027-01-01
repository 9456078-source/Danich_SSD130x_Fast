// Профили инициализации
static const uint8_t init_cmds_1309[] PROGMEM = {
    SSD1306_DISPLAY_OFF,               // Выключить дисплей на время настройки
    0xFD, 0x12,                        // Command Lock: разблокировать команды (если чип был залочен вендором)
    SSD1306_SET_DISPLAY_CLOCK, 0x80,   // Частота генератора (8) и делитель (0) — быстрый кадр для SSD1309
    SSD1306_SET_MULTIPLEX_RATIO, 0x3F, // Высота матрицы: 64 строки (0x3F + 1)
    SSD1306_SET_DISPLAY_OFFSET, 0x00,  // Вертикальное смещение экрана: 0
    SSD1306_SET_START_LINE | 0,        // Начальная строка сканирования ОЗУ: 0
    SSD1306_ADDR_MODE, 0x00,           // Режим адресации: горизонтальный (автопереход по столбцам и страницам)
    SSD1306_SET_REMAP_L_TO_R,          // Отражение по горизонтали: нормальное (слева направо)
    SSD1306_SET_REMAP_T_TO_D,          // Отражение по вертикали: нормальное (сверху вниз)
    SSD1306_SET_COM_PINS, 0x12,        // Конфигурация выводов COM: альтернативная разводка (для 128x64)
    SSD1306_SET_CONTRAST, 0xCF,        // Начальный контраст / яркость (0x00..0xFF)
    SSD1306_SET_PRECHARGE_PERIOD, 0x18,// Период предзаряда (0x18: фаза1=8 [A[3:0]], фаза2=1 [A[7:4]] — внешний ВВ-питатель, без charge pump)
    SSD1306_SET_VCOM_DESELECT, 0x00,   // Уровень VCOMH deselect ~0.64*VCC (валидные: 00h/34h/3Ch, RESET=34h)
    SSD1306_RAM_ON,                    // Выводить изображение из видеопамяти (GDDRAM)
    SSD1306_INVERT_OFF,                // Инверсия цветов выключена (обычный режим)
    SSD1306_DISPLAY_ON};               // Включить дисплей

static const uint8_t init_cmds_1306[] PROGMEM = {
    SSD1306_DISPLAY_OFF,               // Выключить дисплей на время настройки
    SSD1306_SET_DISPLAY_CLOCK, 0x80,   // Частота генератора (8) и делитель (0) — стандарт для SSD1306
    SSD1306_SET_MULTIPLEX_RATIO, 0x3F, // Высота матрицы: 64 строки (0x3F + 1)
    SSD1306_SET_DISPLAY_OFFSET, 0x00,  // Вертикальное смещение экрана: 0
    SSD1306_SET_START_LINE | 0,        // Начальная строка сканирования ОЗУ: 0
    SSD1306_CHARGE_DCDC_PUMP, 0x14,    // Включить встроенный DC-DC преобразователь питания матрицы (0x14 = вкл)
    SSD1306_ADDR_MODE, 0x00,           // Режим адресации: горизонтальный (автопереход по столбцам и страницам)
    SSD1306_SET_REMAP_L_TO_R,          // Отражение по горизонтали: нормальное (слева направо)
    SSD1306_SET_REMAP_T_TO_D,          // Отражение по вертикали: нормальное (сверху вниз)
    SSD1306_SET_COM_PINS, 0x12,        // Конфигурация выводов COM: альтернативная разводка (для 128x64)
    SSD1306_SET_CONTRAST, 0x8F,        // Начальный контраст / яркость (0x00..0xFF)
    SSD1306_SET_PRECHARGE_PERIOD, 0xF1,// Период предзаряда (0xF1: фаза1=1 [A[3:0]], фаза2=15 [A[7:4]] — под встроенный charge pump)
    SSD1306_SET_VCOM_DESELECT, 0x00,   // Уровень VCOMH deselect ~0.65*VCC (валидные: 00h/20h/30h, RESET=20h)
    SSD1306_RAM_ON,                    // Выводить изображение из видеопамяти (GDDRAM)
    SSD1306_INVERT_OFF,                // Инверсия цветов выключена (обычный режим)
    SSD1306_DISPLAY_ON};               // Включить дисплей
//*********************************************************************

template <uint8_t _BUFF>
bool Danich_SSD130x_Fast<_BUFF>::_begin(OledChip chip, int8_t sda, int8_t scl)
{
#if defined(ESP32) || defined(ESP8266)
  if (sda >= 0 && scl >= 0)
    Wire.begin(sda, scl);
  else
    Wire.begin();
#else
  (void)sda;
  (void)scl;
  Wire.begin();
#endif
  Wire.setClock(400000L);

  chipType = chip;
  const uint8_t *table = (chip == OLED_1309) ? init_cmds_1309 : init_cmds_1306;
  uint8_t size = (chip == OLED_1309) ? sizeof(init_cmds_1309) : sizeof(init_cmds_1306);

  Wire.beginTransmission(dispAddr);
  Wire.write(SSD1306_COMMAND);
  for (uint8_t i = 0; i < size; i++)
  {
    Wire.write(pgm_read_byte(&table[i]));
  }
  uint8_t err = Wire.endTransmission();

  clrScr(false);
  if (_BUFF)
    update();
  return (err == 0); // false = NACK: дисплей не отвечает (нет подключения / неверный адрес)
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::clrScr(bool color)
{
  if (hwScrollOn)
    stopScroll(); // аппаратная прокрутка сдула бы весь свежевыведенный кадр
  uint8_t fillByte = color ? 0xFF : 0x00;
  if (_BUFF)
  {
    memset(arrBuffer, fillByte, 1024);
    _markDirty(0, 127, 0, 7);
    if (flgAutoUpd)
      update();
  }
  else
  {
    _setWindow(0, 127, 0, 7);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);
    for (uint16_t i = 0; i < 1024; i++)
    {
#if !defined(__AVR__)
      if (i > 0 && (i & 63) == 0)
      {
        Wire.endTransmission();
        Wire.beginTransmission(dispAddr);
        Wire.write(SSD1306_DATA);
      }
#endif
      Wire.write(fillByte);
    }
    Wire.endTransmission();
  }
  numX = 0;
  numY = 0;
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_markDirty(uint8_t x0, uint8_t x1, uint8_t p0, uint8_t p1)
{
  if (_BUFF)
  {
    if (x0 < dirtyX0)
      dirtyX0 = x0;
    if (x1 > dirtyX1)
      dirtyX1 = x1;
    if (p0 < dirtyP0)
      dirtyP0 = p0;
    if (p1 > dirtyP1)
      dirtyP1 = p1;
  }
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::update()
{
  if (_BUFF)
  {
    if (dirtyX0 > dirtyX1 || dirtyP0 > dirtyP1)
      return;
    _setWindow(dirtyX0, dirtyX1, dirtyP0, dirtyP1);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);
#if !defined(__AVR__)
    uint8_t txCount = 0;
#endif
    for (uint8_t p = dirtyP0; p <= dirtyP1; p++)
    {
      uint16_t rowBase = (uint16_t)p << 7;
      for (uint8_t x = dirtyX0; x <= dirtyX1; x++)
      {
#if !defined(__AVR__)
        if (txCount >= 64)
        {
          Wire.endTransmission();
          Wire.beginTransmission(dispAddr);
          Wire.write(SSD1306_DATA);
          txCount = 0;
        }
        txCount++;
#endif
        Wire.write(arrBuffer[rowBase + x]);
      }
    }
    Wire.endTransmission();

    dirtyX0 = 128;
    dirtyX1 = 0;
    dirtyP0 = 8;
    dirtyP1 = 0;
  }
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::update(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
  if (_BUFF)
  {
    if (x0 > 127)
      x0 = 127;
    if (x1 > 127)
      x1 = 127;
    if (y0 > 63)
      y0 = 63;
    if (y1 > 63)
      y1 = 63;
    if (x0 > x1)
    {
      uint8_t t = x0;
      x0 = x1;
      x1 = t;
    }
    if (y0 > y1)
    {
      uint8_t t = y0;
      y0 = y1;
      y1 = t;
    }

    uint8_t p0 = y0 >> 3;
    uint8_t p1 = y1 >> 3;
    _setWindow(x0, x1, p0, p1);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);
#if !defined(__AVR__)
    uint8_t txCount = 0;
#endif
    for (uint8_t p = p0; p <= p1; p++)
    {
      uint16_t rowBase = (uint16_t)p << 7;
      for (uint8_t x = x0; x <= x1; x++)
      {
#if !defined(__AVR__)
        if (txCount >= 64)
        {
          Wire.endTransmission();
          Wire.beginTransmission(dispAddr);
          Wire.write(SSD1306_DATA);
          txCount = 0;
        }
        txCount++;
#endif
        Wire.write(arrBuffer[rowBase + x]);
      }
    }
    Wire.endTransmission();
  }
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::invScr(bool invert) { _sendCommand(SSD1306_INVERT_OFF + (invert ? 1 : 0)); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::flipH(bool flip) { _sendCommand(flip ? SSD1306_SET_REMAP_R_TO_L : SSD1306_SET_REMAP_L_TO_R); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::flipV(bool flip) { _sendCommand(flip ? SSD1306_SET_REMAP_D_TO_T : SSD1306_SET_REMAP_T_TO_D); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::displayOff() { _sendCommand(SSD1306_DISPLAY_OFF); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::displayOn() { _sendCommand(SSD1306_DISPLAY_ON); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::setContrast(uint8_t val) { _sendCommand2(SSD1306_SET_CONTRAST, val); }
//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_setPixelBuf(int16_t x, int16_t y, bool color)
{
  if (_BUFF)
  {
    if (x < 0 || x > 127 || y < 0 || y > 63)
      return;
    uint8_t ux = (uint8_t)x;
    uint8_t uy = (uint8_t)y;
    uint8_t p = uy >> 3;
    uint16_t idx = ((uint16_t)p << 7) + ux;
    uint8_t mask = (uint8_t)(1U << (uy & 7));
    if (color)
      arrBuffer[idx] |= mask;
    else
      arrBuffer[idx] &= ~mask;
    _markDirty(ux, ux, p, p);
  }
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawPixel(int16_t x, int16_t y, bool color)
{
  if (x < 0 || x > 127 || y < 0 || y > 63)
    return;
  if (_BUFF)
  {
    _setPixelBuf(x, y, color);
    if (flgAutoUpd)
      update();
  }
  else
  {
    uint8_t ux = (uint8_t)x;
    uint8_t page = (uint8_t)y >> 3;
    _setWindow(ux, ux, page, page);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);
    Wire.write(color ? (uint8_t)(1U << (y & 7)) : 0x00);
    Wire.endTransmission();
  }
}

template <uint8_t _BUFF>
bool Danich_SSD130x_Fast<_BUFF>::getPixel(int16_t x, int16_t y) const
{
  if (_BUFF)
  {
    if (x < 0 || x > 127 || y < 0 || y > 63)
      return false;
    return (arrBuffer[(((uint16_t)(y >> 3)) << 7) + x] & (1U << (y & 7))) != 0;
  }
  return false;
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawHLine(uint8_t x, uint8_t y, uint8_t len, uint8_t dashLen, uint8_t gapLen)
{
  if (x >= 128 || y >= 64 || len == 0)
    return;
  if (x + len > 128)
    len = 128 - x;
  if (dashLen == 0)
    dashLen = 1;

  uint16_t period = (uint16_t)dashLen + gapLen;
  uint16_t step = 0;

  if (_BUFF)
  {
    uint8_t page = y >> 3;
    uint16_t rowBase = (uint16_t)page << 7;
    uint8_t mask = (uint8_t)(1U << (y & 7));
    for (uint8_t i = 0; i < len; i++)
    {
      if (gapLen == 0 || step < dashLen)
        arrBuffer[rowBase + x + i] |= mask;
      if (gapLen > 0 && ++step >= period)
        step = 0;
    }
    _markDirty(x, x + len - 1, page, page);
    if (flgAutoUpd)
      update();
  }
  else
  {
    uint8_t page = y >> 3;
    uint8_t mask = (uint8_t)(1U << (y & 7));
    _setWindow(x, x + len - 1, page, page);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);
    uint8_t tx = 0;
    for (uint8_t i = 0; i < len; i++)
    {
      _writeDataByte((gapLen == 0 || step < dashLen) ? mask : 0x00, tx);
      if (gapLen > 0 && ++step >= period)
        step = 0;
    }
    Wire.endTransmission();
  }
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawVLine(uint8_t x, uint8_t y, uint8_t len, uint8_t dashLen, uint8_t gapLen)
{
  if (x >= 128 || y >= 64 || len == 0)
    return;
  if (y + len > 64)
    len = 64 - y;
  if (dashLen == 0)
    dashLen = 1;

  uint16_t period = (uint16_t)dashLen + gapLen;

  if (_BUFF)
  {
    uint16_t step = 0;
    for (uint8_t i = 0; i < len; i++)
    {
      if (gapLen == 0 || step < dashLen)
      {
        uint8_t py = y + i;
        arrBuffer[(((uint16_t)(py >> 3)) << 7) + x] |= (uint8_t)(1U << (py & 7));
      }
      if (gapLen > 0 && ++step >= period)
        step = 0;
    }
    _markDirty(x, x, y >> 3, (y + len - 1) >> 3);
    if (flgAutoUpd)
      update();
  }
  else
  {
    uint8_t yEnd = y + len - 1;
    uint8_t pageStart = y >> 3;
    uint8_t pageEnd = yEnd >> 3;
    _setWindow(x, x, pageStart, pageEnd);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);

    for (uint8_t p = pageStart; p <= pageEnd; p++)
    {
      uint8_t pageByte = 0x00;
      uint8_t bitStart = (p == pageStart) ? (y & 7) : 0;
      uint8_t bitEnd = (p == pageEnd) ? (yEnd & 7) : 7;

      for (uint8_t b = bitStart; b <= bitEnd; b++)
      {
        uint8_t offset = (uint8_t)(((p << 3) + b) - y);
        if (gapLen == 0 || (offset % period) < dashLen)
          pageByte |= (uint8_t)(1U << b);
      }
      Wire.write(pageByte);
    }
    Wire.endTransmission();
  }
}
//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool color)
{
  if (_BUFF)
  {
    bool prevUpd = flgAutoUpd;
    flgAutoUpd = false;

    int16_t dx = abs(x1 - x0);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t dy = -abs(y1 - y0);
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx + dy;

    for (;;)
    {
      _setPixelBuf(x0, y0, color);
      if (x0 == x1 && y0 == y1)
        break;
      int16_t e2 = err * 2;
      if (e2 >= dy)
      {
        err += dy;
        x0 += sx;
      }
      if (e2 <= dx)
      {
        err += dx;
        y0 += sy;
      }
    }

    flgAutoUpd = prevUpd;
    if (flgAutoUpd)
      update();
  }
  else
  {
    if (y0 == y1 && y0 >= 0)
    {
      if (x0 > x1) { int16_t t = x0; x0 = x1; x1 = t; }
      if (x1 >= 0)
      {
        uint8_t sx = (x0 < 0) ? 0 : (uint8_t)x0;
        drawHLine(sx, (uint8_t)y0, (uint16_t)(x1 - sx + 1) > 128 ? 128 : (uint8_t)(x1 - sx + 1));
      }
    }
    else if (x0 == x1 && x0 >= 0)
    {
      if (y0 > y1) { int16_t t = y0; y0 = y1; y1 = t; }
      if (y1 >= 0)
      {
        uint8_t sy = (y0 < 0) ? 0 : (uint8_t)y0;
        drawVLine((uint8_t)x0, sy, (uint16_t)(y1 - sy + 1) > 64 ? 64 : (uint8_t)(y1 - sy + 1));
      }
    }
  }
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t dashLen, uint8_t gapLen)
{
  if (w == 0 || h == 0)
    return;
  bool prevUpd = flgAutoUpd;
  if (_BUFF)
    flgAutoUpd = false;

  drawHLine(x, y, w, dashLen, gapLen);
  if (h > 1)
    drawHLine(x, y + h - 1, w, dashLen, gapLen);
  if (h > 2)
  {
    drawVLine(x, y + 1, h - 2, dashLen, gapLen);
    if (w > 1)
      drawVLine(x + w - 1, y + 1, h - 2, dashLen, gapLen);
  }

  if (_BUFF)
  {
    flgAutoUpd = prevUpd;
    if (flgAutoUpd)
      update();
  }
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool color)
{
  if (x >= 128 || y >= 64 || w == 0 || h == 0)
    return;
  if (x + w > 128)
    w = 128 - x;
  if (y + h > 64)
    h = 64 - y;

  if (_BUFF)
  {
    for (uint8_t dy = 0; dy < h; dy++)
    {
      uint8_t py = y + dy;
      uint16_t rowBase = (uint16_t)(py >> 3) << 7;
      uint8_t mask = (uint8_t)(1U << (py & 7));
      for (uint8_t dx = 0; dx < w; dx++)
      {
        if (color)
          arrBuffer[rowBase + x + dx] |= mask;
        else
          arrBuffer[rowBase + x + dx] &= ~mask;
      }
    }
    _markDirty(x, x + w - 1, y >> 3, (y + h - 1) >> 3);
    if (flgAutoUpd)
      update();
  }
  else
  {
    uint8_t pStart = y >> 3;
    uint8_t pEnd = (y + h - 1) >> 3;
    uint8_t fillByte = color ? 0xFF : 0x00;
    for (uint8_t p = pStart; p <= pEnd; p++)
    {
      _setWindow(x, x + w - 1, p, p);
      Wire.beginTransmission(dispAddr);
      Wire.write(SSD1306_DATA);
      uint8_t tx = 0;
      for (uint8_t i = 0; i < w; i++)
        _writeDataByte(fillByte, tx);
      Wire.endTransmission();
    }
  }
}
//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawCircle(int16_t x0, int16_t y0, uint8_t r, bool fill, bool color)
{
  if (_BUFF)
  {
    int16_t f = 1 - (int16_t)r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * (int16_t)r;
    int16_t x = 0;
    int16_t y = r;

    auto drawSpan = [&](int16_t sx, int16_t ex, int16_t py)
    {
      if (py < 0 || py > 63)
        return;
      if (sx > ex)
      {
        int16_t t = sx;
        sx = ex;
        ex = t;
      }
      if (ex < 0 || sx > 127)
        return;
      if (sx < 0)
        sx = 0;
      if (ex > 127)
        ex = 127;
      for (int16_t px = sx; px <= ex; px++)
        _setPixelBuf(px, py, color);
    };

    if (fill)
    {
      drawSpan(x0 - r, x0 + r, y0);
    }
    else
    {
      _setPixelBuf(x0, y0 + r, color);
      _setPixelBuf(x0, y0 - r, color);
      _setPixelBuf(x0 + r, y0, color);
      _setPixelBuf(x0 - r, y0, color);
    }

    while (x < y)
    {
      if (f >= 0)
      {
        y--;
        ddF_y += 2;
        f += ddF_y;
      }
      x++;
      ddF_x += 2;
      f += ddF_x;

      if (fill)
      {
        drawSpan(x0 - x, x0 + x, y0 + y);
        drawSpan(x0 - x, x0 + x, y0 - y);
        drawSpan(x0 - y, x0 + y, y0 + x);
        drawSpan(x0 - y, x0 + y, y0 - x);
      }
      else
      {
        _setPixelBuf(x0 + x, y0 + y, color);
        _setPixelBuf(x0 - x, y0 + y, color);
        _setPixelBuf(x0 + x, y0 - y, color);
        _setPixelBuf(x0 - x, y0 - y, color);
        _setPixelBuf(x0 + y, y0 + x, color);
        _setPixelBuf(x0 - y, y0 + x, color);
        _setPixelBuf(x0 + y, y0 - x, color);
        _setPixelBuf(x0 - y, y0 - x, color);
      }
    }
    if (flgAutoUpd)
      update();
  }
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::drawBitmap(uint8_t col, uint8_t row, const uint8_t *bitmap, uint8_t w, uint8_t h, bool invert)
{
  if (!bitmap || w == 0 || h == 0)
    return;

  uint8_t pages = (h + 7) >> 3;
  uint8_t x = (col == OLED_L) ? 0 : (col == OLED_C ? (128 - w) >> 1 : (col == OLED_R ? 128 - w : col));
  if (x >= 128)
    return;

  uint8_t drawW = (x + w > 128) ? (128 - x) : w;
  uint8_t invMask = invert ? 0xFF : 0x00;

  if (_BUFF)
  {
    if (row == OLED_T)
      row = 0;
    else if (row == OLED_C)
      row = (h < 64) ? ((64 - h) >> 1) : 0;
    else if (row == OLED_B)
      row = (h < 64) ? (64 - h) : 0;
    else if (flgPageCoord)
    {
      int8_t topPage = (int8_t)row + 1 - (int8_t)pages;
      row = (topPage < 0) ? 0 : (uint8_t)(topPage << 3);
    }

    if (row >= 64)
      return;
    uint8_t maxY = (row + h > 64) ? 64 : (row + h);
    if ((row & 7) == 0 && (h & 7) == 0)
    {
      uint8_t startPage = row >> 3;
      for (uint8_t p = 0; p < pages; p++)
      {
        uint8_t pageY = startPage + p;
        if (pageY > 7)
          break;
        uint16_t rowOffset = (uint16_t)p * w;
        uint16_t bufBase = ((uint16_t)pageY << 7) + x;
        for (uint8_t k = 0; k < drawW; k++)
        {
          arrBuffer[bufBase + k] = pgm_read_byte(&bitmap[rowOffset + k]) ^ invMask;
        }
      }
    }
    else
    {
      for (uint8_t p = 0; p < pages; p++)
      {
        uint16_t rowOffset = (uint16_t)p * w;
        uint8_t basePy = row + (p << 3);
        if (basePy >= maxY)
          break;
        for (uint8_t k = 0; k < drawW; k++)
        {
          uint8_t b = pgm_read_byte(&bitmap[rowOffset + k]) ^ invMask;
          uint8_t ux = x + k;
          for (uint8_t bit = 0; bit < 8; bit++)
          {
            uint8_t py = basePy + bit;
            if (py >= maxY)
              break;
            uint16_t idx = ((uint16_t)(py >> 3) << 7) + ux;
            uint8_t mask = (uint8_t)(1U << (py & 7));
            if (b & (1U << bit))
              arrBuffer[idx] |= mask;
            else
              arrBuffer[idx] &= ~mask;
          }
        }
      }
    }
    _markDirty(x, x + drawW - 1, row >> 3, (maxY - 1) >> 3);
    if (flgAutoUpd)
      update();
  }
  else
  {
    if (row == OLED_T)
      row = 0;
    else if (row == OLED_C)
      row = (pages < 8) ? ((8 - pages) >> 1) : 0;
    else if (row == OLED_B)
      row = (pages < 8) ? (8 - pages) : 0;
    else if (flgPageCoord)
    {
      int8_t topPage = (int8_t)row + 1 - (int8_t)pages;
      row = (topPage < 0) ? 0 : (uint8_t)topPage;
    }

    if (row >= 8)
      return;
    for (uint8_t p = 0; p < pages; p++)
    {
      uint8_t pageY = row + p;
      if (pageY > 7)
        break;
      _setWindow(x, x + drawW - 1, pageY, pageY);
      Wire.beginTransmission(dispAddr);
      Wire.write(SSD1306_DATA);
      uint8_t tx = 0;
      uint16_t rowOffset = (uint16_t)p * w;
      for (uint8_t k = 0; k < drawW; k++)
      {
        _writeDataByte(pgm_read_byte(&bitmap[rowOffset + k]) ^ invMask, tx);
      }
      Wire.endTransmission();
    }
  }
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::setFont(const uint8_t *font)
{
  if (!font)
    return;

  insFont.font = font;
  insFont.width = pgm_read_byte(font);
  insFont.height = pgm_read_byte(font + 1);
  insFont.firstSymbol = pgm_read_byte(font + 2);
  insFont.sumSymbol = pgm_read_byte(font + 3);
  insFont.isFontSet = true;

  insFont.spaceOffset = (((uint16_t)insFont.sumSymbol * insFont.width * insFont.height) >> 3) + 4;
  insFont.intervals = pgm_read_byte(&font[insFont.spaceOffset]);
}

static __attribute__((noinline)) uint16_t _danichDecodeChar(uint8_t c1, uint8_t c2, uint8_t coding);

static __attribute__((noinline, unused)) uint16_t _danichPrevChar(const uint8_t *base, uint16_t idx, bool isProgmem, bool isUtf8)
{
  if (idx == 0)
  {
    while ((isProgmem ? pgm_read_byte(base + idx) : *(base + idx)) != '\0')
      idx++;
    if (idx == 0)
      return 0;
  }
  idx--;
  if (isUtf8 && idx > 0)
  {
    uint8_t prev = isProgmem ? pgm_read_byte(base + idx - 1) : *(base + idx - 1);
    if (prev == 0xD0 || prev == 0xD1 || prev == 0xC2)
      idx--;
  }
  return idx;
}

template <uint8_t _BUFF>
uint16_t Danich_SSD130x_Fast<_BUFF>::_readCharAt(const uint8_t *base, uint16_t bytePos, bool isProgmem) const
{
  uint8_t c1 = isProgmem ? pgm_read_byte(base + bytePos) : *(base + bytePos);
  if (c1 == '\0')
    return 0;
  uint8_t c2 = (codingName == TXT_UTF8 && (c1 == 0xD0 || c1 == 0xD1 || c1 == 0xC2))
                   ? (isProgmem ? pgm_read_byte(base + bytePos + 1) : *(base + bytePos + 1))
                   : 0;
  return _danichDecodeChar(c1, c2, codingName);
}

template <uint8_t _BUFF>
uint16_t Danich_SSD130x_Fast<_BUFF>::_getGlyphIndex(uint8_t ch) const
{
  uint16_t num = ch;
  uint16_t addr = insFont.spaceOffset + 1;
  for (uint8_t k = 0; k < insFont.intervals; k++, addr += 2)
  {
    if (pgm_read_byte(&insFont.font[addr]) < ch)
      num -= pgm_read_byte(&insFont.font[addr + 1]);
  }
  uint16_t idx = num - insFont.firstSymbol;
  if (ch < insFont.firstSymbol || idx >= insFont.sumSymbol)
    idx = 0;
  return idx;
}
//*********************************************************************
#ifdef RENESAS_CORTEX_M4
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(int num, uint8_t col, uint8_t str, uint8_t sys) {
  bool neg = (num < 0);
  uint16_t n = neg ? (0U - (uint16_t)num) : (uint16_t)num;
  _printNum(n, neg, col, str, sys);
}
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(unsigned int num, uint8_t col, uint8_t str, uint8_t sys) { _printNum((uint16_t)num, false, col, str, sys); }
#else
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(int8_t num, uint8_t col, uint8_t str, uint8_t sys) {
  bool neg = (num < 0);
  uint8_t n = neg ? (0U - (uint8_t)num) : (uint8_t)num;
  _printNum(n, neg, col, str, sys);
}
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(uint8_t num, uint8_t col, uint8_t str, uint8_t sys) { _printNum(num, false, col, str, sys); }
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(int16_t num, uint8_t col, uint8_t str, uint8_t sys) {
  bool neg = (num < 0);
  uint16_t n = neg ? (0U - (uint16_t)num) : (uint16_t)num;
  _printNum(n, neg, col, str, sys);
}
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(uint16_t num, uint8_t col, uint8_t str, uint8_t sys) { _printNum(num, false, col, str, sys); }
#endif

//*********************************************************************
template <uint8_t _BUFF>
template <typename T>
void Danich_SSD130x_Fast<_BUFF>::_printNum(T n, bool isNegative, uint8_t col, uint8_t str, uint8_t sys)
{
  if (sys < 2 || sys > 36)
    sys = 10;
  char buf[34];
  char *ptr = &buf[33];
  *ptr = '\0';

  if (n == 0)
    *(--ptr) = '0';
  else
  {
    while (n > 0)
    {
      uint8_t rem = n % sys;
      *(--ptr) = (rem < 10) ? ('0' + rem) : ('A' + (rem - 10));
      n /= sys;
    }
  }
  if (isNegative)
    *(--ptr) = '-';
  _print(ptr, false, col, str);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(int32_t num, uint8_t col, uint8_t str, uint8_t sys)
{
  bool isNegative = (num < 0);
  uint32_t n = isNegative ? (0UL - (uint32_t)num) : (uint32_t)num;
  _printNum(n, isNegative, col, str, sys);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(uint32_t num, uint8_t col, uint8_t str, uint8_t sys)
{
  _printNum(num, false, col, str, sys);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(double num, uint8_t col, uint8_t str, uint8_t sum)
{
  char buf[20];
  char *ptr = &buf[19];
  *ptr = '\0';

  if (sum > 6) sum = 6;

  bool neg = (num < 0.0);
  if (neg) num = -num;

  uint32_t mult = 1;
  for (uint8_t i = 0; i < sum; i++) mult *= 10;

  uint32_t intPart = (uint32_t)num;
  uint32_t fracPart = (uint32_t)((num - (double)intPart) * mult + 0.5);
  if (fracPart >= mult)
  {
    intPart++;
    fracPart -= mult;
  }

  for (uint8_t i = 0; i < sum; i++)
  {
    *(--ptr) = '0' + (fracPart % 10);
    fracPart /= 10;
  }
  if (sum > 0) *(--ptr) = '.';

  if (intPart == 0) *(--ptr) = '0';
  else
  {
    while (intPart > 0)
    {
      *(--ptr) = '0' + (intPart % 10);
      intPart /= 10;
    }
  }
  if (neg) *(--ptr) = '-';

  _print(ptr, false, col, str);
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(char *txt, uint8_t col, uint8_t str) { print((const char *)txt, col, str); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(const char *txt, uint8_t col, uint8_t str)
{
  if (txt)
    _print(txt, false, col, str);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(const String &str, uint8_t col, uint8_t row) { print(str.c_str(), col, row); }

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(char c, uint8_t x, uint8_t y)
{
  char buf[2] = {c, '\0'};
  _print(buf, false, x, y);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::print(const __FlashStringHelper *txt, uint8_t x, uint8_t y)
{
  if (txt)
    _print(txt, true, x, y);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_printFixed(uint32_t n, bool isNegative, uint8_t decimals, uint8_t width, char padChar, uint8_t col, uint8_t str)
{
  if (decimals > 9) decimals = 9;
  if (width > 14) width = 14;

  char buf[16];
  char *endPtr = &buf[15];
  char *ptr = endPtr;
  *ptr = '\0';

  uint8_t digits = 0;
  do
  {
    if (decimals > 0 && digits == decimals)
      *(--ptr) = '.';
    *(--ptr) = '0' + (n % 10);
    n /= 10;
    digits++;
  } while (n > 0 || digits <= decimals);

  if (isNegative)
    *(--ptr) = '-';

  while ((uint8_t)(endPtr - ptr) < width)
    *(--ptr) = padChar;

  _print(ptr, false, col, str);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printPadZero(uint32_t val, uint8_t width, uint8_t col, uint8_t str)
{
  if (width == 0) return;
  _printFixed(val, false, 0, width, '0', col, str);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printFixed(int32_t val, uint8_t decimals, uint8_t col, uint8_t str, uint8_t width)
{
  bool isNegative = (val < 0);
  uint32_t n = isNegative ? (0UL - (uint32_t)val) : (uint32_t)val;
  _printFixed(n, isNegative, decimals, width, ' ', col, str);
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_print(const void *txt, bool isProgmem, uint8_t col, uint8_t str)
{
  if (!insFont.isFontSet || (insFont.height & 7) > 0)
    return;

  uint8_t fontWidth = insFont.width;
  uint8_t fontPages = insFont.height >> 3;
  uint8_t scale = txtScale;
  uint8_t charStepX = fontWidth * scale;
  uint8_t totalPages = fontPages * scale;
  uint8_t totalH = insFont.height * scale;

  const uint8_t *basePtr = (const uint8_t *)txt;
  uint8_t maxFit = 128 / charStepX;
  uint8_t charCount = 0;
  uint16_t bytePos = 0;
  uint16_t res;
  while (charCount < maxFit && (res = _readCharAt(basePtr, bytePos, isProgmem)) != 0)
  {
    bytePos += (uint8_t)(res >> 8);
    charCount++;
  }

  uint8_t len = charCount * charStepX;

  switch (col)
  {
  case OLED_L:
    numX = 0;
    break;
  case OLED_C:
    numX = (128 - len) >> 1;
    break;
  case OLED_R:
    numX = 128 - len;
    break;
  case OLED_N:
    break;
  default:
    numX = col;
    break;
  }

  if (_BUFF)
  {
    switch (str)
    {
    case OLED_T:
      numY = 0;
      break;
    case OLED_C:
      numY = (64 - totalH) >> 1;
      break;
    case OLED_B:
      numY = 64 - totalH;
      break;
    case OLED_N:
      break;
    default:
      numY = _resolveY(str);
      break;
    }
  }
  else
  {
    switch (str)
    {
    case OLED_T:
      numY = totalPages - 1;
      break;
    case OLED_C:
      numY = ((8 + totalPages) >> 1) - 1;
      break;
    case OLED_B:
      numY = 7;
      break;
    case OLED_N:
      break;
    default:
      numY = _resolveY(str);
      break;
    }
  }

  if (numX >= 128)
    return;
  if (numX + len > 128)
    len = ((128 - numX) / charStepX) * charStepX;
  if (len == 0)
    return;

  uint8_t maxChars = len / charStepX;
  uint8_t invertMask = insFont.inverted ? 0xFF : 0x00;

  if (_BUFF)
  {
    if (numY >= 64)
      return;
    uint8_t endY = (numY + totalH > 64) ? 64 : (numY + totalH);

    if (scale == 1 && (numY & 7) == 0)
    {
      uint8_t startPage = numY >> 3;
      uint16_t curPos = 0;
      for (uint8_t n = 0; n < maxChars; n++)
      {
        uint16_t r = _readCharAt(basePtr, curPos, isProgmem);
        curPos += (uint8_t)(r >> 8);
        uint16_t num = _getGlyphIndex((uint8_t)r);
        uint16_t charBase = num * fontWidth * fontPages + 4;
        uint8_t baseX = numX + n * fontWidth;

        for (uint8_t p = 0; p < fontPages; p++)
        {
          uint8_t pageY = startPage + p;
          if (pageY > 7)
            break;
          uint16_t pageAddr = charBase + (uint16_t)p * fontWidth;
          uint16_t bufBase = ((uint16_t)pageY << 7) + baseX;
          for (uint8_t k = 0; k < fontWidth; k++)
          {
            arrBuffer[bufBase + k] = pgm_read_byte(&insFont.font[pageAddr + k]) ^ invertMask;
          }
        }
      }
    }
    else
    {
      uint16_t curPos = 0;
      for (uint8_t n = 0; n < maxChars; n++)
      {
        uint16_t r = _readCharAt(basePtr, curPos, isProgmem);
        curPos += (uint8_t)(r >> 8);
        uint16_t num = _getGlyphIndex((uint8_t)r);
        uint16_t charBase = num * fontWidth * fontPages + 4;
        uint8_t baseX = numX + n * charStepX;

        for (uint8_t p = 0; p < fontPages; p++)
        {
          uint16_t pageAddr = charBase + (uint16_t)p * fontWidth;
          for (uint8_t k = 0; k < fontWidth; k++)
          {
            uint8_t fontByte = pgm_read_byte(&insFont.font[pageAddr + k]) ^ invertMask;
            for (uint8_t b = 0; b < 8; b++)
            {
              uint8_t py0 = numY + ((p << 3) + b) * scale;
              if (py0 >= endY)
                break;
              bool pix = (fontByte & (1U << b)) != 0;
              uint8_t px0 = baseX + k * scale;
              for (uint8_t sy = 0; sy < scale; sy++)
              {
                uint8_t py = py0 + sy;
                if (py >= endY)
                  break;
                uint16_t rowBase = (uint16_t)(py >> 3) << 7;
                uint8_t mask = (uint8_t)(1U << (py & 7));
                for (uint8_t sx = 0; sx < scale; sx++)
                {
                  uint16_t idx = rowBase + px0 + sx;
                  if (pix)
                    arrBuffer[idx] |= mask;
                  else
                    arrBuffer[idx] &= ~mask;
                }
              }
            }
          }
        }
      }
    }
    _markDirty(numX, numX + len - 1, numY >> 3, (endY - 1) >> 3);
    if (flgAutoUpd)
      update();
  }
  else
  {
    if (scale == 1)
    {
      for (uint8_t p = 0; p < fontPages; p++)
      {
        int8_t pageY = (int8_t)numY + (int8_t)p + 1 - (int8_t)fontPages;
        if (pageY < 0 || pageY > 7)
          continue;

        _setWindow(numX, numX + len - 1, (uint8_t)pageY, (uint8_t)pageY);
        Wire.beginTransmission(dispAddr);
        Wire.write(SSD1306_DATA);
        uint8_t tx = 0;
        uint16_t curPos = 0;

        for (uint8_t n = 0; n < maxChars; n++)
        {
          uint16_t r = _readCharAt(basePtr, curPos, isProgmem);
          curPos += (uint8_t)(r >> 8);
          uint16_t num = _getGlyphIndex((uint8_t)r);
          uint16_t glyphAddr = num * fontWidth * fontPages + (uint16_t)p * fontWidth + 4;
          for (uint8_t k = 0; k < fontWidth; k++)
          {
            _writeDataByte(pgm_read_byte(&insFont.font[glyphAddr + k]) ^ invertMask, tx);
          }
        }
        Wire.endTransmission();
      }
    }
    else
    {
      for (uint8_t tp = 0; tp < totalPages; tp++)
      {
        int8_t pageY = (int8_t)numY + (int8_t)tp + 1 - (int8_t)totalPages;
        if (pageY < 0 || pageY > 7)
          continue;

        _setWindow(numX, numX + len - 1, (uint8_t)pageY, (uint8_t)pageY);
        Wire.beginTransmission(dispAddr);
        Wire.write(SSD1306_DATA);
        uint8_t tx = 0;

        uint8_t srcPage = tp / scale;
        uint8_t subSlice = tp % scale;
        uint8_t bitStart = (subSlice * 8) / scale;
        uint16_t curPos = 0;

        for (uint8_t n = 0; n < maxChars; n++)
        {
          uint16_t r = _readCharAt(basePtr, curPos, isProgmem);
          curPos += (uint8_t)(r >> 8);
          uint16_t num = _getGlyphIndex((uint8_t)r);
          uint16_t glyphAddr = num * fontWidth * fontPages + (uint16_t)srcPage * fontWidth + 4;

          for (uint8_t k = 0; k < fontWidth; k++)
          {
            uint8_t fontByte = pgm_read_byte(&insFont.font[glyphAddr + k]);
            uint8_t outByte = 0;
            for (uint8_t outBit = 0; outBit < 8; outBit++)
            {
              uint8_t srcBit = bitStart + (outBit / scale);
              if (fontByte & (1U << srcBit))
                outByte |= (1U << outBit);
            }
            outByte ^= invertMask;
            for (uint8_t s = 0; s < scale; s++)
              _writeDataByte(outByte, tx);
          }
        }
        Wire.endTransmission();
      }
    }
  }
  numX += len;
}
//*********************************************************************
//*********************************************************************
template <uint8_t _BUFF>
uint16_t Danich_SSD130x_Fast<_BUFF>::printScroll(char *str, uint8_t row, int16_t offsetX, uint8_t winX, uint8_t winW)
{
  return printScroll((const char *)str, row, offsetX, winX, winW);
}

template <uint8_t _BUFF>
uint16_t Danich_SSD130x_Fast<_BUFF>::printScroll(const char *str, uint8_t row, int16_t offsetX, uint8_t winX, uint8_t winW)
{
  if (!str)
    return 0;
  return _printScroll(str, false, row, offsetX, winX, winW, 0);
}

template <uint8_t _BUFF>
uint16_t Danich_SSD130x_Fast<_BUFF>::printScroll(const __FlashStringHelper *txt, uint8_t row, int16_t offsetX, uint8_t winX, uint8_t winW)
{
  if (!txt)
    return 0;
  return _printScroll(txt, true, row, offsetX, winX, winW, 0);
}

template <uint8_t _BUFF>
uint16_t Danich_SSD130x_Fast<_BUFF>::_printScroll(const void *str, bool isProgmem, uint8_t row, int16_t offsetX, uint8_t winX, uint8_t winW, uint16_t loopPeriod)
{
  if (!insFont.isFontSet || (insFont.height & 7) > 0)
    return 0;
  if (winX >= 128 || winW == 0)
    return 0;
  if (winX + winW > 128)
    winW = 128 - winX;

  uint8_t fontWidth = insFont.width;
  uint8_t fontPages = insFont.height >> 3;
  uint8_t scale = txtScale;
  uint8_t charStepX = fontWidth * scale;
  uint8_t totalPages = fontPages * scale;
  if (_BUFF && !flgPageCoord)
    row = (row > 63) ? 7 : (uint8_t)((row >> 3) + totalPages - 1);

  const uint8_t *basePtr = (const uint8_t *)str;
  uint16_t numChars = 0;
  uint16_t bytePos = 0;
  uint16_t res;
  while ((res = _readCharAt(basePtr, bytePos, isProgmem)) != 0)
  {
    bytePos += (uint8_t)(res >> 8);
    numChars++;
  }

  uint16_t totalW = numChars * charStepX;
  if (totalW == 0)
    return 0;

  uint16_t period = (loopPeriod > 0) ? (totalW + loopPeriod - 1) : totalW;
  int16_t startRelX = (int16_t)winX - offsetX;
  uint16_t initPos = 0;

  if (loopPeriod > 0)
  {
    int16_t m = startRelX;
    while (m < 0)
      m += (int16_t)period;
    while (m >= (int16_t)period)
      m -= (int16_t)period;
    initPos = (uint16_t)m;
  }

  uint16_t initBytePos = 0;
  uint8_t initCol = 0;
  uint8_t initSub = 0;
  uint16_t startX = (loopPeriod > 0) ? initPos : (startRelX > 0 ? (uint16_t)startRelX : 0);

  if (startX > 0 && startX < totalW)
  {
    while (startX >= charStepX)
    {
      startX -= charStepX;
      initBytePos += (uint8_t)(_readCharAt(basePtr, initBytePos, isProgmem) >> 8);
    }
    uint8_t rem = (uint8_t)startX;
    initCol = (scale == 1) ? rem : (rem / scale);
    initSub = (scale == 1) ? 0 : (rem % scale);
  }

  uint8_t winEnd = winX + winW;
  uint8_t invertMask = insFont.inverted ? 0xFF : 0x00;

  for (uint8_t tp = 0; tp < totalPages; tp++)
  {
    int8_t pageY = (int8_t)row + (int8_t)tp + 1 - (int8_t)totalPages;
    if (pageY < 0 || pageY > 7)
      continue;

    uint8_t tx = 0;
    if (!_BUFF)
    {
      _setWindow(winX, winEnd - 1, (uint8_t)pageY, (uint8_t)pageY);
      Wire.beginTransmission(dispAddr);
      Wire.write(SSD1306_DATA);
    }

    uint8_t srcPage = tp / scale;
    uint8_t subSlice = tp % scale;
    uint8_t bitStart = (subSlice * 8) / scale;

    int16_t relX = startRelX;
    uint16_t ringPos = initPos;
    uint16_t curBytePos = initBytePos;
    uint8_t colIdx = initCol;
    uint8_t subIdx = initSub;

    uint16_t glyphBase = 0;
    uint8_t cachedOut = invertMask;
    uint8_t curStepBytes = 1;
    bool needGlyph = true;
    bool needCol = true;
    uint16_t bufRowBase = (uint16_t)pageY << 7;

    for (uint8_t sx = winX; sx < winEnd; sx++)
    {
      uint8_t outByteVal = invertMask;
      bool inText = (loopPeriod > 0) ? (ringPos < totalW) : (relX >= 0 && relX < (int16_t)totalW);

      if (inText)
      {
        if (needGlyph)
        {
          uint16_t res = _readCharAt(basePtr, curBytePos, isProgmem);
          curStepBytes = (uint8_t)(res >> 8);
          uint16_t num = _getGlyphIndex((uint8_t)res);
          glyphBase = num * fontWidth * fontPages + (uint16_t)srcPage * fontWidth + 4;
          needGlyph = false;
          needCol = true;
        }

        if (needCol)
        {
          uint8_t fontByte = pgm_read_byte(&insFont.font[glyphBase + colIdx]);
          if (scale == 1)
          {
            cachedOut = fontByte ^ invertMask;
          }
          else
          {
            uint8_t outB = 0;
            for (uint8_t outBit = 0; outBit < 8; outBit++)
            {
              uint8_t srcBit = bitStart + (outBit / scale);
              if (fontByte & (1U << srcBit))
                outB |= (1U << outBit);
            }
            cachedOut = outB ^ invertMask;
          }
          needCol = false;
        }

        outByteVal = cachedOut;

        if (++subIdx >= scale)
        {
          subIdx = 0;
          needCol = true;
          if (++colIdx >= fontWidth)
          {
            colIdx = 0;
            curBytePos += curStepBytes;
            needGlyph = true;
          }
        }
      }

      if (_BUFF)
        arrBuffer[bufRowBase + sx] = outByteVal;
      else
        _writeDataByte(outByteVal, tx);

      if (loopPeriod > 0)
      {
        if (++ringPos >= period)
        {
          ringPos = 0;
          curBytePos = 0;
          colIdx = 0;
          subIdx = 0;
          needGlyph = true;
        }
      }
      else
      {
        relX++;
      }
    }

    if (!_BUFF)
      Wire.endTransmission();
  }

  if (_BUFF)
  {
    int8_t firstPage = (int8_t)row + 1 - (int8_t)totalPages;
    uint8_t p0 = (firstPage < 0) ? 0 : (uint8_t)firstPage;
    uint8_t p1 = (row > 7) ? 7 : row;
    if (p0 <= p1)
      _markDirty(winX, winEnd - 1, p0, p1);
    if (flgAutoUpd)
      update();
  }

  return totalW;
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printTicker(char *str, uint8_t row, uint16_t speedMs, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  printTicker((const char *)str, row, speedMs, winX, winW, toRight, gapCols);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printTicker(const char *str, uint8_t row, uint16_t speedMs, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  if (!str)
    return;
  uint32_t now = millis();
  if (tickerX != 32767 && (now - tTicker < speedMs))
    return;
  tTicker = now;

  _printTicker(str, false, row, winX, winW, toRight, gapCols);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printTicker(const __FlashStringHelper *txt, uint8_t row, uint16_t speedMs, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  if (!txt)
    return;
  uint32_t now = millis();
  if (tickerX != 32767 && (now - tTicker < speedMs))
    return;
  tTicker = now;

  _printTicker(txt, true, row, winX, winW, toRight, gapCols);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_printTicker(const void *str, bool isProgmem, uint8_t row, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  if (winX + winW > 128)
    winW = (winX < 128) ? (128 - winX) : 0;

  int16_t rightEdge = (int16_t)(winX + winW - 1);
  if (tickerX == 32767)
    tickerX = toRight ? (int16_t)winX : rightEdge;

  uint16_t totalW = _printScroll(str, isProgmem, row, tickerX, winX, winW, (uint16_t)gapCols + 1);
  if (totalW == 0)
    return;

  uint16_t period = totalW + gapCols;
  if (toRight)
  {
    if (++tickerX >= (int16_t)winX + (int16_t)period)
      tickerX = (int16_t)winX;
  }
  else
  {
    if (--tickerX <= (int16_t)winX - (int16_t)period)
      tickerX = (int16_t)winX;
  }
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printTickerHW(char *str, uint8_t row, uint16_t speedMs, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  printTickerHW((const char *)str, row, speedMs, winX, winW, toRight, gapCols);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printTickerHW(const char *str, uint8_t row, uint16_t speedMs, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  if (chipType != OLED_1309 || !str)
    return;
  uint32_t now = millis();
  uint16_t waitMs = hwWaitShift ? 20 : (speedMs < 20 ? 0 : speedMs - 20);
  if (now - tTicker < waitMs)
    return;

  _printTickerHW(str, false, row, winX, winW, toRight, gapCols);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::printTickerHW(const __FlashStringHelper *txt, uint8_t row, uint16_t speedMs, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  if (chipType != OLED_1309 || !txt)
    return;
  uint32_t now = millis();
  uint16_t waitMs = hwWaitShift ? 20 : (speedMs < 20 ? 0 : speedMs - 20);
  if (now - tTicker < waitMs)
    return;

  _printTickerHW(txt, true, row, winX, winW, toRight, gapCols);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_printTickerHW(const void *str, bool isProgmem, uint8_t row, uint8_t winX, uint8_t winW, bool toRight, uint8_t gapCols)
{
  if (!insFont.isFontSet || (insFont.height & 7) > 0)
    return;
  uint8_t firstByte = isProgmem ? pgm_read_byte((const uint8_t *)str) : *(const uint8_t *)str;
  if (firstByte == '\0')
    return;
  if (winX >= 128 || winW == 0)
    return;
  if (winX + winW > 128)
    winW = 128 - winX;

  uint8_t endCol = winX + winW - 1;
  uint8_t fontWidth = insFont.width;
  uint8_t fontPages = insFont.height >> 3;
  if (_BUFF && !flgPageCoord)
    row = (row > 63) ? 7 : (uint8_t)((row >> 3) + fontPages - 1);
  int8_t firstPage = (int8_t)row + 1 - (int8_t)fontPages;
  uint8_t p0 = (firstPage < 0) ? 0 : (uint8_t)firstPage;
  uint8_t p1 = (row > 7) ? 7 : row;
  if (p0 > p1)
    return;

  uint32_t now = millis();

  if (!hwWaitShift)
  {
    tTicker = now;

    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_COMMAND);
    Wire.write(toRight ? 0x2C : 0x2D);
    Wire.write(0x00);
    Wire.write(p0);
    Wire.write(0x01);
    Wire.write(p1);
    Wire.write(0x00);
    Wire.write(winX);
    Wire.write(endCol);
    Wire.endTransmission();

    hwScrollOn = true;
    hwWaitShift = true;
  }
  else
  {
    uint8_t invertMask = insFont.inverted ? 0xFF : 0x00;
    uint8_t targetCol = toRight ? winX : endCol;

    tTicker = now;
    hwWaitShift = false;
    _setWindow(targetCol, targetCol, p0, p1);
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);

    const uint8_t *base = (const uint8_t *)str;
    uint8_t c1 = 0;

    bool isUtf8 = (codingName == TXT_UTF8);

    if (hwSpaceCols == 0)
    {
      if (toRight && hwCharIdx == 0 && hwColIdx == 0)
        hwCharIdx = _danichPrevChar(base, 0, isProgmem, isUtf8);
      c1 = isProgmem ? pgm_read_byte(base + hwCharIdx) : *(base + hwCharIdx);
    }

    if (hwSpaceCols == 0 && c1 == '\0')
    {
      hwCharIdx = 0;
      if (gapCols > 0)
        hwSpaceCols = gapCols;
      else
        c1 = isProgmem ? pgm_read_byte(base) : *base;
    }

    if (hwSpaceCols > 0 || c1 == '\0')
    {
      if (hwSpaceCols > 0)
        hwSpaceCols--;
      for (uint8_t p = p0; p <= p1; p++)
        Wire.write(invertMask);
    }
    else
    {
      const uint8_t *ptr = base + hwCharIdx;
      uint8_t c2 = isUtf8 ? (isProgmem ? pgm_read_byte(ptr + 1) : *(ptr + 1)) : 0;
      uint16_t res = _danichDecodeChar(c1, c2, codingName);
      uint16_t num = _getGlyphIndex((uint8_t)res);
      uint16_t charBase = num * fontWidth * fontPages + 4;
      uint8_t drawCol = toRight ? (fontWidth - 1 - hwColIdx) : hwColIdx;
      for (uint8_t p = p0; p <= p1; p++)
      {
        uint8_t srcPage = (uint8_t)((int8_t)p - firstPage);
        uint16_t glyphAddr = charBase + (uint16_t)srcPage * fontWidth + drawCol;
        Wire.write(pgm_read_byte(&insFont.font[glyphAddr]) ^ invertMask);
      }
      if (++hwColIdx >= fontWidth)
      {
        hwColIdx = 0;
        if (toRight)
        {
          if (hwCharIdx == 0 && gapCols > 0)
            hwSpaceCols = gapCols;
          else
            hwCharIdx = _danichPrevChar(base, hwCharIdx, isProgmem, isUtf8);
        }
        else
        {
          hwCharIdx += (uint8_t)(res >> 8);
        }
      }
    }
    Wire.endTransmission();
  }
}

//*********************************************************************
// Останов аппаратной прокрутки SSD1309 (0x2E) + полный сброс состояния тикера.
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::stopScroll()
{
  if (chipType == OLED_1309 && hwScrollOn)
  {
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_COMMAND);
    Wire.write(0x2E); // DEACTIVATE_SCROLL
    Wire.endTransmission();
    hwScrollOn = false;
  }
  tickerX = 32767;
  hwCharIdx = 0;
  hwColIdx = 0;
  hwSpaceCols = 0;
  hwWaitShift = false;
}

//*********************************************************************
static __attribute__((noinline)) uint16_t _danichDecodeChar(uint8_t c1, uint8_t c2, uint8_t coding)
{
  if (coding == TXT_UTF8)
  {
    if (c1 == 0xD0)
    {
      if (c2 >= 0x90 && c2 <= 0xBF) return 0x0200 | (uint8_t)(c2 - 0x10);
      if (c2 == 0x81) return 0x02F0;
    }
    else if (c1 == 0xD1)
    {
      if (c2 >= 0x80 && c2 <= 0x8F) return 0x0200 | (uint8_t)(c2 + 0x60);
      if (c2 == 0x91) return 0x02F1;
    }
    else if (c1 == 0xC2 && c2 == 0xB0)
    {
      return 0x02F8;
    }
  }
  else if (coding == TXT_WIN1251)
  {
    if (c1 >= 0xC0 && c1 <= 0xEF) return 0x0100 | (uint8_t)(c1 - 0x40);
    if (c1 >= 0xF0) return 0x0100 | (uint8_t)(c1 - 0x10);
    if (c1 == 0xA8) return 0x01F0;
    if (c1 == 0xB8) return 0x01F1;
  }
  return 0x0100 | c1;
}

//*********************************************************************
template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_writeDataByte(uint8_t data, uint8_t &txCount)
{
#if !defined(__AVR__)
  if (txCount >= 64)
  {
    Wire.endTransmission();
    Wire.beginTransmission(dispAddr);
    Wire.write(SSD1306_DATA);
    txCount = 0;
  }
  txCount++;
#else
  (void)txCount;
#endif
  Wire.write(data);
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_setWindow(uint8_t col0, uint8_t col1, uint8_t page0, uint8_t page1)
{
  if (hwWaitShift)
  {
    while (millis() - tTicker < 20);
  }
  Wire.beginTransmission(dispAddr);
  Wire.write(SSD1306_COMMAND);
  Wire.write(SSD1306_ADDR_COLUMN);
  Wire.write(col0);
  Wire.write(col1);
  Wire.write(SSD1306_ADDR_PAGE);
  Wire.write(page0);
  Wire.write(page1);
  Wire.endTransmission();
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_sendCommand(uint8_t command)
{
  Wire.beginTransmission(dispAddr);
  Wire.write(SSD1306_COMMAND);
  Wire.write(command);
  Wire.endTransmission();
}

template <uint8_t _BUFF>
void Danich_SSD130x_Fast<_BUFF>::_sendCommand2(uint8_t command, uint8_t arg)
{
  Wire.beginTransmission(dispAddr);
  Wire.write(SSD1306_COMMAND);
  Wire.write(command);
  Wire.write(arg);
  Wire.endTransmission();
}
