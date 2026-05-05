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
    delay(400); // чтобы успеть прочитать
}


/* ========================================== DISPLAY PAGES ========================================== */
// Страница 0: Температура и Влажность (AHT21)
void showPageAHT21() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      
      if (aht_data_valid) {
        oled.print("Temp: "); oled.print(aht_temp, 1); oled.println(" C");
        oled.print("Hum:  "); oled.print(aht_hum, 1); oled.println(" %");
      } else {
        oled.println("AHT21 Error");
      }
      oled.update();
      break;
      
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      if (aht_data_valid) {
        lcd.print("T:"); lcd.print(aht_temp, 1); lcd.print("C ");
        lcd.print("H:"); lcd.print(aht_hum, 1); lcd.print("%");
      } else {
        lcd.print("AHT21 Err");
      }
      lcd.setCursor(0, 1);
      lcd.print(ssidAP);
      break;
      
    case 3: // Нет дисплея
      break;
  }
  
  // Вывод в Serial
  Serial.println("--- [PAGE 1] Temp & Hum (AHT21) ---");
  if (aht_data_valid) {
    Serial.print("Temp: "); Serial.print(aht_temp, 1); Serial.println(" C");
    Serial.print("Hum:  "); Serial.print(aht_hum, 1); Serial.println(" %");
  } else {
    Serial.println("AHT21 Data Invalid");
  }
  Serial.print("Whoami: "); Serial.println(whoami);
  Serial.println("---------------------------");
}

// Страница 1: SDS011 (PM2.5 / PM10)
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
    case 3: // Нет дисплея
      break;
  }
  // Вывод в Serial
  Serial.println("--- [PAGE 2] SDS011 PM ---");
  Serial.print("PM2.5: "); Serial.print(pm25, 1); Serial.println(" ug/m3");
  Serial.print("PM10:  "); Serial.print(pm10, 1); Serial.println(" ug/m3");
  Serial.println("--------------------------");
}

// Страница 2: SHARP Sensor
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
    case 3: // Нет дисплея
      break;
  }
  // Вывод в Serial
  Serial.println("--- [PAGE 3] Sharp Dust ---");
  Serial.print("Sharp: "); Serial.print(sharpDensity, 0); Serial.println(" ug/m3");
  Serial.print("IP:    "); Serial.println(getCurrentIP());
  Serial.println("---------------------------");
}

// Страница 3: SGP30 Air Quality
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
    case 3: // Нет дисплея
      break;
  }
  // Вывод в Serial
  Serial.println("--- [PAGE 4] SGP30 ---");
  Serial.print("eCO2: "); Serial.print(sgp.eCO2); Serial.println(" ppm");
  Serial.print("TVOC: "); Serial.print(sgp.TVOC); Serial.println(" ppb");
  Serial.println("----------------------");
}

// Страница 4: ENS160 Air Quality
void showPageENS160() {
  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.printf("   %s   ", ssidAP); 
      
      oled.print("AQI: "); oled.print(ens160.getAQI()); oled.println("/5");
      oled.print("TVOC: "); oled.print(ens160.getTVOC()); oled.println(" ppb");
      oled.print("eCO2: "); oled.print(ens160.geteCO2()); oled.println(" ppm");
      oled.update();
      break;
      
    case 1: case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("AQI:"); lcd.print(ens160.getAQI()); 
      lcd.print(" TVOC:"); lcd.print(ens160.getTVOC()); 
      
      lcd.setCursor(0, 1);
      lcd.print("eCO2:"); lcd.print(ens160.geteCO2()); lcd.print("ppm");
      break;
      
    case 3: // Нет дисплея
      break;
  }
  // Вывод в Serial
  Serial.println("--- [PAGE 5] ENS160 ---");
  Serial.print("AQI: "); Serial.print(ens160.getAQI());
  Serial.print(" TVOC: "); Serial.print(ens160.getTVOC());
  Serial.print(" eCO2: "); Serial.print(ens160.geteCO2());
  Serial.println();
  Serial.println("-----------------------");
}
