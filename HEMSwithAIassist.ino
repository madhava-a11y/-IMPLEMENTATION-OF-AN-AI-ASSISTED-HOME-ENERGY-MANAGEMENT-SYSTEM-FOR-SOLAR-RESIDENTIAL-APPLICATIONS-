#include <WiFi.h>
#include <ThingSpeak.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define RELAY_HIGH 23
#define RELAY_MED  19
#define RELAY_LOW  18

#define ACS_PIN 35
#define VBAT_PIN 34
#define SOLAR_PIN 32

float sensitivity = 185;     //mV ACS712 5A
float zeroOffset; // = 2.50;       // adjust if needed

float batteryVoltage = 0;
float loadCurrent_mA = 0;
float loadPower = 0;
float acCurrent_mA = 0;
float filteredCurrent = 0;

float solarVoltage = 0;
bool solarAvailable = false;

const char* ssid = "vivo Y28 5G";
const char* password = "12345678";

WiFiClient client;

unsigned long myChannelNumber = 3289190;  //3280906;   // numeric
const char* myWriteAPIKey = "8KFMKWGLWBIWT1IF"; //"N6AX4XYQ8W8YXKTM";

unsigned long previousDisplayTime = 0;
unsigned long previousThingSpeakTime = 0;

const unsigned long displayInterval = 500;
const unsigned long thingSpeakInterval = 20000;

float calibrateACS() {

  long sum = 0;

  for(int i=0;i<4000;i++)
  {
    sum += analogRead(ACS_PIN);
    delay(1);
  }

  float avg = sum / 4000.0;
  float voltage = avg * (3300 / 4095.0);

  return voltage;
}

void setup()
{
  Serial.begin(115200);

  pinMode(RELAY_HIGH, OUTPUT);
  pinMode(RELAY_MED, OUTPUT);
  pinMode(RELAY_LOW, OUTPUT);

  digitalWrite(RELAY_HIGH, HIGH);
  digitalWrite(RELAY_MED, HIGH);
  digitalWrite(RELAY_LOW, HIGH);

  Wire.begin(21,22);

  if(!display.begin(SSD1306_SWITCHCAPVCC,0x3C))
  {
  Serial.println("OLED fail");
  while(true);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);

  display.setCursor(10,15);
  display.print("HEMS with");
  display.setCursor(10,45);
  display.print("AI assist");
  display.display();
  delay(3000);
  display.setTextSize(1);

  WiFi.begin(ssid,password);

  display.clearDisplay();
  display.setCursor(10,20);
  display.print("Connecting WiFi");
  display.display();

  while(WiFi.status()!=WL_CONNECTED)
  {
  delay(500);
  Serial.print(".");
  }

  ThingSpeak.begin(client);

  display.clearDisplay();
  display.setCursor(20,20);
  display.print("WiFi Connected");
  display.display();
  delay(2000);

  zeroOffset = calibrateACS();

  // Set sensitivity for your specific module:
  // 185 mV/A for 5A model
  // 100 mV/A for 20A model
  // 66 mV/A for 30A model

  Serial.print("Zero Offset: ");
  Serial.println(zeroOffset,4);

}

float readBatteryVoltage()
{
  long sum = 0;

  for(int i=0;i<100;i++)
  {
    sum += analogRead(VBAT_PIN);
  }
  float adc = sum/100.0;
  float v = adc * (3.3 / 4095.0);
  float battery = v * 6.39;  //5.7; // correction factor
  return battery;
}

float readSolarVoltage()
{
  long sum = 0;

  for(int i=0;i<100;i++)
  {
    sum += analogRead(SOLAR_PIN);
  }
  float adc = sum/100.0;
  float v = adc * (3.3 / 4095.0);
  float battery = v * 6.39;  //5.7; // correction factor
  return battery;
}

float readCurrent_mA()
{
  long sum = 0;

  for(int i=0;i<100;i++)
  {
    sum += analogRead(ACS_PIN);
  }

  float adc = sum / 100.0;
  float voltage = adc * (3300 / 4095.0);

  sensitivity = 185;
  float current = (voltage - zeroOffset) / sensitivity;

  Serial.print("Current: ");
  Serial.print(current);
  Serial.println(" mA");
  return current * 1000;
}

void controlLoads()
{

  if(batteryVoltage > 12.5)
  {
    digitalWrite(RELAY_HIGH,LOW);
    digitalWrite(RELAY_MED,LOW);
    digitalWrite(RELAY_LOW,LOW);
  }

  else if(batteryVoltage > 11.8)  //12.0
  {
    digitalWrite(RELAY_HIGH,LOW);
    digitalWrite(RELAY_MED,LOW);
    digitalWrite(RELAY_LOW,HIGH);
  }

  else if(batteryVoltage > 11)  //11.5
  {
    digitalWrite(RELAY_HIGH,LOW);
    digitalWrite(RELAY_MED,HIGH);
    digitalWrite(RELAY_LOW,HIGH);
  }

  else
  {
    digitalWrite(RELAY_HIGH,HIGH);
    digitalWrite(RELAY_MED,HIGH);
    digitalWrite(RELAY_LOW,HIGH);
  }

}

void displayDashboard()
{

  display.clearDisplay();

  display.drawRect(0,0,128,64,WHITE);
  display.drawLine(0,22,128,22,WHITE);
  display.drawLine(64,22,64,64,WHITE);

  display.setCursor(4,6);
  display.print("Vbat:");
  display.print(batteryVoltage,1);
  display.print("V");

  display.setCursor(70,6);
  display.print("I:");
  //display.print(loadCurrent_mA,0);
  display.print(acCurrent_mA,0);
  display.print("mA");

  display.setCursor(4,28);
  display.print("Power:");
  display.print(loadPower,1);
  display.print("W");

  int soc = map(batteryVoltage*100,1100,1300,0,100);

  display.setCursor(4,40);
  display.print("SOC:");
  display.print(soc);
  display.print("%");

  display.setCursor(4,52);

  if(solarAvailable)
  {
    display.print("Solar: ON ");
    display.print(solarVoltage,1);
    display.print("V");
  }
  else
  {
    display.print("Solar: OFF");
  }

  display.setCursor(70,28);
  display.print("HIGH:");
  display.print(digitalRead(RELAY_HIGH)==LOW?"ON":"OFF");

  display.setCursor(70,40);
  display.print("MED:");
  display.print(digitalRead(RELAY_MED)==LOW?"ON":"OFF");

  display.setCursor(70,52);
  display.print("LOW:");
  display.print(digitalRead(RELAY_LOW)==LOW?"ON":"OFF");

  display.display();
}

void sendThingSpeak()
{
// Field 1   battery voltage
// Field 2   load power
// Field 3   high priority load
// Field 4   middle priority load
// Field 5   non priority load
// Field 6   inverter current
// Field 7   solar status
// Field 8   backup time
    ThingSpeak.setField(1, batteryVoltage);
    ThingSpeak.setField(2, loadCurrent_mA);
    ThingSpeak.setField(3, loadPower);
    ThingSpeak.setField(4, solarAvailable);
//    ThingSpeak.setField(5, (digitalRead(RELAY_LOW) == LOW) ? 0 : 1);
//    ThingSpeak.setField(6, 0);
//    ThingSpeak.setField(7, powerDemand);
    // ThingSpeak.setField(8, backupTimeHours);
    // ThingSpeak.setField(8, 0);

// ThingSpeak.setField(1,batteryVoltage);
// ThingSpeak.setField(2,loadCurrent_mA);
// ThingSpeak.setField(3,loadPower);

  ThingSpeak.writeFields(myChannelNumber,myWriteAPIKey);
}

void loop()
{

  batteryVoltage = readBatteryVoltage();
  solarVoltage = readSolarVoltage();

  if(solarVoltage > batteryVoltage) //13.5)
    solarAvailable = true;
  else
    solarAvailable = false;

  float rawCurrent = readCurrent_mA();

  /* Moving average filter for stable readings */
  filteredCurrent = (0.95 * filteredCurrent) + (0.05 * rawCurrent);

  loadCurrent_mA = filteredCurrent;

  // loadPower = (batteryVoltage * abs(loadCurrent_mA)) / 1000;

  float inverterEfficiency = 0.85;
  float acVoltage = 216.0;

  float acCurrent = (batteryVoltage * abs(loadCurrent_mA)/1000 * inverterEfficiency) / acVoltage;
  acCurrent_mA = acCurrent * 1000;
  loadPower = batteryVoltage * (abs(loadCurrent_mA) / 1000.0) * inverterEfficiency;

  controlLoads();

  /* Update OLED frequently */
  if (millis() - previousDisplayTime >= displayInterval)
  {
    previousDisplayTime = millis();
    displayDashboard();
  }

  /* Send data to ThingSpeak every 20 seconds */
  if (millis() - previousThingSpeakTime >= thingSpeakInterval)
  {
    previousThingSpeakTime = millis();
    sendThingSpeak();
  }

}