// Вывод сообщения на дисплей (строка)
void displayPrint(const String& text, bool clear) {
    switch (typeDevice) {
        case 0: // OLED
            if (clear) { oled.clear(); oled.home(); }
            else oled.setCursor(0, 3);
            oled.print(text);
            oled.update();
        case 1:
        case 2: // LCD
            if (clear) { lcd.clear(); lcd.setCursor(0, 0); }
            else lcd.setCursor(0, 1);
            lcd.print(text);
            break;
    }
    // Для отладки в Serial
    Serial.println("[DISPLAY] " + text);
}


/* ========================================== DISPLAY PAGES ========================================== */
// Страница 0: Температура и Влажность
void showPageTempHum() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      oled.print("Temp: "); oled.print(temp, 1); oled.println(" C");
      oled.print("Hum:  "); oled.print(hum, 1); oled.println(" %");
      oled.update();
      break;
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("T:"); lcd.print(temp, 1); lcd.print("C ");
      lcd.print("H:"); lcd.print(hum, 1); lcd.print("%");
      lcd.setCursor(0, 1);
      lcd.print(ssidAP);
      break;
    case 3: // Нет дисплея - вывод в Serial
      Serial.println("--- [PAGE 1] Temp & Hum ---");
      Serial.print("Temp: "); Serial.print(temp, 1); Serial.println(" C");
      Serial.print("Hum:  "); Serial.print(hum, 1); Serial.println(" %");
      Serial.print("whoami: "); Serial.println(whoami);
      Serial.println("---------------------------");
      break;
  }
}

// Страница 1: Давление
void showPagePressure() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      oled.print("Press:"); 
      oled.print(pressure, 1); 
      oled.println(" mmHg");
      oled.print("RSSI: "); oled.print(WiFi.RSSI()); oled.println(" dBm");
      oled.update();
      break;
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("P:"); lcd.print(pressure, 1); lcd.print("mmHg");
      lcd.setCursor(0, 1);
      lcd.print("RSSI:"); lcd.print(WiFi.RSSI()); lcd.print("dBm");
      break;
    case 3: // Нет дисплея - вывод в Serial
      Serial.println("--- [PAGE 2] Pressure ---");
      Serial.print("Pressure: "); Serial.print(pressure, 1); Serial.println(" mmHg");
      Serial.print("RSSI:     "); Serial.print(WiFi.RSSI()); Serial.println(" dBm");
      Serial.println("-------------------------");
      break;
  }
}

// Страница 2: SDS011 (PM2.5 / PM10)
void showPagePM() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      oled.print("PM2.5: "); oled.print(pm25, 1); oled.println(" ug/m3");
      oled.print("PM10:  "); oled.print(pm10, 1); oled.println(" ug/m3");
      oled.update();
      break;
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("PM2.5:"); lcd.print(pm25, 1); lcd.print("ug/m3");
      lcd.setCursor(0, 1);
      lcd.print("PM10: "); lcd.print(pm10, 1); lcd.print("ug/m3");
      break;
    case 3: // Нет дисплея - вывод в Serial
      Serial.println("--- [PAGE 3] SDS011 PM ---");
      Serial.print("PM2.5: "); Serial.print(pm25, 1); Serial.println(" ug/m3");
      Serial.print("PM10:  "); Serial.print(pm10, 1); Serial.println(" ug/m3");
      Serial.println("--------------------------");
      break;
  }
}

// Страница 3: SHARP Sensor
void showPageSharp() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      oled.print("SHRP: "); oled.print(sharpDensity, 0); oled.println(" ug/m3");
      oled.print("IP: ");   oled.println(getCurrentIP());
      oled.update();
      break;
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("SHRP:"); lcd.print(sharpDensity, 0); lcd.print("ug/m3");
      lcd.setCursor(0, 1);
      lcd.print("IP:"); lcd.print(getCurrentIP());
      break;
    case 3: // Нет дисплея - вывод в Serial
      Serial.println("--- [PAGE 4] Sharp Dust ---");
      Serial.print("Sharp: "); Serial.print(sharpDensity, 0); Serial.println(" ug/m3");
      Serial.print("IP:    "); Serial.println(getCurrentIP());
      Serial.println("---------------------------");
      break;
  }
}

// Страница 4: SGP30 Air Quality
void showPageSGP30() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      oled.print("eCO2: "); oled.print(sgp.eCO2); oled.println(" ppm");
      oled.print("TVOC: "); oled.print(sgp.TVOC); oled.println(" ppb");
      oled.update();
      break;
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("eCO2:"); lcd.print(sgp.eCO2); lcd.print("ppm");
      lcd.setCursor(0, 1);
      lcd.print("TVOC:"); lcd.print(sgp.TVOC); lcd.print("ppb");
      break;
    case 3: // Serial
      Serial.println("--- [PAGE 5] SGP30 ---");
      Serial.print("eCO2: "); Serial.print(sgp.eCO2); Serial.println(" ppm");
      Serial.print("TVOC: "); Serial.print(sgp.TVOC); Serial.println(" ppb");
      break;
  }
}
