//PINS
const int buttonPin = 8;
const int ultrasonicPin = 6;

const int heartbeatLED = 2;
const int modeLED = 3;
const int alertLED = 4;

const int lightPin = A0;

//VARIABLES
volatile bool buttonFlag = false;
volatile bool timerFlag = false;

bool systemArmed = false;

//TIMER SETUP 
void setupTimer1() {
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;

  OCR1A = 15624; // 1 second
  TCCR1B |= (1 << WGM12);
  TCCR1B |= (1 << CS12) | (1 << CS10);
  TIMSK1 |= (1 << OCIE1A);

  interrupts();
}

// PCI SETUP
void setupPCI() {
  PCICR |= (1 << PCIE0);      // Enable Port B interrupts
  PCMSK0 |= (1 << PCINT0);    // Enable only D8
}

// SETUP
void setup() {
  Serial.begin(9600);

  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(ultrasonicPin, OUTPUT);

  pinMode(heartbeatLED, OUTPUT);
  pinMode(modeLED, OUTPUT);
  pinMode(alertLED, OUTPUT);

  setupPCI();
  setupTimer1();

  Serial.println("System Ready");
}

// TIMER ISR
ISR(TIMER1_COMPA_vect) {
  timerFlag = true;
}

//PCI ISR
ISR(PCINT0_vect) {
  if (digitalRead(buttonPin) == LOW) {
    buttonFlag = true;
  }
}

// MAIN LOOP
void loop() {

  // HEARTBEAT
  if (timerFlag) {
    timerFlag = false;
    digitalWrite(heartbeatLED, !digitalRead(heartbeatLED));
  }

  //BUTTON HANDLING
  static unsigned long lastPress = 0;

  if (buttonFlag) {
    buttonFlag = false;

    if (millis() - lastPress > 300) {
      systemArmed = !systemArmed;
      digitalWrite(modeLED, systemArmed);

      Serial.println("Mode toggled");
      lastPress = millis();
    }
  }

  // SENSOR SECTION 
  if (systemArmed) {

    //LIGHT SENSOR
    int lightValue = analogRead(lightPin);
    bool dark = (lightValue < 100);

    //ULTRASONIC
    pinMode(ultrasonicPin, OUTPUT);
    digitalWrite(ultrasonicPin, LOW);
    delayMicroseconds(2);
    digitalWrite(ultrasonicPin, HIGH);
    delayMicroseconds(5);
    digitalWrite(ultrasonicPin, LOW);

    pinMode(ultrasonicPin, INPUT);
    long duration = pulseIn(ultrasonicPin, HIGH, 20000);
    int distance = duration * 0.034 / 2;

    bool objectClose = (distance > 0 && distance < 100);

    Serial.print("Distance: ");
    Serial.println(distance);

    Serial.print("Light: ");
    Serial.println(lightValue);

    // ---- ALERT LOGIC ----
    if (dark || objectClose) {
      digitalWrite(alertLED, HIGH);
    } else {
      digitalWrite(alertLED, LOW);
    }

  } else {
    digitalWrite(alertLED, LOW);
  }

  delay(200);
}