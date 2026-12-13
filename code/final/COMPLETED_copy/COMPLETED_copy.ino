#include <Wire.h>
#include <hd44780.h>                        // Main hd44780 header
#include <hd44780ioClass/hd44780_I2Cexp.h>  // I2C expander i/o class
#include <SPI.h>
#include <MFRC522.h>
#define SS_PIN 10
#define RST_PIN 9
MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance.
hd44780_I2Cexp lcd;  // Declare lcd object: auto-detects I2C address

String partyNames[3] = { "CAN1", "CAN2", "CAN3" };
int votes[3] = { 0, 0, 0 };
int monitor = 8;
int buzzer = 6;
int voteSwitches[3] = { 2, 3, 4 };
int resultSwitch = 5;
int ledpins[4] = { A1, A2, A3 };
int resultpin = 7;
bool monitorActive = false;
bool authorized = false;  // Flag to track authorization status
int count = 0;

void setup() {
  Serial.begin(9600);   // Initiate a serial communication
  SPI.begin();      // Initiate SPI bus
  mfrc522.PCD_Init();   // Initiate MFRC522
  Serial.println("Approximate your card to the reader...");
  Serial.println();
  
  pinMode(monitor, INPUT);
  pinMode(buzzer, OUTPUT);
  
  // Set button pins as inputs
  for (int i = 0; i < 3; i++) {
    pinMode(voteSwitches[i], INPUT);
  }
  pinMode(resultSwitch, INPUT);
  pinMode(resultpin, OUTPUT);
  
  // Set LED pins as outputs
  for (int i = 0; i < 3; i++) {
    pinMode(ledpins[i], OUTPUT);
  }

  // Initialize the LCD
  lcd.begin(16, 2);  // 16 columns and 2 rows LCD
  lcd.print("Press key to vote");
}

void loop() {
  // Check if monitor switch is pressed
  if (digitalRead(monitor) == HIGH && !monitorActive && authorized) {
    monitorActive = true;  // Set flag that monitor is active
    digitalWrite(buzzer, HIGH);
    delay(500);
    digitalWrite(buzzer, LOW);
    lcd.clear();
    lcd.print("Voting enabled");
  }

  // Check for RFID card for authorization
  if (!authorized) {
    checkRFIDAuthorization();  // Call function to check for RFID
  }

  // Only allow voting if monitor is active and access is authorized
  if (monitorActive && authorized) {
    for (int i = 0; i < 3; i++) {
      if (digitalRead(voteSwitches[i]) == HIGH) {
        digitalWrite(ledpins[i], HIGH);
        delay(3000);
        digitalWrite(ledpins[i], LOW);
        votes[i]++;
        monitorActive = false;  // Reset monitor status after a vote
        showThankYou(partyNames[i]);
        delay(1000);  // Debounce delay
        authorized = false;  // Reset authorization flag after a vote
        break;  // Exit loop after registering one vote
      }
    }
  }

  // Show results when the resultSwitch is pressed
  if (digitalRead(resultSwitch) == HIGH) {
    digitalWrite(resultpin, HIGH);  // LED corresponds to the result switch
    delay(3000);
    digitalWrite(resultpin, LOW);
    showResults();
    
    for (int k = 0; k < 3; k++) {
      votes[k] = 0;
    }
  }
}

// Function to display thank you message
void showThankYou(const String partyName) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Thank you!");
  lcd.setCursor(0, 1);
  lcd.print("Voted for ");
  lcd.print(partyName);
  delay(5000);
  lcd.clear();
  lcd.print("Press key to vote");
}

void showResults() {
  lcd.clear();
  
  // Check if all votes are equal (it's a tie)
  bool allEqual = true;
  for (int i = 1; i < 3; i++) {
    if (votes[i] != votes[i - 1]) {
      allEqual = false;
      break;
    }
  }

  lcd.setCursor(0, 0);

  if (allEqual) {
    lcd.print("It's a tie!");
  } else {
    // Find the highest vote count
    int maxVote = votes[0];
    int numTied = 1;
    int winnerIndex = 0;
    
    // Iterate to find the max votes and check for ties
    for (int i = 1; i < 3; i++) {
      if (votes[i] > maxVote) {
        maxVote = votes[i];
        winnerIndex = i;
        numTied = 1;  // Reset tie counter since we found a new maximum
      } else if (votes[i] == maxVote) {
        numTied++;  // Increment tie counter if another party has the same max votes
      }
    }

    // Check for tie situation
    if (numTied > 1) {
      lcd.print("It's a tie!");
    } else {
      // If there's a clear winner
      lcd.print("Congrats ");
      lcd.print(partyNames[winnerIndex]);
    }
  }

  delay(6000);  // Pause for displaying results

  // Display individual party votes
  lcd.clear();
  for (int i = 0; i < 3; i++) {
    lcd.setCursor(0, i);  // Set cursor to the start of the line
    lcd.print(partyNames[i]);
    lcd.print(": ");
    lcd.print(votes[i]);  // Display votes for each party
    delay(3000);  // Pause for displaying each party's votes
  }

  delay(5000);  // Delay before returning to voting screen
  lcd.clear();
  lcd.print("Press key to vote");
}

// Function to check RFID authorization
void checkRFIDAuthorization() {
  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // Select one of the cards
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // Show UID on serial monitor
  Serial.print("UID tag: ");
  String content = "";
  byte letter;
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " "));
    content.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  Serial.println();
  content.toUpperCase();

  // Compare UID for authorization
  if (content.substring(1) == "63 65 D3 C9") {  // Change to your RFID UID
    Serial.println("Authorized access");
    lcd.clear();
    lcd.print("Authorized access");
    authorized = true;  // Grant access
    delay(1000);
  } else {
    Serial.println("Access denied");
    lcd.clear();
    lcd.print("Access denied");
    delay(1000);
  }
}
