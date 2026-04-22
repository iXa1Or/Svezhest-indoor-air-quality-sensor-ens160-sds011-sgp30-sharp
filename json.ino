//пакет json для передачи всей нужной информации в базу данных
void sendJsonToDB()
{

  int resulthttp;
  String json;

  json  =  "{\"system\":{ ";
  //json += "\"Akey\":\"PBarK3_2\", ";
  //json += "\"Serial\":\"02\", ";
  json += "\"Akey\":\"" + String(Akey) + "\",";
  json += "\"Serial\":\"" + String(whoami) + "\", ";
  json += "\"Version\":\"2026-04-21 (EXP)\", ";
  json += "\"RSSI\":\"" + String(WiFi.RSSI()) + "\",";
  json += "\"MAC\":\"" + String(WiFi.macAddress()) + "\",";
  IPAddress myIP(getCurrentIP());
  json += "\"IP\":\""; json += (String)myIP[0] + String(".") + (String)myIP[1] + String(".") + (String)myIP[2] + String(".") + (String)myIP[3]; json += "\"},";

  //  json += "\"weather\":{ ";
  json += "\"BME280\":{ ";
  json += "\"temp\":" + String(temp) + ",";
  json += "\"humidity\":" + String(hum) + ",";
  json += "\"pressure\":" + String(pressure) + "} }";

  Serial.print("Send json: " + json);

  // Отправляем данные на все необходимые сервера
  for (int i = 0; i < serverCount; i++) {
    String apiGetData = serverUrls[i];
    http.begin(wifiClient, apiGetData);
    http.addHeader("Content-Type", "application/json");
    int resulthttp = http.POST(json);
    Serial.print("\nServer: ");
    Serial.print(apiGetData);
    Serial.print(" - Result: ");
    Serial.println(resulthttp);
    http.end();
  }
}

void handle_cJSON() 
{
  String json_2;
  json_2 = "{";  // Формируем строку для отправки в браузер json формат 
  
  // Добавляем серийный номер прибора
  json_2 += "\"ssidAP\":\"" + ssidAP + "\",";
  // json_2 += String(ESP.getChipId(), HEX); // Уникальный ID чипа ESP
  
  // Добавляем данные о Wi-Fi сетях
  json_2 += "\"ssidName"+String(1)+"\":\"";
  json_2 += ssid_scan[0];
  json_2 += "\",\"signalStrength"+String(1)+"\":\"";
  json_2 += rssi[0];
  json_2 += " dBm";
  
  for (int i=1;i<wf;i++)
  {
    json_2 += "\",\"ssidName"+String(i+1)+"\":\"";
    json_2 += ssid_scan[i];
    json_2 += "\",\"signalStrength"+String(i+1)+"\":\"";
    json_2 += rssi[i];
    json_2 += " dBm";
  }
  
  json_2 +="\",\"count_wf\":\"";
  json_2 += count_wifi;
  json_2 += "\"}";
  
  HTTP.send(200, "text/json", json_2);
}

void handle2_cJSON()
{
  File READconfigFile = SPIFFS.open("/configs.json", "r");
  DynamicJsonBuffer jsonBuffer;
  JsonObject& NEWroot = jsonBuffer.parseObject(READconfigFile);
  String json_3;
  json_3 = "{";  // Формировать строку для отправки в браузер json формат
  json_3 += "\"savessidName" + String(1) + "\":\"";
  json_3 += NEWroot["ssidName" + String(1)].as<String>();
  json_3 += "\",\"savessidPassword" + String(1) + "\":\"";
  json_3 += NEWroot["ssidPassword" + String(1)].as<String>();
  for (int i = 1; i < wf; i++)
  {
    json_3 += "\",\"savessidName" + String(i + 1) + "\":\"";
    json_3 += NEWroot["ssidName" + String(i + 1)].as<String>();
    json_3 += "\",\"savessidPassword" + String(i + 1) + "\":\"";
    json_3 += NEWroot["ssidPassword" + String(i + 1)].as<String>();
  }
  json_3 += "\"}";
  HTTP.send(200, "text/json", json_3);
}

// отправка на web-страницу ссылок на базы данныъ
void handle_get_urls() {
  // Формируем JSON-ответ с URL-ами
  String jsonResponse = "{";
  for (int i = 0; i < 3; i++) {
    jsonResponse += "\"serverURL" + String(i + 1) + "\":\"" + serverUrls[i] + "\"";
    if (i < 2) {
      jsonResponse += ",";
    }
  }
  jsonResponse += "}";

  HTTP.send(200, "application/json", jsonResponse); // Отправляем JSON-ответ
  //  Serial.println("Urls of db was send");
}
