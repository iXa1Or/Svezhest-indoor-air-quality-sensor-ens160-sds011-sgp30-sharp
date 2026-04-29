void readSDS011() {
  Serial.println("Waking up SDS011...");
  sds.wakeup();
  delay(5000);
  delay(2000);
  if (sds.read(&pm25, &pm10) == 0) {
    Serial.printf("PM2.5: %.2f ug/m3, PM10: %.2f\n", pm25, pm10);
  } else {
    Serial.println("SDS011 read error, keeping previous values");
  }
  Serial.println("Putting SDS011 to sleep...");
  sds.sleep();
}

// Функция для измерения
void readSHARP() {
  Serial.println("Waking up SHARP...");
  sharpDensity = dustSensor.getDustDensity(20);  // 20 семплов на измерение
  Serial.printf("SHARP density: %d ug/m3\n", sharpDensity);
  Serial.println("Putting SHARP to sleep...");
}
