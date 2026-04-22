//сканирование точек досутпа
void scan() {
  Serial.println("Scan start ...");

  WiFi.scanDelete();                 // очистка старого скана
  WiFi.scanNetworks(true);           // асинхронный запуск

  unsigned long start_timer = millis();
  int result;
  
  // ждём завершения (с таймаутом)
  while ((result = WiFi.scanComplete()) == WIFI_SCAN_RUNNING) {
      delay(100);
      if (millis() - start_timer > 5000) {
          Serial.println("Scan timeout");
          return;
      }
  }
  
  if (result <= 0) {
      Serial.println("No networks found");
      return;
  }

  Serial.printf("%d network(s) found\n", result);


  String *ssid_r = new String[result];
  int *rssi_r = new int[result];

  for (int i = 0; i < result; i++) {
      ssid_r[i]=WiFi.SSID(i);
      rssi_r[i]=WiFi.RSSI(i);
//        Serial.println();
//        Serial.print(WiFi.SSID(i));
//        Serial.print("    ");
//        Serial.print(WiFi.RSSI(i));
//        Serial.print("   dBm");
  }
  
  sort_2(rssi_r, ssid_r, result);

  Serial.println("\nSORT:");
  int t = min(result, wf);
  for (int i = 0; i < t; ++i)
  {
    ssid_scan[i]=ssid_r[i];
    rssi[i]=rssi_r[i];
    Serial.print(ssid_scan[i]);
    Serial.print("  ");
    Serial.print(rssi[i]);
    Serial.println("   dBm");
  }
  Serial.println();
  delete [] rssi_r; // очистка памяти
  delete [] ssid_r;
}

void printScan() {
    int n = WiFi.scanComplete();

    if (n <= 0) {
        Serial.println("No scan data");
        return;
    }

    Serial.printf("%d networks found\n", n);

    int t = min(n, wf);

    for (int i = 0; i < t; ++i) {
        Serial.println(
            WiFi.SSID(i) + "  " + String(WiFi.RSSI(i)) + " dBm"
        );
    }
}
