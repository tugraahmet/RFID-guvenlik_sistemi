#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

const byte hareketsensoru = 2;
const byte acmaButonu    = 4;
const byte kapamaButonu  = 5;
const byte aydinlatmaledi = 6;
const byte led           = 7;
const byte buzzer        = 8;
const byte ldr           = A0;
const byte pot           = A1;
const byte servopin      = A2;
const byte rst           = 9;
const byte ss            = 10;
const byte DHTPIN        = 3;

#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
MFRC522 rfid(ss, rst);
Servo servo;

byte yetkiliKart[] = {0x93, 0x58, 0xB5, 0x12};
byte derece[8] = {0b00110,0b01001,0b01001,0b00110,0,0,0,0};
bool sistemAktif      = false;
bool hareketAlgilandi = false;
float sonSicaklik = 0.0, sonNem = 0.0;
unsigned long sonDHTOkuma = 0;

void lcdYaz(const char* s1, const char* s2, int bekle = 0) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(s1);
  lcd.setCursor(0, 1); lcd.print(s2);
  if (bekle) delay(bekle);
}

void buzzerBip(int adet, int sure = 150) {
  for (int i = 0; i < adet; i++) {
    digitalWrite(led, HIGH); 
    digitalWrite(buzzer, HIGH); 
    delay(sure);
    digitalWrite(led, LOW);  
    digitalWrite(buzzer, LOW);  
    delay(sure);
  }
}

void dhtGuncelle() {
  if (millis() - sonDHTOkuma < 2000) return;
  sonDHTOkuma = millis();
  float n = dht.readHumidity(), s = dht.readTemperature();
  if (!isnan(n) && !isnan(s)) { sonNem = n; sonSicaklik = s; }
}

void dhtEkran() {
  dhtGuncelle();
  if (sonSicaklik == 0.0 && sonNem == 0.0) return;
  lcd.setCursor(0, 0); lcd.print("Sicaklik:"); 
  lcd.print(sonSicaklik, 1); lcd.write(byte(0)); 
  lcd.print("C ");
  lcd.setCursor(0, 1); lcd.print("Nem:     %"); 
  lcd.print(sonNem, 1); lcd.print("  ");
}

bool kartUyuyor() {
  for (byte i = 0; i < rfid.uid.size; i++)
    if (rfid.uid.uidByte[i] != yetkiliKart[i]) return false;
  return true;
}

void kapiIslem(bool yetki) {
  if (yetki) {
    lcdYaz(">>ERISIM VAR", "KAPI ACILIYOR...");
    servo.write(90);
    buzzerBip(2);
    delay(2500);
    servo.write(0);
    lcdYaz(">> Kapi Kapandi", "Sistem Bekliyor ");
    hareketAlgilandi = false;
  } else {
    lcdYaz(">>ERISIM YOK", "!!YETKISIZ!!");
    buzzerBip(1, 1000);
    delay(1000);
    lcdYaz("HAREKET VAR", "KARTI OKUTUN... ");
  }
}
void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();
  dht.begin();
  servo.attach(servopin);
  servo.write(0);
  pinMode(hareketsensoru,INPUT);
  pinMode(acmaButonu,INPUT_PULLUP);
  pinMode(kapamaButonu,INPUT_PULLUP);
  pinMode(aydinlatmaledi,OUTPUT);
  pinMode(led,OUTPUT);
  pinMode(buzzer,OUTPUT);
  lcd.begin();
  lcd.backlight();
  lcd.createChar(0, derece);
  lcdYaz("  GUVENLIK SIS. ", "  HAZIRLANIYOR", 2000);
}
void loop() {
  if (digitalRead(acmaButonu) == LOW && !sistemAktif) {
    sistemAktif = true;
    lcdYaz("SISTEM AKTIF", "KORUMA BASLIYOR", 1500);
  }
  if (digitalRead(kapamaButonu) == LOW && sistemAktif) {
    sistemAktif = false;
    analogWrite(aydinlatmaledi, 0);
    lcdYaz("SISTEM DEVREDISI  ", "BEKLEME MODU ", 1500);
  }
  if (!sistemAktif) { dhtEkran(); return; }
  bool hareket = digitalRead(hareketsensoru);
  int  parlak  = map(analogRead(pot), 0, 1023, 0, 255);
  analogWrite(aydinlatmaledi, (hareket && analogRead(ldr) > 300) ? parlak : 0);
  if (hareket) {
    if (!hareketAlgilandi) {
      hareketAlgilandi = true;
      lcdYaz(">>HAREKET VAR  ", "KART OKUTUN... ");
    }
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      kapiIslem(kartUyuyor());
      rfid.PICC_HaltA();
    }
  } else {
    if (hareketAlgilandi) {
      hareketAlgilandi = false;
      lcd.clear();
    }
    dhtEkran();
  }
}
