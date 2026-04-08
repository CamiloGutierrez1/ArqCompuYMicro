// ===== PINES =====
#define ENA 9    // PWM velocidad → EN1 del L293D
#define IN1 8    // Dirección 1  → IN1 del L293D
#define IN2 7    // Dirección 2  → IN2 del L293D

#define BTN_STOP 2   // Pulsador parada    (interrupción)
#define BTN_DIR  3   // Pulsador dirección (interrupción)

#define LED_STOP 4   // LED estado parada
#define LED_DIR  5   // LED estado dirección
#define LED_VEL  6   // LED intensidad = velocidad (PWM)

#define POT A0       // Potenciómetro

// ===== VARIABLES GLOBALES =====
volatile bool motorDetenido = false;
volatile bool direccion = true;  // true = adelante, false = atrás

// ===== INTERRUPCIONES =====
void ISR_stop() {
  motorDetenido = !motorDetenido;
  digitalWrite(LED_STOP, motorDetenido ? HIGH : LOW);
}

void ISR_dir() {
  if (!motorDetenido) {
    direccion = !direccion;
    digitalWrite(LED_DIR, direccion ? HIGH : LOW);
  }
}

// ===== SETUP =====
void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(BTN_STOP, INPUT_PULLUP);
  pinMode(BTN_DIR,  INPUT_PULLUP);

  pinMode(LED_STOP, OUTPUT);
  pinMode(LED_DIR,  OUTPUT);
  pinMode(LED_VEL,  OUTPUT);

  // Interrupciones en flanco de bajada (botón presionado)
  attachInterrupt(digitalPinToInterrupt(BTN_STOP), ISR_stop, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_DIR),  ISR_dir,  FALLING);
}

// ===== LOOP =====
void loop() {
  int valorPot = analogRead(POT);              // 0 - 1023
  int velocidad = map(valorPot, 0, 1023, 0, 255); // escala a PWM

  // LED de velocidad refleja el valor del potenciómetro
  analogWrite(LED_VEL, velocidad);

  if (motorDetenido) {
    // Motor apagado pero energizado (freno)
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, 0);
  } else {
    // Control de dirección
    digitalWrite(IN1, direccion ? HIGH : LOW);
    digitalWrite(IN2, direccion ? LOW  : HIGH);
    analogWrite(ENA, velocidad);
  }

  delay(50);
}