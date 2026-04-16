#define ENA 9
#define IN1 8
#define IN2 7
#define BTN_STOP 2
#define BTN_DIR  3
#define BTN_MODE 4    // <<< NUEVO: botón para alternar modo
#define POT A0

bool motorDetenido = false;
bool direccion = true;
bool modoSerial = false;  // <<< NUEVO: false=pot, true=serial

bool estadoAnteriorSTOP = HIGH;
bool estadoAnteriorDIR  = HIGH;
bool estadoAnteriorMODE = HIGH;  // <<< NUEVO

int velocidadSerial = 128;  // <<< NUEVO: valor por defecto

void setup() {
  Serial.begin(9600);  // <<< NUEVO
  
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(BTN_STOP, INPUT_PULLUP);
  pinMode(BTN_DIR,  INPUT_PULLUP);
  pinMode(BTN_MODE, INPUT_PULLUP);  // <<< NUEVO

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 200);
  
  Serial.println("Comandos: 0-255 para velocidad, 'M' para cambiar modo");
}

void loop() {
  // ===== LEER SERIAL =====
  if (Serial.available() > 0) {
    String entrada = Serial.readStringUntil('\n');
    entrada.trim();
    
    if (entrada.equalsIgnoreCase("M")) {
      modoSerial = !modoSerial;
      Serial.print("Modo: ");
      Serial.println(modoSerial ? "SERIAL" : "POTENCIOMETRO");
    } else {
      int valor = entrada.toInt();
      if (valor >= 0 && valor <= 255) {
        velocidadSerial = valor;
        Serial.print("Velocidad serial: ");
        Serial.println(velocidadSerial);
      }
    }
  }

  // ===== LEER BOTONES =====
  bool lecSTOP = digitalRead(BTN_STOP);
  bool lecDIR  = digitalRead(BTN_DIR);
  bool lecMODE = digitalRead(BTN_MODE);  // <<< NUEVO

  if (lecSTOP == LOW && estadoAnteriorSTOP == HIGH) {
    delay(30);
    if (digitalRead(BTN_STOP) == LOW) {
      motorDetenido = !motorDetenido;
    }
  }
  estadoAnteriorSTOP = lecSTOP;

  if (lecDIR == LOW && estadoAnteriorDIR == HIGH) {
    delay(30);
    if (digitalRead(BTN_DIR) == LOW) {
      direccion = !direccion;
    }
  }
  estadoAnteriorDIR = lecDIR;

  // <<< NUEVO: Botón MODE
  if (lecMODE == LOW && estadoAnteriorMODE == HIGH) {
    delay(30);
    if (digitalRead(BTN_MODE) == LOW) {
      modoSerial = !modoSerial;
      Serial.print("Modo: ");
      Serial.println(modoSerial ? "SERIAL" : "POTENCIOMETRO");
    }
  }
  estadoAnteriorMODE = lecMODE;

  // ===== CONTROL MOTOR =====
  int velocidad;
  if (modoSerial) {
    velocidad = velocidadSerial;  // <<< Usa valor serial
  } else {
    velocidad = map(analogRead(POT), 0, 1023, 80, 255);  // <<< Usa pot
  }

  if (motorDetenido) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
  } else {
    digitalWrite(IN1, direccion ? HIGH : LOW);
    digitalWrite(IN2, direccion ? LOW  : HIGH);
    analogWrite(ENA, velocidad);
  }
}