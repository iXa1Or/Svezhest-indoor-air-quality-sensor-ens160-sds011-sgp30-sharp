// Вывод сообщения на дисплей (строка)
void displayPrint(const String& text, bool clear) {
    switch (typeDevice) {
        case 0: // OLED
            if (clear) { oled.clear(); oled.home(); }
            else oled.setCursor(0, 3);
            oled.print(text);
            oled.update();
            break;
        case 1:
        case 2: // LCD
            if (clear) { lcd.clear(); lcd.setCursor(0, 0); }
            else lcd.setCursor(0, 1);
            lcd.print(text);
            break;
        case 3:
            // Нет дисплея - только в Serial
            Serial.println("[DISPLAY] " + text);
            break;
    }
}
