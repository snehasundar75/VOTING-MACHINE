#include <Wire.h>
#include <hd44780.h>                        // Main hd44780 header
#include <hd44780ioClass/hd44780_I2Cexp.h>  // I2C expander i/o class

hd44780_I2Cexp lcd;  // Declare lcd object: auto-detects I2C address


String partyNames[3] = { "AAP", "KKK", "BJP" };
int votes[3] = { 0, 0, 0 };
int voteSwitches[3] = { 2, 3, 4};
int resultSwitch = 5;
int ledpins[4] = { 8, 9, 10, 11 };
void setup() {
  // Set button pins as inputs
  for (auto i : voteSwitches) pinMode(voteSwitches[i], INPUT);
  pinMode(resultSwitch, INPUT);
  for (auto i : ledpins) pinMode(ledpins[i], OUTPUT);

  // Initialize the LCD
  lcd.begin(16, 2);  // 16 columns and 2 rows LCD
  lcd.print("Press key to vote");
}

void loop() {
  for (auto i : voteSwitches) {
    if (digitalRead(voteSwitches[i]) == HIGH) {
      digitalWrite(ledpins[i], HIGH);
      delay(3000);
      digitalWrite(ledpins[i], LOW);
      votes[i]++;
      showThankYou(partyNames[i]);
      delay(1000);  // Debounce delay
    }
  }

  // Show results when switch4 is pressed
  if (digitalRead(resultSwitch) == HIGH) {
    digitalWrite(ledpins[3], HIGH);
    delay(3000);
    digitalWrite(ledpins[3], LOW);
    showResults();
  }
}

// Function to display thank you message
void showThankYou(const String partyName) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("thank you!");
  lcd.setCursor(0, 1);
  lcd.print("Voted for ");
  lcd.print(partyName);
  delay(5000);
  lcd.clear();
  lcd.print("Press key to vote");
}

// Function to display the voting results
void showResults() {
  lcd.clear();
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
    int maxVote = votes[0];
    int winnerIndex = 0;
    for (int i = 1; i < 3; i++) {
      if (maxVote < votes[i]) {
        maxVote = votes[i];
        winnerIndex = i;
      }
    }
    lcd.print("Congrats ");
    lcd.print(partyNames[winnerIndex]);
    delay(6000);
  }

  delay(1000);  // Pause before showing vote counts

  // Show votes for each party
  lcd.clear();
  lcd.setCursor(0, 0);
  int lineno = 0;
  for (int i = 0 ; i < 3; i++) {
    lcd.print(partyNames[i]);
    lcd.print(votes[i]);
    if (i % 2 == 1) {
      lineno++;
      if (lineno == 2) {
        delay(5000);
        lcd.clear();
        lineno = 0;
      }
      lcd.setCursor(0, lineno);
    }
  }
  delay(5000);  // Display for a few seconds
  lcd.clear();
  lcd.print("Press key to vote");
}