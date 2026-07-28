#define POMP_PIN 6
#define FLOW_PIN 2


#include <avr/delay.h>
#define ITEMS 6
const float flow_koef = 0.5;

#define pinA 4
#define pinB 5
#define pinButton 3

#define MAX_WEIGHT 5000

#include <EEPROM.h>

#include <EncButton.h>
EncButton<EB_TICK, pinA, pinB, pinButton> enc;

#include <SPI.h>
#include <MFRC522.h>
#define RST_PIN         9        // Пин rfid модуля RST
#define SS_PIN          10       // Пин rfid модуля SS
MFRC522 rfid(SS_PIN, RST_PIN);   // Объект rfid модуля
MFRC522::MIFARE_Key key;         // Объект ключа
MFRC522::StatusCode status;      // Объект статуса

#define MAX_N 10

byte goodKey[6][MAX_N];

byte max_n = 0;
byte max_N_true = 0;

int myInput[4];

#include "HX711.h"


#define DT  7                                                // Указываем номер вывода, к которому подключен вывод DT  датчика
#define SCK 8                                                // Указываем номер вывода, к которому подключен вывод SCK датчика

HX711 scale;                                                  // создаём объект scale

float calibration_factor = 28.12;                            // вводим калибровочный коэффициент
float units;                                                  // задаём переменную для измерений в граммах
float ounces;                                                 // задаём переменную для измерений в унциях

#include <GyverOLED.h>
GyverOLED<SSD1306_128x64, OLED_NO_BUFFER> oled;

long flow_count = 0;

unsigned long timer_1;

int mydata[ITEMS] = {0, 0, 0, 0, 0, 0};
int lastdata[ITEMS] = {0, 0, 0, 0, 0, 0};
byte lastPointer, pointer;

void setup() {
  // put your setup code here, to run once:

  max_n = EEPROM.read(0);

  byte raw[4];
  for (byte i = 0; i < 4; i++) raw[i] = EEPROM.read(1 + i);
  float &num = (float&)raw;
  calibration_factor = num;
/*
  //int out = 0;
  byte part1 = 0, part2 = 0, part3 = 0, part4 = 0;

  part1 = EEPROM.read(1);
  part2 = EEPROM.read(2);
  part3 = EEPROM.read(3);
  part4 = EEPROM.read(4);


  float calibration_factor_n = (part1 << 32) | (part2 << 16) | (part3 << 8) | part4;
  calibration_factor = calibration_factor_n * 0.01;
  // calibration_factor = calibration_factor+(calibration_factor_n%100);

  part1 = EEPROM.read(3);
  part2 = EEPROM.read(4);

  int flow_koef_n = (part1 << 8) | part2;
  flow_koef = flow_koef_n * 0.0001;
*/




  SPI.begin();
  rfid.PCD_Init();                 // Инициализация модуля
  rfid.PCD_SetAntennaGain(rfid.RxGain_max);  // Установка усиления антенны
  rfid.PCD_AntennaOff();           // Перезагружаем антенну
  rfid.PCD_AntennaOn();

  for (byte i = 0; i < 6; i++) {   // Наполняем ключ
    key.keyByte[i] = 0xFF;         // Ключ по умолчанию 0xFFFFFFFFFFFF
  }
  /*
    for (byte i = 0; i < 4; i++) {   // Наполняем ключ
    myInput[i] = 0;       // Ключ по умолчанию 0xFFFFFFFFFFFF
    }
  */
  pinMode(pinA, INPUT);                 // Пины в режим приема INPUT
  pinMode(pinB, INPUT);                 // Пины в режим приема INPUT
  pinMode(pinButton, INPUT);            // Пины в режим приема INPUT
  //pinMode(BuzzPin, OUTPUT);

  digitalWrite(pinA, HIGH);             //  подтянуть резистор
  digitalWrite(pinB, HIGH);             //  подтянуть резистор
  digitalWrite(pinButton, HIGH);

  Serial.begin(9600);
  Serial.print("Start");

  scale.begin(DT, SCK);                                       // инициируем работу с датчиком
  scale.set_scale();                                          // выполняем измерение значения без калибровочного коэффициента
  scale.tare();                                               // сбрасываем значения веса на датчике в 0
  scale.set_scale(calibration_factor);

  pinMode(POMP_PIN, OUTPUT);

  attachInterrupt(0, funCountInt, RISING);

  oled.init();  // инициализация
  oled.clear();   // очистить дисплей (или буфер)
  oled.update();  // обновить. Только для режима с буфером! OLED_BUFFER
  oled.home();
  oled.setScale(2);
  oled.setCursor(10, 0);
  oled.print("Made by");
  oled.setCursor(10, 2);
  oled.print("Ivan");
  oled.setCursor(10, 4);
  oled.print("with love");

  _delay_ms(5000);

  /*
    while(flow_count <= 24){
        digitalWrite(POMP_PIN, HIGH);
    }
    digitalWrite(POMP_PIN, LOW);
  */
  testPumping();
  printMenu( );
  /*
    do{
    digitalWrite(POMP_PIN, HIGH);
    }while(flow_count*flow_koef < 300);
    digitalWrite(POMP_PIN, LOW);
  */
}

void loop() {
  printMenu();
  startMenu();
  if (pointer == 0) {
    autoSet();
  }
  if (pointer == 1) {
    manual();
  }
  if (pointer == 2) {
    Cleaning();
  }
  if (pointer == 3) {
    newMark();
  }
  if (pointer == 4) {
    kalibrVesov();
  }

}


void funCountInt() {
  flow_count++;
}


void testPumping() {
  unsigned long timer_p = 0;
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("Click to start the");
  oled.setCursor(0, 1);
  oled.print("first water pumping.");
  oled.setCursor(0, 2);
  oled.print("A small amount");
  oled.setCursor(0, 3);
  oled.print("of water may spill");

  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to skip");


  bool deistvee_0 = 0;
  while (!deistvee_0) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_0 = !deistvee_0;
    if (buff == 12)return 0;
  }

  oled.clear();
  oled.setScale(1);
  oled.setCursor(1, 2);
  oled.print("Water pumping");
  oled.setCursor(80, 2);
  byte pt = 0;
  flow_count = 0;
  timer_p = millis();
  while (flow_count < 29) {
    if (millis() - timer_p > 1000) {
      if (pt < 3) {
        oled.print(".");
        pt++;
      }
      else if (pt == 3) {
        oled.setCursor(80, 2);
        oled.print("    ");
        oled.setCursor(80, 2);
        pt = 0;
      }
      timer_p = millis();
    }

    digitalWrite(POMP_PIN, HIGH);
  }
  digitalWrite(POMP_PIN, LOW);

}



void nfcRead() {

}


void printMenu() {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print   (F("  Auto    "));   // Не забываем про '\n' - символ переноса строки
  oled.setCursor(0, 1);
  oled.print   (F("  Manual  "));
  oled.setCursor(0, 2);
  oled.print   (F("  Cleaning"));
  oled.setCursor(0, 3);
  oled.print   (F("  New tag"));
  oled.setCursor(0, 4);
  oled.print   (F("  Weight coeff"));
  

  //oled.print   (F("  3 скор  :"), 0, HIGH_STROK * 6);
}

int encoder_tick() {
  // опрос происходит здесь

  // =============== ЭНКОДЕР ===============
  // обычный поворот
  if (enc.turn()) {
    //Serial.println("turn");

    // можно опросить ещё:
    //Serial.println(enc.counter);  // вывести счётчик
    //Serial.println(enc.fast());   // проверить быстрый поворот
    if (enc.dir() == 1 && enc.fast())return 2;
    if (enc.dir() == -1 && enc.fast())return -2;
    if (enc.dir() == 1)return 1;
    if (enc.dir() == -1)return -1; // направление поворота

  }

  // "нажатый поворот"


  //if (enc.left()) Serial.println("left");     // поворот налево
  // if (enc.right()) Serial.println("right");   // поворот направо
  if (enc.leftH()) return -3;   // нажатый поворот налево
  if (enc.rightH()) return 3; // нажатый поворот направо

  // =============== КНОПКА ===============
  //if (enc.press())
  if (enc.click()) {

    return 10;
  }
  //if (enc.release()) Serial.println("release");

  // if (enc.held()) Serial.println("held");     // однократно вернёт true при удержании
  //if (enc.hold()) Serial.println("hold");   // будет постоянно возвращать true после удержания
  // if (enc.step()) Serial.println("step");     // импульсное удержание

  // проверка на количество кликов
  // if (enc.hasClicks(1)) Serial.println("action 1 clicks");
  if (enc.held()) {

    return 12;
  }
  // if (enc.hasClicks(3)) Serial.println("action 3 clicks");
  // if (enc.hasClicks(5)) Serial.println("action 5 clicks");

  // вывести количество кликов
  // if (enc.hasClicks()) {
  // Serial.print("has clicks ");
  // Serial.println(enc.clicks);
  // }
  return 0;
}

void startMenu() {
  bool deistvee = 0;
  while (!deistvee) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 1 && pointer < 6)pointer++;
    if (buff == -1 && pointer > 0)pointer--;
    if (buff == 10)deistvee = !deistvee;
    printPointer(pointer);
  }


}


void printPointer(uint8_t pointer) {
  if (pointer != lastPointer) {                      // Если флаг установлен
    oled.setCursor(0, lastPointer);    // Указываем на параметр
    oled.print(" ");
    oled.setCursor(0, pointer);
    oled.print(">");
    lastPointer = pointer;
  }

}
/*
void kalibrFlow() {
  unsigned long timer_n = 0;
  unsigned long timer_p = 0;
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("Prepare more than ");
  oled.setCursor(0, 1);
  oled.print("500 ml of water ");
  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to return");


  bool deistvee_0 = 0;
  while (!deistvee_0) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_0 = !deistvee_0;
    if (buff == 12)return 0;
  }

  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("You need to measure");
  oled.setCursor(0, 1);
  oled.print("the amount of water");
  oled.setCursor(0, 2);
  oled.print("that will be poured");
  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to return");

  bool deistvee_1 = 0;
  while (!deistvee_1) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_1 = !deistvee_1;
    if (buff == 12)return 0;
  }


  flow_count = 0;

  oled.clear();
  oled.setScale(1);
  oled.setCursor(1, 2);
  oled.print("Water pumping");
  oled.setCursor(80, 2);
  byte pt = 0;
  timer_n = millis();
  timer_p = millis();
  while (millis() - timer_n < 50000) {
    if (millis() - timer_p > 1000) {
      if (pt < 3) {
        oled.print(".");
        pt++;
      }
      else if (pt == 3) {
        oled.setCursor(80, 2);
        oled.print("    ");
        oled.setCursor(80, 2);
        pt = 0;
      }
      timer_p = millis();
    }

    digitalWrite(POMP_PIN, HIGH);
  }
  digitalWrite(POMP_PIN, LOW);


  int newRef = 500;
  int lastRef = 0;
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print(F("Set the amount"));
  oled.setCursor(0, 1);
  oled.print(F("of water"));
  oled.setScale(2);
  oled.setCursor(60, 3);
  oled.print("ml");

  oled.setCursor(10, 3);
  oled.print(newRef);

  bool deistvee = 0;
  while (!deistvee) {
    enc.tick();
    int buff = encoder_tick();
    if (MAX_WEIGHT > newRef)if (buff == 1)newRef++;
    if (MAX_WEIGHT > newRef + 10)if (buff == 2)newRef += 10;
    if (MAX_WEIGHT > newRef + 100)if (buff == 3)newRef += 100;

    if (1 < newRef)if (buff == -1)newRef--;
    if (1 < newRef - 10)if (buff == -2)newRef -= 10;
    if (1 < newRef - 100)if (buff == -3)newRef -= 100;

    //if(buff == 12)return 0;

    if (newRef != lastRef) {
      oled.setCursor(10, 3);
      if (newRef > 99 &&  newRef < 1000  ) {
        oled.print(" ");
        oled.print(newRef);
      } else if (newRef > 9 &&  newRef < 100 ) {
        oled.print("  ");
        oled.print(newRef);
      }
      else if (newRef < 10) {
        oled.print("   ");
        oled.print(newRef);
      }
      else {
        oled.print(newRef);
      }
      lastRef = newRef;
    }
    if (buff == 10)deistvee = !deistvee;
  }

  flow_koef = (newRef * 1.0) / (flow_count * 1.0);
  // делим сумму на количество измерений
  int val = flow_koef * 10000;
  byte part1 = 0, part2 = 0;
  part1 = val >> 8;
  part2 = val;
  EEPROM.update(3, part1);
  EEPROM.update(4, part2);

  oled.clear();
  oled.setScale(1);
  oled.setCursor(30, 2);
  oled.print("Сalibration");
  oled.setCursor(34, 3);
  oled.print("completed");
  oled.setCursor(28, 4);
  oled.print(flow_koef);
  _delay_ms(8000);

}
*/

void kalibrVesov() {
  int newRef = 100;
  int lastRef = 0;
  oled.clear();
  oled.setCursor(0, 0);
  oled.print(F("Set reference weight"));
  oled.setScale(2);
  oled.setCursor(60, 3);
  oled.print("g");

  oled.setCursor(10, 3);
  oled.print(newRef);

  bool deistvee = 0;
  while (!deistvee) {
    enc.tick();
    int buff = encoder_tick();
    if (MAX_WEIGHT > newRef)if (buff == 1)newRef++;
    if (MAX_WEIGHT > newRef + 10)if (buff == 2)newRef += 10;
    if (MAX_WEIGHT > newRef + 100)if (buff == 3)newRef += 100;

    if (1 < newRef)if (buff == -1)newRef--;
    if (1 < newRef - 10)if (buff == -2)newRef -= 10;
    if (1 < newRef - 100)if (buff == -3)newRef -= 100;

    //if(buff == 12)return 0;

    if (newRef != lastRef) {
      oled.setCursor(10, 3);
      if (newRef > 99 &&  newRef < 1000  ) {
        oled.print(" ");
        oled.print(newRef);
      } else if (newRef > 9 &&  newRef < 100 ) {
        oled.print("  ");
        oled.print(newRef);
      }
      else if (newRef < 10) {
        oled.print("   ");
        oled.print(newRef);
      }
      else {
        oled.print(newRef);
      }
      lastRef = newRef;
    }
    if (buff == 10)deistvee = !deistvee;
    printPointer(pointer);
  }

  scale.power_down();
  _delay_ms(500);
  scale.power_up();
  scale.begin(DT, SCK);                                       // инициируем работу с датчиком
  scale.set_scale();                                          // выполняем измерение значения без калибровочного коэффициента
  scale.tare();

  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("You need to set");
  oled.setCursor(0, 1);
  oled.print("the reference ");
  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to return");


  bool deistvee_1 = 0;
  while (!deistvee_1) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_1 = !deistvee_1;
    if (buff == 12)return 0;
  }

  float     calibration_factor_n = 0;
  float     weight_of_standard = newRef;                                                     // указываем эталонный вес
  float     conversion_rate    = 0.035274;                                                  // указываем коэффициент для перевода из унций в граммы
  const int z                  = 10;                                                        // указываем количество измерений, по которым будет найдено среднее значение
  float     calibration_value[z];                                                           // создаём массив для хранения считанных значений

  for (int i = 0; i < z; i++) {                                                           // запускаем цикл, в котором
    calibration_value[i] = scale.get_units(1) / (newRef / conversion_rate);   // считываем значение с тензодатчика и переводим его в граммы
    calibration_factor_n += calibration_value[i];                                           // суммируем все значения
  }
  calibration_factor = calibration_factor_n / z;
  // scale.set_scale(calibration_factor);


  //если сохраняемое отличается
    float num = calibration_factor;
    
    byte raw[4];
    (float&)raw = num;
    for (byte i = 0; i < 4; i++) EEPROM.update(1 + i, raw[i]);

  
  // делим сумму на количество измерений
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("Please remove the");
  oled.setCursor(0, 1);
  oled.print("weight");
  oled.setCursor(0, 3);
  oled.print("Ref = ");
  oled.setCursor(40, 3);
  oled.print(newRef);
  oled.setCursor(0, 4);
  oled.print("Coeff =");
  oled.setCursor(50, 4);
  oled.print(num);
  _delay_ms(8000);
  scale.power_down();
  _delay_ms(200);
  scale.power_up();
  _delay_ms(200);
  scale.begin(DT, SCK);                                       // инициируем работу с датчиком                                         // выполняем измерение значения без калибровочного коэффициента
  scale.tare();
  scale.set_scale(calibration_factor);

}

void Cleaning() {
  unsigned long timer_n = 0;
  unsigned long timer_p = 0;
  oled.clear();
  oled.setScale(1);
  oled.setCursor(1, 2);
  oled.print("Water pumping");
  oled.setCursor(80, 2);
  byte pt = 0;
  timer_n = millis();
  timer_p = millis();
  while (millis() - timer_n < 16000) {
    if (millis() - timer_p > 1000) {
      if (pt < 3) {
        oled.print(".");
        pt++;
      }
      else if (pt == 3) {
        oled.setCursor(80, 2);
        oled.print("    ");
        oled.setCursor(80, 2);
        pt = 0;
      }
      timer_p = millis();
    }

    digitalWrite(POMP_PIN, HIGH);
  }
  digitalWrite(POMP_PIN, LOW);
}

void manual() {
  scale.tare();
  while (1) {
    unsigned long weight_tmr = 0;
    int newRef = 0;
    int lastRef = 0;
    oled.clear();
    oled.setScale(1);
    oled.setCursor(0, 0);
    oled.print(F("Weight:    g"));
    oled.setCursor(0, 1);
    oled.print(F("New weight:"));
    oled.setScale(2);
    oled.setCursor(60, 3);
    oled.print("g");
    oled.setCursor(40, 3);
    oled.print(newRef);
    int lastWg = 1;
    int newWg = 0;
    bool deistvee = 0;
    bool f = 0;
    byte a = 0;
    while (!deistvee) {
      if (millis() - weight_tmr > 2000) {
        oled.setScale(1);
        oled.setCursor(40, 0);
        for (int i = 0; i < 10; i ++) {                             // усредняем показания, считав значения датчика 10 раз
          units = + scale.get_units(), 10;                          // суммируем показания 10 замеров
        }
        //units = units / 10;                                         // усредняем показания, разделив сумму значений на 10
        int ounces = units * 0.035274;
        if (ounces < 1)ounces = 0;

        newWg = ounces;

        if (over_weight(newWg)) {
          _delay_ms(1000);
          oled.clear();
          oled.setScale(1);
          oled.setCursor(0, 0);
          oled.print(F("Weight:    g"));
          oled.setCursor(0, 1);
          oled.print(F("New weight:"));
          oled.setScale(2);
          oled.setCursor(60, 3);
          oled.print("g");
          oled.setCursor(40, 3);
          oled.print(newRef);
          oled.setScale(1);

        }
        if (newWg != lastWg) {
          oled.setCursor(40, 0);
          if (newWg > 99 &&  newWg < 1000  ) {
            oled.print(" ");
            oled.print(newWg);
          } else if (newWg > 9 &&  newWg < 100 ) {
            oled.print("  ");
            oled.print(newWg);
          }
          else if (newWg < 10) {
            oled.print("   ");
            oled.print(newWg);
          }
          else {
            oled.print(newWg);
          }
          if (newWg == 0)newRef = newWg;
          if (lastWg < 5 && newWg > 10)f = 1;
          lastWg = newWg;
        }
        if (f)a++;
        if (a > 2) {
          newRef = newWg;
          a = 0;
          f = 0;
        }

        weight_tmr = millis();
      }

      oled.setScale(2);
      enc.tick();
      int buff = encoder_tick();
      if (MAX_WEIGHT > newRef)if (buff == 1)newRef++;
      if (MAX_WEIGHT > newRef + 10)if (buff == 2)newRef += 10;
      if (MAX_WEIGHT > newRef + 100)if (buff == 3)newRef += 100;

      if (1 < newRef)if (buff == -1)newRef--;
      if (1 < newRef - 10)if (buff == -2)newRef -= 10;
      if (1 < newRef - 100)if (buff == -3)newRef -= 100;

      //if(buff == 12)return 0;

      if (newRef != lastRef) {
        oled.setCursor(10, 3);
        if (newRef > 99 &&  newRef < 1000  ) {
          oled.print(" ");
          oled.print(newRef);
        } else if (newRef > 9 &&  newRef < 100 ) {
          oled.print("  ");
          oled.print(newRef);
        }
        else if (newRef < 10) {
          oled.print("   ");
          oled.print(newRef);
        }
        else {
          oled.print(newRef);
        }
        lastRef = newRef;
      }
      if (buff == 10)deistvee = !deistvee;
      if (buff == 12)return;
    }
    int dolit = newRef - newWg;
    if (dolit < 1)error();
    else
    {
      unsigned long timer_p = 0;
      oled.clear();
      oled.setScale(1);
      oled.setCursor(1, 2);
      oled.print("Water pumping");
      oled.setCursor(80, 2);
      byte pt = 0;
      flow_count = 0;
      timer_p = millis();
      while (flow_count * flow_koef < dolit) {
        if (millis() - timer_p > 1000) {
          if (pt < 3) {
            oled.print(".");
            pt++;
          }
          else if (pt == 3) {
            oled.setCursor(80, 2);
            oled.print("    ");
            oled.setCursor(80, 2);
            pt = 0;
          }
          timer_p = millis();
        }

        digitalWrite(POMP_PIN, HIGH);
      }
      digitalWrite(POMP_PIN, LOW);
      oled.clear();
      _delay_ms(2000);
      int uunits;
      for (int i = 0; i < 10; i ++) {                             // усредняем показания, считав значения датчика 10 раз
        uunits = + scale.get_units(), 10;                          // суммируем показания 10 замеров
      }
      //units = units / 10;                                         // усредняем показания, разделив сумму значений на 10
      int oounces = uunits * 0.035274;
      if (newRef - oounces > 3)
      {
        unsigned long timer_p = 0;

        oled.setScale(1);
        oled.setCursor(1, 2);
        oled.print("Water pumping");
        oled.setCursor(80, 2);
        byte pt = 0;
        flow_count = 0;
        timer_p = millis();

        while (flow_count * flow_koef <= newRef - oounces) {
          if (millis() - timer_p > 1000) {
            if (pt < 3) {
              oled.print(".");
              pt++;
            }
            else if (pt == 3) {
              oled.setCursor(80, 2);
              oled.print("    ");
              oled.setCursor(80, 2);
              pt = 0;
            }
            timer_p = millis();
          }
          digitalWrite(POMP_PIN, HIGH);
        }
        digitalWrite(POMP_PIN, LOW);
      }



    }
  }
}
bool error() {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("ERROR:");//Error current weight is greater than selected
  oled.setCursor(0, 1);
  oled.print("Current weight is");
  oled.setCursor(0, 2);
  oled.print("greater than selected.");
  oled.setCursor(0, 3);
  oled.print("");
  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to return");

  while (1) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)return 1;
    if (buff == 12)return 0;
  }


}


void newMark() {
  int newRef = 1000;
  int lastRef = 0;
  oled.clear();
  oled.setCursor(0, 0);
  oled.print(F("Set weight"));
  oled.setScale(2);
  oled.setCursor(60, 3);
  oled.print("g");

  oled.setCursor(10, 3);
  oled.print(newRef);

  bool deistvee = 0;
  while (!deistvee) {
    enc.tick();
    int buff = encoder_tick();
    if (MAX_WEIGHT > newRef)if (buff == 1)newRef++;
    if (MAX_WEIGHT > newRef + 10)if (buff == 2)newRef += 10;
    if (MAX_WEIGHT > newRef + 100)if (buff == 3)newRef += 100;

    if (1 < newRef)if (buff == -1)newRef--;
    if (1 < newRef - 10)if (buff == -2)newRef -= 10;
    if (1 < newRef - 100)if (buff == -3)newRef -= 100;

    //if(buff == 12)return 0;

    if (newRef != lastRef) {
      oled.setCursor(10, 3);
      if (newRef > 99 &&  newRef < 1000  ) {
        oled.print(" ");
        oled.print(newRef);
      } else if (newRef > 9 &&  newRef < 100 ) {
        oled.print("  ");
        oled.print(newRef);
      }
      else if (newRef < 10) {
        oled.print("   ");
        oled.print(newRef);
      }
      else {
        oled.print(newRef);
      }
      lastRef = newRef;
    }
    if (buff == 10)deistvee = !deistvee;
    printPointer(pointer);
  }
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("You need to set");
  oled.setCursor(0, 1);
  oled.print("the tag ");
  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to return");
  byte bufCode[6] = {0, 0, 0, 0, 0};
  static uint32_t rebootTimer = millis();
  bool deistvee_1 = 0;
  while (bufCode[0] == 0 && !deistvee_1) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_1 = !deistvee_1;
    if (buff == 12)return 0;

    if (millis() - rebootTimer >= 2000) {   // Таймер с периодом 1000 мс
      rebootTimer = millis();               // Обновляем таймер
      digitalWrite(RST_PIN, HIGH);          // Сбрасываем модуль
      delayMicroseconds(2);                 // Ждем 2 мкс
      digitalWrite(RST_PIN, LOW);           // Отпускаем сброс
      rfid.PCD_Init();                      // Инициализируем заного
    }
    if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
      // Если новая метка не поднесена - вернуться в начало loop
    } else {
      for (uint8_t i = 0; i < 4; i++) {           // Цикл на 4 итерации
        Serial.print(rfid.uid.uidByte[i], DEC);   // Выводим UID по байтам
        bufCode[i] = rfid.uid.uidByte[i];
      }
    }
  }

  byte buff_chek = 0;
  byte adr = 0;
  int out = 0;

  Serial.print(" max_n = ");
  Serial.println(max_n);

  for (int ad = 1; ad <= max_n; ad++) {
    Serial.println("Scan tag");
    for (byte i = 0; i < 4; i++) {
      if (bufCode[i] == EEPROM.read((ad * 6) + i) ) {
        buff_chek++;
      }
      Serial.println(EEPROM.read((ad * 6) + i) );
    }
    Serial.print(" buff_chek = ");
    Serial.println(buff_chek);
    if (buff_chek == 4) {
      adr = ad;
      break;
    }
    buff_chek = 0;
  }
  Serial.print("adr = ");
    Serial.println(adr);
  if (adr == 0)
  {
    oled.clear();
    oled.setScale(1);
    oled.setCursor(0, 0);
    oled.print("The tag has ");
    oled.setCursor(0, 1);
    oled.print("been added ");
    oled.setCursor(0, 6);
    oled.print("Click to continue");
    oled.setCursor(0, 7);
    oled.print("Hold to return");
    //новая метка
    max_n++;

    for (byte i = 0; i < 4; i++) {
      EEPROM.update( (max_n * 6) + i, bufCode[i]);
    }
    int val = newRef;
    byte part1 = 0, part2 = 0;
    part1 = val >> 8;
    part2 = val;
    EEPROM.update((max_n * 6) + 4, part1);
    EEPROM.update((max_n * 6) + 5, part2);
    EEPROM.update(0, max_n);
    //nenahod();
  } else {
    //перезапись метки This label earlier and Its value has been changed.
    oled.clear();
    oled.setScale(1);
    oled.setCursor(0, 0);
    oled.print("This tag was added ");
    oled.setCursor(0, 1);
    oled.print("Val has been changed");
    oled.setCursor(0, 6);
    oled.print("Click to continue");
    oled.setCursor(0, 7);
    oled.print("Hold to return");

    int val = newRef;
    byte part1 = 0, part2 = 0;
    part1 = val >> 8;
    part2 = val;
    EEPROM.update((adr * 6) + 4, part1);
    EEPROM.update((adr * 6) + 5, part2);

  }

  bool deistvee_2 = 0;
  while (!deistvee_2) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_2 = !deistvee_2;
    if (buff == 12)return 0;
  }
}

void nenahod() {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("This tag was");// not found.
  oled.setCursor(0, 1);
  oled.print("not found");
  oled.setCursor(0, 6);
  oled.print("Click to continue");
  oled.setCursor(0, 7);
  oled.print("Hold to return");

  bool deistvee_1 = 0;
  while (!deistvee_1) {
    enc.tick();
    int buff = encoder_tick();
    if (buff == 10)deistvee_1 = !deistvee_1;
    if (buff == 12)return 0;
  }

}

void autoSet() {
  scale.tare();
  while (1) {
    int newRef = 0;
    int lastRef = 0;
    oled.clear();
    oled.setCursor(0, 0);
    oled.print(("Place the weight"));//Place the weight on the platform
    oled.setCursor(0, 1);
    oled.print(("on the platform"));//Place the weight
    oled.setCursor(0, 6);
    oled.print("Click to continue");
    oled.setCursor(0, 7);
    oled.print("Hold to return");
    oled.setScale(2);
    oled.setCursor(60, 3);
    oled.print("g");

    oled.setCursor(40, 3);
    oled.print(newRef);

    byte bufCode[6] = {0, 0, 0, 0, 0, 0};
    static uint32_t rebootTimer = millis();
    bool deistvee_1 = 0;
    while (bufCode[0] == 0 && !deistvee_1) {
      enc.tick();
      int buff = encoder_tick();
      if (buff == 10)deistvee_1 = !deistvee_1;
      if (buff == 12)return 0;

      if (millis() - rebootTimer >= 2000) {   // Таймер с периодом 1000 мс
        rebootTimer = millis();               // Обновляем таймер
        digitalWrite(RST_PIN, HIGH);          // Сбрасываем модуль
        delayMicroseconds(2);                 // Ждем 2 мкс
        digitalWrite(RST_PIN, LOW);           // Отпускаем сброс
        rfid.PCD_Init();                      // Инициализируем заного
      }
      if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
        // Если новая метка не поднесена - вернуться в начало loop
      } else {
        for (uint8_t i = 0; i < 4; i++) {           // Цикл на 4 итерации
          Serial.print(rfid.uid.uidByte[i], DEC);   // Выводим UID по байтам
          bufCode[i] = rfid.uid.uidByte[i];
        }
      }
    }

    byte buff_chek = 0;
    byte adr = 0;
    int out = 0;

    for (int ad = 1; ad <= max_n; ad++) {

      for (byte i = 0; i < 4; i++) {
        if (bufCode[i] == EEPROM.read((ad * 6) + i) )buff_chek++;
      }
      if (buff_chek == 4) {
        adr = ad;
        break;
      }
      buff_chek = 0;
    }

    Serial.print("buff_chek = ");
    Serial.println(buff_chek);

    if (adr == 0)
    {
      nenahod();
      break;
    } else {
      //перезапись метки This label earlier and Its value has been changed.
    Serial.print("adr = ");
    Serial.println(adr);
    }

    int val = newRef;
    byte part1 = 0, part2 = 0;
    part1 = EEPROM.read((adr * 6) + 4);
    part2 = EEPROM.read((adr * 6) + 5);
    val =  (part1<<8) | part2;//= val >> 8;

    Serial.print("val = ");
    Serial.println(val);

    newRef = val;
    
    int lastWg = 1;
    int newWg = 0;
    oled.clear();
    oled.setScale(1);
    oled.setCursor(0, 0);
    oled.print(F("Weight:    g"));
    oled.setCursor(0, 1);
    oled.print(F("New weight:"));
    oled.setScale(2);
    oled.setCursor(60, 3);
    oled.print("g");


    oled.setCursor(10, 3);
    if (newRef > 99 &&  newRef < 1000  ) {
      oled.print(" ");
      oled.print(newRef);
    } else if (newRef > 9 &&  newRef < 100 ) {
      oled.print("  ");
      oled.print(newRef);
    }
    else if (newRef < 10) {
      oled.print("   ");
      oled.print(newRef);
    }
    else {
      oled.print(newRef);
    }
    //lastRef = newRef;

    oled.setScale(1);
    bool deistvee_2 = 0;
    while (!deistvee_2) {
      enc.tick();

      int buff = encoder_tick();

      if (buff == 10)deistvee_2 = !deistvee_2;
      if (buff == 12)return 0;

      for (int i = 0; i < 10; i ++) {                             // усредняем показания, считав значения датчика 10 раз
        units = + scale.get_units(), 10;                          // суммируем показания 10 замеров
      }
      //units = units / 10;                                         // усредняем показания, разделив сумму значений на 10
      int ounces = units * 0.035274;
      if (ounces < 1)ounces = 0;
      newWg = ounces;

      if (over_weight(newWg)) {
        oled.clear();
        oled.setScale(1);
        oled.setCursor(0, 0);
        oled.print(F("Weight:    g"));
        oled.setCursor(0, 1);
        oled.print(F("New weight:"));
        oled.setScale(2);

        oled.setCursor(10, 3);
        if (newRef > 99 &&  newRef < 1000  ) {
          oled.print(" ");
          oled.print(newRef);
        } else if (newRef > 9 &&  newRef < 100 ) {
          oled.print("  ");
          oled.print(newRef);
        }
        else if (newRef < 10) {
          oled.print("   ");
          oled.print(newRef);
        }
        else {
          oled.print(newRef);
        }
        //lastRef = newRef;

        oled.setScale(1);
      }

      if (newWg != lastWg) {

        oled.setCursor(40, 0);
        if (newWg > 99 &&  newWg < 1000  ) {
          oled.print(" ");
          oled.print(newWg);
        } else if (newWg > 9 &&  newWg < 100 ) {
          oled.print("  ");
          oled.print(newWg);
        }
        else if (newWg < 10) {
          oled.print("   ");
          oled.print(newWg);
        }
        else {
          oled.print(newWg);
        }

      }
    }

    int dolit = newRef - newWg;
    if (dolit < 1) {
      error();
    } else {

      unsigned long timer_p = 0;
      oled.clear();
      oled.setScale(1);
      oled.setCursor(1, 2);
      oled.print("Water pumping");
      oled.setCursor(80, 2);
      byte pt = 0;
      flow_count = 0;
      timer_p = millis();

      while (flow_count * flow_koef < dolit) {
        if (millis() - timer_p > 1000) {
          if (pt < 3) {
            oled.print(".");
            pt++;
          }
          else if (pt == 3) {
            oled.setCursor(80, 2);
            oled.print("    ");
            oled.setCursor(80, 2);
            pt = 0;
          }
          timer_p = millis();
        }
        digitalWrite(POMP_PIN, HIGH);

      }
      digitalWrite(POMP_PIN, LOW);
      oled.clear();
      _delay_ms(3000);

      int uunits = 0;
      for (int i = 0; i < 10; i ++) {                             // усредняем показания, считав значения датчика 10 раз
        uunits = + scale.get_units(), 10;                          // суммируем показания 10 замеров
      }
      //units = units / 10;                                         // усредняем показания, разделив сумму значений на 10
      int oounces = uunits * 0.035274;
      if (newRef - oounces > 3)
      {
        unsigned long timer_p = 0;

        oled.setScale(1);
        oled.setCursor(1, 2);
        oled.print("Water pumping");
        oled.setCursor(80, 2);
        byte pt = 0;
        flow_count = 0;
        timer_p = millis();
        int dolit_2 = newRef - oounces;

        while (flow_count * flow_koef < dolit_2) {
          if (millis() - timer_p > 1000) {
            if (pt < 3) {
              oled.print(".");
              pt++;
            }
            else if (pt == 3) {
              oled.setCursor(80, 2);
              oled.print("    ");
              oled.setCursor(80, 2);
              pt = 0;
            }
            timer_p = millis();
          }
          digitalWrite(POMP_PIN, HIGH);

        }
        digitalWrite(POMP_PIN, LOW);
      }
      oled.clear();
      oled.setScale(1);
      oled.setCursor(0, 0);
      oled.print("Finished");// not found.
      oled.setCursor(0, 6);
      oled.print("Click to continue");
      oled.setCursor(0, 7);
      oled.print("Hold to return");

      bool deistvee_3 = 0;
      while (!deistvee_3) {
        enc.tick();
        int buff = encoder_tick();
        if (buff == 10)deistvee_3 = !deistvee_3;
        if (buff == 12)return 0;
      }

    }

  }
}


bool over_weight(int wg) {
  if (wg > 5000) {
    unsigned long tmr = millis();
    oled.clear();
    oled.setScale(1);
    oled.setCursor(0, 0);
    oled.print("ERROR: ");
    oled.setCursor(0, 1);
    oled.print("OVERWEIGHT! ");//overweight
    oled.setCursor(0, 2);
    oled.print("Please remove weight");//Please remove the weight from the platform.
    oled.setCursor(0, 3);
    oled.print("from the platform.");//Please remove the weight from the platform.
    while (millis() - tmr < 5000) {

    }
    oled.clear();
    return 1;
  } else {
    return 0;
  }
}
