#include <Wire.h>
#include <hd44780.h>                        // Main hd44780 header
#include <hd44780ioClass/hd44780_I2Cexp.h>  // I2C expander i/o class

hd44780_I2Cexp lcd;  // Declare lcd object: auto-detects I2C address

String partyNames[3] = { "AAP", "KKK", "BJP" };
int votes[3] = { 0, 0, 0 };
int monitor = 12;
int buzzer = 6;
int voteSwitches[3] = { 2, 3, 4 };
int resultSwitch = 5;
int ledpins[4] = { 8, 9, 10, 11 };

bool monitorActive = false;  // Monitor activation flag
bool hasVoted = false;       // Ensures single vote per monitor activation

unsigned long debounceDelay = 50;  // Debounce delay in milliseconds
unsigned long lastMonitorPress = 0;
unsigned long lastVotePress = 0;

void setup() {
  pinMode(monitor, INPUT);
  pinMode(buzzer, OUTPUT);

  // Set button pins as inputs
  for (int i = 0; i < 3; i++) {
    pinMode(voteSwitches[i], INPUT);
  }
  pinMode(resultSwitch, INPUT);

  // Set LED pins as outputs
  for (int i = 0; i < 4; i++) {
    pinMode(ledpins[i], OUTPUT);
  }

  // Initialize the LCD
  lcd.begin(16, 2);  // 16 columns and 2 rows LCD
  lcd.print("Press monitor to vote");
}

void loop() {
  unsigned long currentMillis = millis();

  // Monitor button press with debounce
  if (digitalRead(monitor) == HIGH && (currentMillis - lastMonitorPress > debounceDelay)) {
    lastMonitorPress = currentMillis;

    if (!monitorActive) {
      monitorActive = true;   // Enable voting
      hasVoted = false;       // Allow voting when monitor is pressed
      digitalWrite(buzzer, HIGH);
      delay(500);
      digitalWrite(buzzer, LOW);
      lcd.clear();
      lcd.print("Voting enabled");
    }
  }

  // Allow voting only if monitor is active and no vote has been cast
  if (monitorActive && !hasVoted) {
    for (int i = 0; i < 3; i++) {
      if (digitalRead(voteSwitches[i]) == HIGH && (currentMillis - lastVotePress > debounceDelay)) {
        lastVotePress = currentMillis;
        
        digitalWrite(ledpins[i], HIGH);
        delay(3000);
        digitalWrite(ledpins[i], LOW);
        votes[i]++;                 // Increment the vote for the chosen party
        hasVoted = true;             // Mark that a vote has been cast
        monitorActive = false;       // Disable monitor after one vote
        showThankYou(partyNames[i]); // Display thank-you message
        delay(1000);                 // Debounce delay
        break;                       // Exit the loop after registering one vote
      }
    }
  }

  // Show results when the resultSwitch is pressed
  if (digitalRead(resultSwitch) == HIGH && (currentMillis - lastMonitorPress > debounceDelay)) {
    lastMonitorPress = currentMillis;

    digitalWrite(ledpins[3], HIGH);  // LED 3 corresponds to the result switch
    delay(3000);
    digitalWrite(ledpins[3], LOW);
    showResults();                   // Display the voting results
    
    // Reset votes after displaying the results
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
  lcd.print("Press monitor to vote");
}

// Function to display the voting results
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
