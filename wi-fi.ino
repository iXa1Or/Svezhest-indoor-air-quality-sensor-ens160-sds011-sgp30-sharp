//(Пере)инициализировать WiFi
void ReinitWiFi(bool force) {
  // Если это не первая инициализация (n == 1) и Wi-Fi уже есть → просто выходим
  if (!force && WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi OK");
    return;
  }

  Serial.println("\nSearch Wi-Fi AP:");
  WiFi.mode(WIFI_STA);

  switch (typeDevice) {
    case 0: // OLED
      oled.init();
      oled.clear();
      oled.home();
      oled.print("      Hydra Lite   ");
      oled.println(whoami);
      oled.println("Connecting...");
      break;
    case 1:
    case 2: // LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Connecting...");
      lcd.setCursor(0, 1);
      break;
    default:
      Serial.println("Connecting...");
      break;
  }

  // ===== Подключение с таймаутом =====
  unsigned long start_timer = millis();
  const uint32_t timeout = 10000; // 10 секунд

  wl_status_t status_wifi = wifiMulti.run();
  
  while (status_wifi != WL_CONNECTED && millis() - start_timer < timeout) {
    delay(250);
    Serial.print("*");
    switch (typeDevice) {
        case 0: // OLED
          oled.print(F("*"));
          break;
        case 1: 
        case 2: // LCD 
          lcd.leftToRight();
          lcd.print("*");
          break;
    }

    yield(); // не даём watchdog сработать

    status_wifi = WiFi.status();
  }

  // ===== Успешное подключение =====
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected!");
    // myIP=WiFi.localIP();
    mySSID = WiFi.SSID();
    myAP = "STA";

    displayPrint("Connected!", true);

  } else {
    // ===== fallback: режим точки доступа =====
    Serial.println("\nFailed → AP mode");

    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssidAP);

   // if(WiFi.softAP(ssidAP)) {
   //   myIP=WiFi.softAPIP();
   // }
   // else {
   //   myIP=IPAddress(0,0,0,0);
   // }
    mySSID = ssidAP;
    myAP = "AP";
  }

  // Перезапускаем сервер
  SERVERaREST.begin();
  // Сканирование сетей (происходит уже после попытки подключения)
  scan();
  wifiDisplayTimer = millis();
  displayShowType = 1;
  lcd_v();
}

// Для получения текущего IP в зависимости от режима работы
IPAddress getCurrentIP() {
    // Проверяем текущий режим работы WiFi
    if (myAP == "STA") {
        // Если устройство работает в режиме STA, возвращаем IP из WiFi.localIP()
        return WiFi.localIP();
    } else if (myAP == "AP") {
        // Если устройство работает в режиме AP, возвращаем IP из WiFi.softAPIP()
        return WiFi.softAPIP();
    } else {
        // Если режим не определен, возвращаем пустой IP-адрес (0.0.0.0)
        return IPAddress(0, 0, 0, 0);
    }
}

//вывод на lcd-экран и в монитор порта название точки доступа, к которой удалось подключиться и ip-адреса
void lcd_v()  //1 стр. (часть информации)
{
  Serial.println();
  Serial.print("WiFi SSID: ");
  Serial.println(mySSID);
  Serial.print("WiFi IP: ");
  Serial.println(getCurrentIP());
  Serial.print("Mode: ");
  Serial.println(myAP);

  switch (typeDevice) {
    case 0: // OLED
    {
      oled.init();
      oled.clear();
      oled.home();
      oled.print("      Hydra Lite   ");  oled.println(whoami);
      oled.print("SSID: "); oled.println(mySSID);
      oled.print("IP: ");   oled.println(getCurrentIP());
      oled.print("Mode: "); oled.print(myAP);
      break;
    }
    case 1: 
    case 2: // LCD 
    {
      lcd.clear();
      lcd.setCursor(0,0); lcd.print("Hydra-L1");
      lcd.setCursor(10,0); lcd.print("#");
      lcd.setCursor(11,0); lcd.print(whoami);
      lcd.setCursor(0,1); lcd.print("RSSI:");
      lcd.setCursor(6,1); lcd.print((int)(WiFi.RSSI()));
      lcd.setCursor(10,1); lcd.print("dBm");
      break;
    }
    default:
    {
      Serial.println("Display definition error (wifi lcd_v)");
      break;
    }
  }
}

void lcd_v2()  //2 стр. (часть информации)
{
  switch (typeDevice) {
    case 0: // OLED
    {
      break;
    }
    case 1: 
    case 2: // LCD 
    {
      lcd.clear();
      lcd.setCursor(0,0); lcd.print("Mode:");
      lcd.setCursor(6,0); lcd.print(myAP);
      lcd.setCursor(0,1); lcd.print(getCurrentIP());
      break;
    }
    default:
    {
      Serial.println("Display definition error (wifi lcd_v2)");
      break;
    }
  }
}

void lcd_v3() //3 стр. (часть информации)
{
  switch (typeDevice) {
    case 0: // OLED
    {
      oled.clear();
      oled64.init();
      oled64.drawBitmap(0, 0, img_bitmap, 128, 64, BITMAP_NORMAL, BUF_ADD);
      break;
    }
    case 1: 
    case 2: // LCD 
    {
      lcd.clear();
      lcd.setCursor(0,0); lcd.print("SSID:");
      lcd.setCursor(0,1); lcd.print(mySSID);
      break;
    }
    default:
    {
      Serial.println("Display definition error (wifi lcd_v3)");
      break;
    }
  }
}
