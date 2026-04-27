void readSDS011() {
  Serial.println("Waking up SDS011...");
  sds.wakeup();
  delay(5000);
  float p25, p10;
  sds.read(&p25, &p10);
  delay(2000);
  if (sds.read(&p25, &p10) == 0) {
    pm25 = p25;
    pm10 = p10;
    Serial.print("PM2.5: "); Serial.print(pm25); Serial.print(" ug/m3, PM10: "); Serial.println(pm10);
  } else {
    Serial.println("SDS011 read error, keeping previous values");
  }
  Serial.println("Putting SDS011 to sleep...");
  sds.sleep();
}
