// Temperature Sensor Libraries
#include <OneWire.h>
#include <DallasTemperature.h>

#include <LCDWIKI_GUI.h>

#include <LCDWIKI_SPI.h>
#include <lcd_spi_registers.h>
#include <mcu_spi_magic.h>

#include "DFRobot_PH.h"

//Analog Pins
#define PH_PIN A0
#define TDS_PIN A1
#define TURBIDITY_PIN A2
#define TEMP_PIN 3

//Digital Pins
#define LCD_CS 10
#define LCD_RST 8
#define LCD_RS 9
#define SDI 11
#define SCK 13
#define LED 5
#define SDO 12
#define CTP_RST 6
#define CTP_INT 7
#define SD_CS 4

#define VREF 5.0
#define SCOUNT 30

#define LCD_MODEL ST7796S
#define FONT_SIZE 5
#define BLACK 0

float phVoltage, phValue, tempValue;
int turbidity;
float clarity;
int analogBuffer[SCOUNT];  // store the analog value in the array, read from ADC
int analogBufferTemp[SCOUNT];
int analogBufferIndex = 0, copyIndex = 0;
float averageVoltage = 0.0f, tdsValue = 0.0f, temperature = 25.0f;

const float TEMP = 25.0f;
const float CLEAN_WATER_VOLTAGE = 4.21f; // TODO: Needs to be checked 
const float MAX_CLARITY = 100.0f;

// Setup a oneWire instance to communicate with any OneWire devices
OneWire oneWire(TEMP_PIN);

// Pass our oneWire reference to Dallas Temperature sensor 
DallasTemperature tempSensor(&oneWire);

// LCD screen
LCDWIKI_SPI lcd(LCD_MODEL, LCD_CS, LCD_RS, SDO, SDI, LCD_RST, SCK, LED);

// PH sensor
DFRobot_PH ph;

void getPhVoltage();
void getPh();
void printPh();
void readTDSValue();
int getMedianNum(int[], int);
float turbidityToVoltage(int);
void readTurbidityValue();
void getClarityPercentage();
void printClarityPercentage(float);
void getTemp();
void printTemp();

void setup() {
  lcd.Init_LCD();
  lcd.Set_Rotation(1);
  ph.begin();
  Serial.begin(9600);
  pinMode(TDS_PIN, INPUT);

  tempSensor.begin();

  // TODO: Fix this 
  lcd.Set_Text_Mode(true);
  lcd.Set_Text_Size(FONT_SIZE);
  lcd.Fill_Screen(BLACK);
}

void clearLcd() {
  lcd.Set_Text_colour(BLACK);
  
  String tdsOutput = "     " + String(tdsValue) + "ppm\n";
  lcd.Print_String(tdsOutput, 0, 0);
  
  String clarityOutput = "         " + String(clarity) + '%';
  lcd.Print_String(clarityOutput, 0, 45);
  
  String phOutput = "    " + String(phValue);
  lcd.Print_String(phOutput, 0, 90);

  String tempOutput = "   " + String(tempValue);
  lcd.Print_String(tempOutput, 0, 135);

  lcd.Set_Text_colour(1000);
}

void loop() {
  clearLcd();

  // TDS sensor interactions
  readTDSValue();
  getTDSValue();
  printTDSValue();

  // Turbidity sensor interactions
  readTurbidityValue();
  getClarityPercentage();
  printClarityPercentage(clarity);

  // PH sensor interactions
  getPhVoltage();
  getPh();
  printPh();

  // TODO: Temp sensor interactions
  getTemp();
  printTemp();

  delay(1000);
}

void readTDSValue() {
  static unsigned long analogSampleTimepoint = millis();
  if (millis() - analogSampleTimepoint > 40U) {  //every 40 milliseconds,read the analog value from the ADC
    analogSampleTimepoint = millis();
    analogBuffer[analogBufferIndex] = analogRead(TDS_PIN);  //read the analog value and store into the buffer
    analogBufferIndex++;
    if (analogBufferIndex == SCOUNT)
      analogBufferIndex = 0;
  }
}

float getTDSValue() {
  for (copyIndex = 0; copyIndex < SCOUNT; copyIndex++)
    analogBufferTemp[copyIndex] = analogBuffer[copyIndex];

  averageVoltage = getMedianNum(analogBufferTemp, SCOUNT) * (float)VREF / 1024.0;                                                                                                   // read the analog value more stable by the median filtering algorithm, and convert to voltage value
  float compensationCoefficient = 1.0 + 0.02 * (temperature - 25.0);                                                                                                                //temperature compensation formula: fFinalResult(25^C) = fFinalResult(current)/(1.0+0.02*(fTP-25.0));
  float compensationVolatge = averageVoltage / compensationCoefficient;                                                                                                             //temperature compensation
  tdsValue = (133.42 * compensationVolatge * compensationVolatge * compensationVolatge - 255.86 * compensationVolatge * compensationVolatge + 857.39 * compensationVolatge) * 0.5;  //convert voltage value to tds value
}

int getMedianNum(int bArray[], int iFilterLen) {
  int bTab[iFilterLen];
  for (byte i = 0; i < iFilterLen; i++)
    bTab[i] = bArray[i];
  int i, j, bTemp;
  for (j = 0; j < iFilterLen - 1; j++) {
    for (i = 0; i < iFilterLen - j - 1; i++) {
      if (bTab[i] > bTab[i + 1]) {
        bTemp = bTab[i];
        bTab[i] = bTab[i + 1];
        bTab[i + 1] = bTemp;
      }
    }
  }
  if ((iFilterLen & 1) > 0)
    bTemp = bTab[(iFilterLen - 1) / 2];
  else
    bTemp = (bTab[iFilterLen / 2] + bTab[iFilterLen / 2 - 1]) / 2;
  return bTemp;
}

void printTDSValue() {
  if (tdsValue < 0.0f) {
    lcd.Print_String("ERROR", 0, 0);
  } else {
    String output = "TDS: " + String(tdsValue) + "ppm\n";
    lcd.Print_String(output, 0, 0);
  }
}

float turbidityToVoltage(int turbidity) {
  return turbidity * (VREF / 1024.0);
}

void readTurbidityValue() {
  turbidity = analogRead(TURBIDITY_PIN);
}

void getClarityPercentage() {
  float voltage = turbidityToVoltage(turbidity);

  clarity = voltage / CLEAN_WATER_VOLTAGE * 100.0f;
}

void printClarityPercentage(float clarity) {
  if (clarity > MAX_CLARITY) {
    lcd.Print_String("ERROR", 0, 45);
  } else {
    String output = "Clarity: " + String(clarity) + '%';
    lcd.Print_String(output, 0, 45);
  }
}

void getPhVoltage(){
    phVoltage = analogRead(PH_PIN) / 1024.0 * 5000;  // read the phVoltage
}

void getPh(){
    phValue = ph.readPH(phVoltage, TEMP);  // convert phVoltage to pH with temperature compensation
}

void printPh(){
  String output = "pH: " + String(phValue);
  lcd.Print_String(output, 0, 90);
}

void getTemp(){
  tempSensor.requestTemperatures();
  tempValue = tempSensor.getTempCByIndex(0);
}

void printTemp(){
  String output = "C: " + String(tempValue);
  lcd.Print_String(output, 0, 135);
}