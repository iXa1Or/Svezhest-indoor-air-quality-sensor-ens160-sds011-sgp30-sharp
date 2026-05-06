void handleSDS011() {
  unsigned long currentMillis = millis();

  switch (sdsState) {
    case SDS_IDLE:
      // Ждем момента для начала измерения (управляется из loop по таймеру SENSOR_READ_INTERVAL)
      // Этот случай пустой, мы переходим в WAKING из loop
      break;

    case SDS_WAKING:
      // Проверяем, прошло ли 5 Время на пробуждение SDS011
      if (currentMillis - sdsStateTimer >= SDS_TIME_MEASURING) {
        Serial.println("SDS011: Reading data...");
        // Пытаемся прочитать данные
        if (sds.read(&pm25, &pm10) == 0) {
          Serial.printf("SDS011 OK - PM2.5: %.2f, PM10: %.2f\n", pm25, pm10);
        } else {
          Serial.println("SDS011 Read Error");
        }
        
        // Отправляем датчик спать
        sds.sleep();
        Serial.println("SDS011: Sleeping...");
        
        // Возвращаемся в режим ожидания
        sdsState = SDS_IDLE;
      }
      break;
      
    case SDS_READING:
       // Этот статус можно использовать если чтение занимает время, 
       // но библиотека SDS011 обычно читает быстро, поэтому сразу переходим к обработке
       sdsState = SDS_WAKING; 
       break;
  }
}

void startSDS011Measurement() {
  if (sdsState == SDS_IDLE) {
    Serial.println("SDS011: Waking up...");
    sds.wakeup();
    sdsStateTimer = millis();
    sdsState = SDS_WAKING;
  }
}

// Функция для измерения
void readSHARP() {
  Serial.println("Waking up SHARP...");
  sharpDensity = dustSensor.getDustDensity(20);  // 20 семплов на измерение
  Serial.printf("SHARP density: %d ug/m3\n", sharpDensity);
  Serial.println("Putting SHARP to sleep...");
}

void readSGP30() {
  if (aht_data_valid) {
     sgp.setHumidity(getAbsoluteHumidity(aht_temp, aht_hum));
  }

  // Само чтение газов (обновляет поля sgp.TVOC и sgp.eCO2 внутри объекта)
  if (!sgp.IAQmeasure()) {
    //Serial.println("SGP30 Error");
  }
}

void readAHT21() {
  sensors_event_t humidity_evt, temp_evt;
  aht_data_valid = aht21.getEvent(&humidity_evt, &temp_evt);
  if (aht_data_valid) {
      aht_temp = temp_evt.temperature;
      aht_hum = humidity_evt.relative_humidity;
  }
}

void readENS160() {
  if (ens160.available() && aht_data_valid) {
    ens160.set_envdata(aht_temp, aht_hum);
    ens160.measure(true);
  }
}
