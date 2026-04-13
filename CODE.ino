#include "PololuDriver.h"
#include "digitalWriteFast.h"
#include "Ramps.h"
#include "Nextion.h"
#include <Servo.h>
#include <EEPROM.h>
#include "SoftPWM.h"


#define CUTTER_SERVO 11
#define WIREMOVE_SERVO 6
#define CUTTER_SERVO_MAX 200
#define CUTTER_SERVO_MIN 0

#define FAN_PIN 45
#define FAN_IDEAL 1

//#define DEBUG1

#define setPin(b) ( (b)<8 ? PORTD |=(1<<(b)) : PORTB |=(1<<(b-8)) )

#define clrPin(b) ( (b)<8 ? PORTD &=~(1<<(b)) : PORTB &=~(1<<(b-8)) )

enum motorSelect
{
  FRONT = 1,
  REAR = 2,
  ALL = 3
};

int page = 0;

enum direction
{
  FORWARD,
  BACKWARD
};

struct Setting {
  int32_t crc;
  int32_t  leftSpliceLen;
  int32_t  rightSpliceLen;
  int32_t wireLen;
  int32_t wireQty;
  int32_t stepsPerMML;
  int32_t stepsPerMMR;
  int32_t motorSpeed;
  int32_t bladeOpen;
  int32_t bladeClose;
  int32_t bladeSplice;

  int32_t servoOpen;
  int32_t servoClose;

  int32_t bladeMainScreen;
  int32_t extrudeMainScreen;

  int32_t  leftStripLen;
  int32_t  rightStripLen;
};

static Setting setting;
Servo cutterServo;  // Створює об'єкт для керування серво
Servo wireServo;  // Створює об'єкт для керування серво

Servo fanAsServo;  // Створює об'єкт для керування серво

/*
    Оголошення об’єкту кнопки з подвійним станом [ідентифікатор сторінки: 0, ідентифікатор компонента: 1, назва компонента: «bt0»]
*/
NexDSButton startBtn = NexDSButton(1, 6, "bt1");
NexDSButton setttingBtn = NexDSButton(1, 12, "bt4");
NexDSButton backBtn = NexDSButton(3, 1, "b0");

NexDSButton bladeUpBtn = NexDSButton(1, 8, "bt0");
NexDSButton bladeDnBtn = NexDSButton(1, 9, "bt1");
NexDSButton ExtrudeLeftBtn = NexDSButton(1, 10, "bt2");
NexDSButton ExtrudeRightBtn = NexDSButton(1, 11, "bt3");

NexText statusText = NexText(1, 13, "t0");

NexNumber leftSpliceLen  = NexNumber(1, 1, "n0");
NexNumber rightSpliceLen = NexNumber(1, 2, "n1");
NexNumber wireLen = NexNumber(1, 3, "n2");
NexNumber wireQty = NexNumber(1, 5, "n3");
//NexNumber bladeMainScreen = NexNumber(1, 7, "n4");
NexNumber extrudeMainScreen = NexNumber(1, 7, "n5");

NexNumber leftStripLen = NexNumber(1, 14, "n4");
NexNumber rightStripLen = NexNumber(1, 15, "n6");

NexNumber bladeOpen = NexNumber(3, 2, "na0");
NexNumber bladeClose = NexNumber(3, 3, "na1");
NexNumber bladeSplice = NexNumber(3, 4, "na2");

NexNumber stepsPerMML = NexNumber(3, 5, "na3");
NexNumber stepsPerMMR = NexNumber(3, 6, "na4");
NexNumber motorSpeed = NexNumber(3, 7, "na5");

NexNumber servoOpen = NexNumber(3, 8, "na6");
NexNumber servoClose = NexNumber(3, 9, "na7");

NexButton keyboardOkBtn = NexButton(2, 4, "b210");

NexPage logoPage    = NexPage(0, 0, "page1");
NexPage page0    = NexPage(1, 0, "page0");
NexPage settingPage    = NexPage(3, 0, "page2");

char buffer[100] = {0};

NexTouch *nex_listen_list[] =
{
  &bladeUpBtn,
  &bladeDnBtn,
  &ExtrudeLeftBtn,
  &ExtrudeRightBtn,

  &leftSpliceLen,
  &rightSpliceLen,
  &wireLen,
  &wireQty,
  // &bladeMainScreen,
  &extrudeMainScreen,

  &startBtn,
  &setttingBtn,
  &keyboardOkBtn,
  &logoPage,
  &page0,
  &settingPage,

  &bladeOpen,
  &bladeClose,
  &bladeSplice,

  &stepsPerMML,
  &stepsPerMMR,
  &motorSpeed,

  &servoOpen,
  &servoClose,

  &statusText,

  &leftStripLen,
  &rightStripLen,

  &backBtn,

  NULL
};

Ramps ramps = Ramps();

int microseconds = 1000;

void LoadEEPROMData() {
  EEPROM.get(5, setting);
  if (setting.crc != 123410)
  {
    setting = {
      123410, //crc
      2,      //leftSpliceLen
      2,      //rightSpliceLen
      2,      //wireLen
      2,      //wireQty
      48,     //stepsPerMML
      48,     //stepsPerMMR
      9,      //motorSpeed
      177,    //bladeOpen
      125,    //bladeClose
      141,    //bladeSplice
      10,     //servoOpen;
      30,     //servoClose;
      2,      //bladeMainScreen
      2,      //extrudeMainScreen
      2,      //leftStripLen
      2       //rightStripLen
    };

    SaveEEPROMValues();
  }

#if defined(DEBUG1)

  dbSerialPrint("crc=");
  dbSerialPrintln(setting.crc);

  dbSerialPrint("leftSpliceLen=" );
  dbSerialPrintln( setting.leftSpliceLen);

  dbSerialPrint("rightSpliceLen=");
  dbSerialPrintln( setting.rightSpliceLen);

  dbSerialPrint("wireLen=");
  dbSerialPrintln( setting.wireLen);

  dbSerialPrint("wireQty=" );
  dbSerialPrintln( setting.wireQty);

  dbSerialPrint("stepsPerMM=" );
  dbSerialPrintln(setting.stepsPerMML);

  dbSerialPrint("bladeOpen=" );
  dbSerialPrintln(setting.bladeOpen);

  dbSerialPrint("bladeClose=" );
  dbSerialPrintln(setting.bladeClose);

  dbSerialPrint("servoOpen=" );
  dbSerialPrintln(setting.servoOpen);

  dbSerialPrint("servoClose=" );
  dbSerialPrintln(setting.servoClose);

  dbSerialPrint("bladeSplice=" );
  dbSerialPrintln( setting.bladeSplice);

  dbSerialPrint("bladeMainScreen=" );
  dbSerialPrintln( setting.bladeMainScreen);

  dbSerialPrint("extrudeMainScreen=" );
  dbSerialPrintln(setting.extrudeMainScreen);

#endif
}

void SaveEEPROMValues() {
  if (setting.bladeOpen >= CUTTER_SERVO_MAX)
  {
    setting.bladeOpen = CUTTER_SERVO_MAX;
  }
  if (setting.bladeClose >= CUTTER_SERVO_MAX)
  {
    setting.bladeClose = CUTTER_SERVO_MAX;
  }
  if (setting.bladeSplice >= CUTTER_SERVO_MAX)
  {
    setting.bladeSplice = CUTTER_SERVO_MAX;
  }
  EEPROM.put(5, setting);
  LoadEEPROMData();
}

void setup() {
  DisableMotor();
  nexInit();
  logoPage.show();
  LoadEEPROMData();

  // код для налаштування, для одного разу
  cutterServo.attach(CUTTER_SERVO);  // прив'язує сервопривід на виводі 9 до об'єкта сервоприводу
  wireServo.attach(WIREMOVE_SERVO);


  cutterServo.write(setting.bladeOpen);
  wireServo.write(setting.servoClose);

  
  startBtn.attachPop(startBtnPopCallback, &startBtn);
  setttingBtn.attachPop(setttingBtnPopCallback, &setttingBtn);
 
  keyboardOkBtn.attachPop(keyboardOkBtnPopCallback, &keyboardOkBtn);

  bladeUpBtn.attachPop(bladeUpBtnPopCallback, &bladeUpBtn);
  bladeDnBtn.attachPop(bladeDnBtnPopCallback, &bladeDnBtn);
  ExtrudeLeftBtn.attachPop(ExtrudeLeftBtnPopCallback, &ExtrudeLeftBtn);
  ExtrudeRightBtn.attachPop(ExtrudeRightBtnPopCallback, &ExtrudeRightBtn);

  backBtn.attachPop(backBtnPopCallback, &backBtn);

 
  delay(1000);

  page0.show();

  leftSpliceLen.setValue(setting.leftSpliceLen);
  rightSpliceLen.setValue(setting.rightSpliceLen);

  leftStripLen.setValue(setting.leftStripLen);
  rightStripLen.setValue(setting.rightStripLen);

  wireLen.setValue(setting.wireLen);
  wireQty.setValue(setting.wireQty);
 
  extrudeMainScreen.setValue(setting.extrudeMainScreen);

  bladeOpen.setValue( setting.bladeOpen);
  bladeClose.setValue ( setting.bladeClose);
  bladeSplice.setValue ( setting.bladeSplice);

  stepsPerMML.setValue ( setting.stepsPerMML);
  stepsPerMMR.setValue ( setting.stepsPerMMR);
  motorSpeed.setValue( setting.motorSpeed);


  String stringOne = "/";
  stringOne = 0 + stringOne + (int)setting.wireQty;
  int str_len = stringOne.length() + 1;
  char char_array[str_len];
  stringOne.toCharArray(char_array, str_len);
  dbSerialPrintln(char_array);
  statusText.setText(char_array);

  pinMode(FAN_PIN, OUTPUT);
  SoftPWMBegin();

  SoftPWMSetPercent(FAN_PIN, FAN_IDEAL);
  wireServo.detach();
  cutterServo.detach();
  dbSerialPrintln("setup done");

}

void bladeUpBtnPopCallback(void *ptr)
{
  cutterServo.attach(CUTTER_SERVO);
  cutterServo.write(setting.bladeOpen);
  delay(300);
  cutterServo.detach();
}

void backBtnPopCallback(void *ptr)
{
  page = 0;
  page0.show();
}

void bladeDnBtnPopCallback(void *ptr)
{
  cutterServo.attach(CUTTER_SERVO);
  cutterServo.write(setting.bladeClose);
  delay(300);
  cutterServo.detach();
}

void SpinMotor(motorSelect select, int motorSpeed)
{

  if ((select & REAR) == REAR)
  {
    digitalWriteFast(54, HIGH);
    digitalWriteFast(60, HIGH);

  }
  if ((select & FRONT) == FRONT)
  {
    digitalWriteFast(36, HIGH);
    digitalWriteFast(26, HIGH);
  }

  delayMicroseconds(motorSpeed);

  if ((select & REAR) == REAR)
  {
    digitalWriteFast(54, LOW);
    digitalWriteFast(60, LOW);

  }

  if ((select & FRONT) == FRONT)
  {
    digitalWriteFast(36, LOW);
    digitalWriteFast(26, LOW);
  }
}

void EnableMotor()
{
  digitalWrite(X_ENABLE_PIN, LOW);
  digitalWrite(Y_ENABLE_PIN, LOW);
  digitalWrite(Z_ENABLE_PIN, LOW);
  digitalWrite(E_ENABLE_PIN, LOW);
  digitalWrite(Q_ENABLE_PIN, LOW);
}

void DisableMotor()
{
  digitalWrite(X_ENABLE_PIN, HIGH);
  digitalWrite(Y_ENABLE_PIN, HIGH);
  digitalWrite(Z_ENABLE_PIN, HIGH);
  digitalWrite(E_ENABLE_PIN, HIGH);
  digitalWrite(Q_ENABLE_PIN, HIGH);
}

void ExtrudeLeftBtnPopCallback(void *ptr)
{
  int j;
  EnableMotor();
  motorDirForward();
  for (j = 0; j < setting.extrudeMainScreen * setting.stepsPerMML; j++)
  {
    SpinMotor(ALL, 30);
  }
  DisableMotor();
}

void ExtrudeRightBtnPopCallback(void *ptr)
{
  int j;
  EnableMotor();
  motorDirBackword();
  for (j = 0; j < setting.extrudeMainScreen * setting.stepsPerMML; j++)
  {
    SpinMotor(ALL, 30);
  }
  DisableMotor();
}

void motorDirForward()
{
  ramps.motorX.setDir(1);
  ramps.motorY.setDir(-1);
  ramps.motorQ.setDir(1);
  ramps.motorE.setDir(-1);
}

void motorDirBackword()
{
  ramps.motorX.setDir(-1);
  ramps.motorY.setDir(1);
  ramps.motorQ.setDir(-1);
  ramps.motorE.setDir(1);
}

void Spin(float length, motorSelect select, direction dir )
{
  int j;
  if (dir == FORWARD)
  {
    motorDirForward();
  } else if (dir == BACKWARD)
  {
    motorDirBackword();
  } else
  {
    return;
  }
  int speed = setting.motorSpeed;
  int slowStart = 500;
  bool slowStartDone = 0;
  if (slowStart < speed)
  {
    slowStart = speed;
  }
  float totalLength = length * setting.stepsPerMML;
  int last = (totalLength * 5) / 100;
  if (last > 500)
  {
    last = 500;
  }
  for (j = 0; j < totalLength; j++)
  {
    SpinMotor(select, slowStart);
    if (slowStartDone && j > totalLength - last)
    {
      //Уповільнення
      slowStart = slowStart + 3;
    }

    if (!slowStartDone && slowStart != speed)
    {
      //Прискорення
      slowStart = slowStart - 3;
      if (slowStart <= speed)
      {
        slowStart = speed;
        slowStartDone = 1;
      }
    }

  }
}

void setttingBtnPopCallback(void *ptr)
{
  dbSerialPrintln("setttingBtnPopCallback");
  settingPage.show();
  page = 1;
  delay(200);
  bladeOpen.setValue( setting.bladeOpen);
  bladeClose.setValue ( setting.bladeClose);
  bladeSplice.setValue ( setting.bladeSplice);

  stepsPerMML.setValue ( setting.stepsPerMML);
  stepsPerMMR.setValue ( setting.stepsPerMMR);
  motorSpeed.setValue( setting.motorSpeed);

  servoOpen.setValue ( setting.servoOpen);
  servoClose.setValue( setting.servoClose);

}

void enableControlTouch()
{
  sendCommand("tsw 1,1");
  sendCommand("tsw 3,1");
  sendCommand("tsw 2,1");
  sendCommand("tsw 5,1");
  sendCommand("tsw 7,1");
  sendCommand("tsw 8,1");
  sendCommand("tsw 13,1");
}

void reset()
{
  DisableMotor();
  startBtn.setValue(0);
  enableControlTouch();
  SoftPWMSetPercent(FAN_PIN, FAN_IDEAL);
  delay(200);
  wireServo.detach();
  cutterServo.detach();
}

void startBtnPopCallback(void *ptr)
{
  dbSerialPrintln("startBtnPopCallback");
  uint32_t dual_state;
  NexDSButton *btn = (NexDSButton *)ptr;

  /*  Отримання значення стану компонента кнопки з двома станами. */
  startBtn.getValue(&dual_state);
  if (!dual_state)
  {
    dbSerialPrintln("STOP");
    enableControlTouch();
  }
  else
  {
    dbSerialPrintln("START");
    sendCommand("tsw 1,0");
    sendCommand("tsw 3,0");
    sendCommand("tsw 2,0");
    sendCommand("tsw 5,0");
    sendCommand("tsw 7,0");
    sendCommand("tsw 8,0");
    sendCommand("tsw 13,0");
    int i, j;
    int bladeDelay = 100; //;170;
    cutterServo.attach(CUTTER_SERVO);
    wireServo.attach(WIREMOVE_SERVO);
    if (setting.rightStripLen == 0)
    {
      wireServo.write(setting.servoClose);
      wireServo.detach();
    }
    String stringOne = "/";
    stringOne = 0 + stringOne + (int)setting.wireQty;
    int str_len = stringOne.length() + 1;
    char char_array[str_len];
    stringOne.toCharArray(char_array, str_len);
    dbSerialPrintln(char_array);
    statusText.setText(char_array);

    SoftPWMSetPercent(FAN_PIN, 40);
    EnableMotor();

    cutterServo.write(setting.bladeClose);
    delay(bladeDelay + 100);

    cutterServo.write(setting.bladeOpen);
    delay(bladeDelay + 100);

    motorDirForward();
    Spin(15, ALL, BACKWARD);
    Spin(15, ALL, FORWARD);

    for (i = 1; i <= setting.wireQty; i++)
    {
      startBtn.getValue(&dual_state);
      if (!dual_state)
      {
        reset();
        return;
      }
      nexLoop(nex_listen_list);
      stringOne = "/";
      stringOne = i + stringOne + (int)setting.wireQty;
      str_len = stringOne.length() + 1;
      char_array[str_len];
      stringOne.toCharArray(char_array, str_len);
      dbSerialPrintln(char_array);
      statusText.setText(char_array);


      //Старт лівих
      if (setting.leftSpliceLen != 0)
      {
        Spin(setting.leftSpliceLen, ALL, FORWARD);

        cutterServo.write(setting.bladeSplice);
        delay(bladeDelay + 100);
        cutterServo.write(setting.bladeSplice + 15);
        delay(bladeDelay / 2);
        cutterServo.write(setting.bladeSplice + 1);
        delay(bladeDelay + 150);
        cutterServo.write(setting.bladeOpen);
        delay(bladeDelay);

        // Виведення кабелю від леза
        Spin(2, ALL, FORWARD);
        Spin(4, ALL, BACKWARD);
        Spin(2, ALL, FORWARD);

        if (setting.leftStripLen != 0)
        {
        
          Spin(setting.leftStripLen - 1, REAR, BACKWARD);
          cutterServo.write(setting.bladeSplice + 8);
          delay(bladeDelay + 150);

          Spin(setting.leftStripLen, REAR, BACKWARD);

          cutterServo.write(setting.bladeOpen);
          delay(bladeDelay + 150);

          Spin(setting.leftStripLen + setting.leftStripLen - 1, ALL, FORWARD);
        }
      }

      //Закінчення лівих

      startBtn.getValue(&dual_state);
      if (!dual_state)
      {
        reset();
        return;
      }
      float spin = setting.wireLen - setting.leftSpliceLen - setting.rightSpliceLen;
//      if (Spin > 10)
//      {
//        //Remove Slack
//        Spin(spin - 10.0, ALL, FORWARD);
//        digitalWrite(X_ENABLE_PIN, HIGH);
//        digitalWrite(Y_ENABLE_PIN, HIGH);
//        Spin(10.0, FRONT, FORWARD);
//        digitalWrite(X_ENABLE_PIN, LOW);
//        digitalWrite(Y_ENABLE_PIN, LOW);
//      } else {
        Spin(spin, ALL, FORWARD);
//      }

      //старт правих

      if (setting.rightSpliceLen != 0)
      {
        cutterServo.write(setting.bladeSplice);
        delay(bladeDelay + 100);
        cutterServo.write(setting.bladeSplice + 15);
        delay(bladeDelay / 2);
        cutterServo.write(setting.bladeSplice + 1);
        delay(bladeDelay + 100);

        cutterServo.write(setting.bladeOpen);
        delay(bladeDelay);
        Spin(2, ALL, BACKWARD);
        Spin(4, ALL, FORWARD);
        Spin(2, ALL, BACKWARD);

        Spin(setting.rightSpliceLen, ALL, FORWARD);
      }

      cutterServo.write(setting.bladeSplice);
      delay(bladeDelay + 100);
      // Spin(0.5, REAR, BACKWARD);
      //Натягування перед обрізанням
      //Spin(1, FRONT, FORWARD);
      cutterServo.write(setting.bladeClose);
      delay(bladeDelay + 100);
      cutterServo.write(setting.bladeOpen);
      delay(bladeDelay + 100);
      //Spin(0.5, REAR, FORWARD);
      //Зняття натягу перед обрізанням
      //Spin(0.75, FRONT, BACKWARD);

      if (setting.rightSpliceLen != 0)
      {
        if (setting.rightStripLen != 0)
        {
          delay(50);
          Spin(5, REAR, BACKWARD);
          Spin(20, FRONT, FORWARD);
          Spin(20, FRONT, BACKWARD);
          Spin(30, FRONT, FORWARD);
          Spin(30, FRONT, BACKWARD);
                   
          wireServo.write(setting.servoOpen);
          delay(bladeDelay + 150);

          Spin(setting.rightSpliceLen - 2, FRONT, BACKWARD);
          cutterServo.write(setting.bladeSplice + 8);
          delay(bladeDelay + 100);
          Spin(setting.rightStripLen, FRONT, FORWARD);
          cutterServo.write(setting.bladeOpen);
          delay(bladeDelay + 150);
          Spin(setting.rightStripLen + setting.rightSpliceLen, FRONT, FORWARD);

          wireServo.write(setting.servoClose);
          delay(bladeDelay + 100);
          Spin(5, REAR, FORWARD);
        }
        //потрібен проміжок між двома надрізами
         Spin(5, FRONT, FORWARD);
      }
    }
    //Закінчення правих

    //залишок кабелю
    Spin(setting.wireLen, FRONT, FORWARD);

    delay(1000);
    DisableMotor();
    startBtn.setValue(0);
    enableControlTouch();
  }
  reset();
}

void keyboardOkBtnPopCallback(void *ptr)
{
  dbSerialPrintln("keyboardOkBtnPopCallback");
  uint32_t number;
  uint32_t timeout = 200;

  if (page == 0)
  {
    if (leftSpliceLen.getValue(&number, timeout))
    {
      setting.leftSpliceLen = number;
    }
    if (rightSpliceLen.getValue(&number, timeout))
    {
      setting.rightSpliceLen = number;
    }
    if (wireLen.getValue(&number, timeout))
    {
      setting.wireLen = number;
    }

    if (wireQty.getValue(&number, timeout))
    {
      setting.wireQty = number;
      String stringOne = "/";
      stringOne = 0 + stringOne + (int)setting.wireQty;
      int str_len = stringOne.length() + 1;
      char char_array[str_len];
      stringOne.toCharArray(char_array, str_len);
      dbSerialPrintln(char_array);
      statusText.setText(char_array);
    }

    if (extrudeMainScreen.getValue(&number, timeout))
    {
      setting.extrudeMainScreen = number;
    }
    if (leftStripLen.getValue(&number, timeout))
    {
      setting.leftStripLen = number;
    }

    if (rightStripLen.getValue(&number, timeout))
    {
      setting.rightStripLen = number;
    }
  }


  if (page == 1)
  {
    if (bladeOpen.getValue(&number, timeout))
    {
      setting.bladeOpen = number;
    }

    if (bladeClose.getValue(&number, timeout))
    {
      setting.bladeClose = number;
    }

    if (bladeSplice.getValue(&number, timeout))
    {
      setting.bladeSplice = number;
    }

    if (stepsPerMML.getValue(&number, timeout))
    {
      setting.stepsPerMML = number;
    }

    if (stepsPerMMR.getValue(&number, timeout))
    {
      setting.stepsPerMMR = number;
    }

    if (motorSpeed.getValue(&number, timeout))
    {
      setting.motorSpeed = number;
    }

    if (servoOpen.getValue(&number, timeout))
    {
      setting.servoOpen = number;
    }

    if (servoClose.getValue(&number, timeout))
    {
      setting.servoClose = number;
    }
  }

  SaveEEPROMValues();
}

void loop() {
  nexLoop(nex_listen_list);
}
