//загрузка данных сохраненных в файл  configs.json
bool LoadConfig() 
{
  displayPrint("Load Config...                ");
  
  //открываем файл для чтения
  File configFile = SPIFFS.open("/configs.json", "r");
  if (!configFile) 
  {
    //если файл не найден  
    Serial.println("Failed to open config file");
    //создаем файл запихав в него данные по умолчанию
    saveConfig();
    configFile.close();
    return false;
  }
  //проверяем размер файла, будем использовать файл размером меньше 1024 байта
  size_t size = configFile.size();
  if (size > 1024) 
  {
    Serial.println("Config file size is too large");
    configFile.close();
    return false;
  }

  //загружаем файл конфигурации в глобальную переменную
  Serial.println("Read config...");
  jsonConfig = configFile.readString();
  configFile.close();
  //резервируем память для json обекта буфер может рости по мере необходимти предпочтительно для ESP8266 
  DynamicJsonBuffer jsonBuffer;
  //вызовите парсер JSON через экземпляр jsonBuffer
  //строку возьмем из глобальной переменной String jsonConfig
  JsonObject& root = jsonBuffer.parseObject(jsonConfig);

  Serial.println("=================== CONFIG START ===================");
  //теперь можно получить значения из root
  for (int i=0; i<wf_configs; i++)
  {  
    ssid[i] = root["ssidName"+String(i+1)].as<String>();
    password[i] = root["ssidPassword"+String(i+1)].as<String>();
    _ssid[i] = ssid[i].c_str();
    _password[i] = password[i].c_str();
    if (ssid[i].length() == 0) {
      continue;
    }
      
    Serial.println(_ssid[i]);
    Serial.println(_password[i]);
  }
  Serial.println("=================== CONFIG END ===================");
  return true;
}

//функция сохранения данных во Flash
bool saveConfig() 
{
  //резервируем память для json обекта буфер может рости по мере необходимти предпочтительно для ESP8266 
  DynamicJsonBuffer jsonBuffer;
  //вызовем парсер JSON через экземпляр jsonBuffer
  JsonObject& json = jsonBuffer.parseObject(jsonConfig);
  
  //заполняем поля json 
  for (int i=0; i<wf_configs; i++)
  {
    json["ssidName"+String(i+1)] = ssid[i];
    json["ssidPassword"+String(i+1)] = password[i];
  }
  
  //помещаем созданный json в глобальную переменную json.printTo(jsonConfig);
  json.printTo(jsonConfig);
  //открываем файл для записи
  File configFile = SPIFFS.open("/configs.json", "w+");
  Serial.println("OPEN FILE /configs.json W");
  if (!configFile) 
  {
    Serial.println("ERROR FILE");
    configFile.close();
    return false;
  }
  //записываем строку json в файл 
  json.printTo(configFile);
  configFile.close();
  return true;
}

// Сохранение ссылок на базы данных серверов
bool saveDbUrls() 
{
  // Резервируем память для JSON объекта
  DynamicJsonBuffer jsonBuffer;
  // Вызываем парсер JSON через экземпляр jsonBuffer
  JsonObject& json = jsonBuffer.createObject();
  
  // Заполняем поля JSON для URL серверов
  for (int i = 0; i < serverCount; i++)
  {
    json["serverURL" + String(i + 1)] = serverUrls[i];
  }
  
  
  // Открываем файл для записи
  File dburlsFile = SPIFFS.open("/dburls.json", "w+");
  if (!dburlsFile) 
  {
    Serial.println("ERROR OPENING /dburls.json FOR WRITING");
    dburlsFile.close();
    return false;
  }
  
  // Записываем JSON в файл
  json.printTo(dburlsFile);
  dburlsFile.close();
  return true;
}
// загрузка urls из памяти
bool loadDbUrls() 
{
  // Открываем файл для чтения
  File dburlsFile = SPIFFS.open("/dburls.json", "r");
  if (!dburlsFile) 
  {
    Serial.println(
      "ERROR OPENING /dburls.json FOR READING\nEnter urls for db in web-page"
     );
    dburlsFile.close();
    return false;
  }
  
  // Резервируем память для JSON объекта
  DynamicJsonBuffer jsonBuffer;
  // Вызываем парсер JSON через экземпляр jsonBuffer
  JsonObject& json = jsonBuffer.parseObject(dburlsFile);
  dburlsFile.close();
  
  if (!json.success()) 
  {
    Serial.println("ERROR PARSING /dburls.json");
    return false;
  }
  Serial.println("=================== URLs START ===================");
  // Заполняем массив URL серверов из JSON
  for (int i = 0; i < serverCount; i++)
  {
    serverUrls[i] = json["serverURL" + String(i + 1)].as<String>();
    Serial.println("Server " + String(i + 1) + ": " + serverUrls[i]);
  }
  Serial.println("=================== URLs END ===================");
  return true;
}
