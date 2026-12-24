// Include libraries
#include <WiFi.h>
#include "thingProperties.h"
#include <ESP_Mail_Client.h>
#include "secrets.h"

// Relay and switch pins
#define RelayPin1 5
#define RelayPin2 18
#define RelayPin3 19
#define RelayPin4 21
#define wifiLed 2
// Assumed correction of malformed original definitions; verify wiring.
#define SwitchPin1 13
#define SwitchPin2 12
#define SwitchPin3 14
#define SwitchPin4 27
#define CurrentSensorPin 34

int toggleState_1 = 0;
int toggleState_2 = 0;
int toggleState_3 = 0;
int toggleState_4 = 0;
bool alertSent = false;
unsigned long timer_Start = 0;
bool timerRunning = false;
bool lastButton1State = HIGH;
bool lastButton2State = HIGH;
bool lastButton3State = HIGH;
bool lastButton4State = HIGH;
float power = 0;
// powerConsumption is supplied by the Arduino IoT Cloud thingProperties.h.

SMTPSession smtp;
ESP_Mail_Session session;
SMTP_Message message;

void setup() {
  Serial.begin(115200);
  delay(1500);
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  pinMode(RelayPin1, OUTPUT);
  pinMode(RelayPin2, OUTPUT);
  pinMode(RelayPin3, OUTPUT);
  pinMode(RelayPin4, OUTPUT);
  pinMode(wifiLed, OUTPUT);
  pinMode(SwitchPin1, INPUT_PULLUP);
  pinMode(SwitchPin2, INPUT_PULLUP);
  pinMode(SwitchPin3, INPUT_PULLUP);
  pinMode(SwitchPin4, INPUT_PULLUP);

  digitalWrite(RelayPin1, HIGH);
  digitalWrite(RelayPin2, HIGH);
  digitalWrite(RelayPin3, HIGH);
  digitalWrite(RelayPin4, HIGH);
  digitalWrite(wifiLed, HIGH);
}

void loop() {
  ArduinoCloud.update();
  manual_control();

  if (WiFi.status() != WL_CONNECTED) digitalWrite(wifiLed, HIGH);
  else digitalWrite(wifiLed, LOW);

  readCurrentSensor();

  if (switch1 == 1 && power < 2.0 && !alertSent) {
    Serial.println("FUSED BULB DETECTED - SENDING MAIL");
    sendAlertEmail("Bulb Fused Alert", "Bulb on Switch 1 is ON but not drawing current. It may be fused.");
    alertSent = true;
  } else if (switch1 == 0) {
    alertSent = false;
  }

  if (switch2 && !timerRunning) {
    timer_Start = millis();
    timerRunning = true;
  }

  if (timerRunning && (millis() - timer_Start >= switch2_timer_min * 60000)) {
    switch2 = false;
    onSwitch2Change();
    timerRunning = false;
    sendAlertEmail("Timer Ended", "Switch 2 timer has completed. Bulb is turned off.");
  }

  ArduinoCloud.update();
  delay(10);
}

void readCurrentSensor() {
  int analogValue = analogRead(CurrentSensorPin);
  float voltage = (analogValue * 3.3) / 4095.0;
  float current = (voltage - 2.5) / 0.185;
  if (abs(current) < 0.05) current = 0.0;
  power = abs(current * 230.0);
  powerConsumption = power;

  Serial.print("Analog: "); Serial.print(analogValue);
  Serial.print(" | Voltage: "); Serial.print(voltage);
  Serial.print(" | Current: "); Serial.print(current);
  Serial.print(" | Power: "); Serial.println(power);
}

void manual_control() {
  bool currentButton1State = digitalRead(SwitchPin1);
  if (lastButton1State == HIGH && currentButton1State == LOW) {
    toggleState_1 = !toggleState_1;
    switch1 = toggleState_1;
    onSwitch1Change();
  }
  lastButton1State = currentButton1State;

  bool currentButton2State = digitalRead(SwitchPin2);
  if (lastButton2State == HIGH && currentButton2State == LOW) {
    toggleState_2 = !toggleState_2;
    switch2 = toggleState_2;
    onSwitch2Change();
  }
  lastButton2State = currentButton2State;

  bool currentButton3State = digitalRead(SwitchPin3);
  if (lastButton3State == HIGH && currentButton3State == LOW) {
    toggleState_3 = !toggleState_3;
    switch3 = toggleState_3;
    onSwitch3Change();
  }
  lastButton3State = currentButton3State;

  bool currentButton4State = digitalRead(SwitchPin4);
  if (lastButton4State == HIGH && currentButton4State == LOW) {
    toggleState_4 = !toggleState_4;
    switch4 = toggleState_4;
    onSwitch4Change();
  }
  lastButton4State = currentButton4State;
}

void onSwitch1Change() {
  digitalWrite(RelayPin1, switch1 ? LOW : HIGH);
  toggleState_1 = switch1;
  Serial.println(switch1 ? "Switch 1 ON" : "Switch 1 OFF");
}

void onSwitch2Change() {
  digitalWrite(RelayPin2, switch2 ? LOW : HIGH);
  toggleState_2 = switch2;
  Serial.println(switch2 ? "Switch 2 ON" : "Switch 2 OFF");
}

void onSwitch3Change() {
  digitalWrite(RelayPin3, switch3 ? LOW : HIGH);
  toggleState_3 = switch3;
  Serial.println(switch3 ? "Switch 3 ON" : "Switch 3 OFF");
}

void onSwitch4Change() {
  digitalWrite(RelayPin4, switch4 ? LOW : HIGH);
  toggleState_4 = switch4;
  Serial.println(switch4 ? "Switch 4 ON" : "Switch 4 OFF");
}

void onSwitch2TimerMinChange() {
  Serial.print("Timer set for: ");
  Serial.print(switch2_timer_min);
  Serial.println(" minutes");
}

void sendAlertEmail(String subject, String body) {
  session.server.host_name = "smtp.gmail.com";
  session.server.port = 465;
  session.login.email = AUTHOR_EMAIL;
  session.login.password = AUTHOR_PASS;
  session.login.user_domain = "";

  message.clearRecipients();
  message.text.content = "";
  message.text.charSet = "utf-8";
  message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;

  message.sender.name = "ESP32 Smart Switch";
  message.sender.email = AUTHOR_EMAIL;
  message.subject = subject;
  message.addRecipient("User", RECIPIENT_EMAIL);
  message.text.content = body.c_str();

  smtp.debug(1);
  Serial.println("Connecting to mail server...");
  if (!smtp.connect(&session)) {
    Serial.print("Mail server connection failed: ");
    Serial.println(smtp.errorReason());
    return;
  }

  Serial.println("Sending mail...");
  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.print("Email send failed: ");
    Serial.println(smtp.errorReason());
  } else {
    Serial.println("Email sent successfully.");
  }
  smtp.closeSession();
}
