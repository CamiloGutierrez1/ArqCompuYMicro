#include <avr/interrupt.h>

// ===== VARIABLES GLOBALES =====
volatile bool motorDetenido = false;
volatile bool direccion = true;

// =============================================
// FUNCIONES DE BAJO NIVEL
// =============================================

void configurarPines() {
  // Puerto D: D4(LED_STOP), D5(LED_VEL), D6(LED_DIR), D7(IN2) → OUTPUT
  // D2(BTN_STOP), D3(BTN_DIR) → INPUT (pull-up activado después)
  DDRD |=  (1 << 4) | (1 << 5) | (1 << 6) | (1 << 7); // outputs
  DDRD &= ~((1 << 2) | (1 << 3));                       // inputs

  // Activar pull-up interno en D2 y D3
  PORTD |= (1 << 2) | (1 << 3);

  // Puerto B: D8(IN1), D9(ENA) → OUTPUT
  DDRB |= (1 << 0) | (1 << 1);
}

// =============================================
// ADC - Leer potenciómetro en A0
// =============================================
void configurarADC() {
  ADMUX  = (1 << REFS0);         // Referencia = 5V, canal A0
  ADCSRA = (1 << ADEN)           // Habilitar ADC
          | (1 << ADPS2)         // Prescaler = 64
          | (1 << ADPS1);        // → frecuencia ADC ~125kHz
}

uint16_t leerADC() {
  ADCSRA |= (1 << ADSC);         // Iniciar conversión
  while (ADCSRA & (1 << ADSC));  // Esperar que termine
  return ADC;                    // Retorna valor 0-1023
}

// =============================================
// PWM - Timer0 para D5 y D6 / Timer1 para D9
// =============================================
void configurarPWM() {
  // Timer0 → controla D5 (OC0B) y D6 (OC0A) - Fast PWM
  TCCR0A = (1 << COM0A1) | (1 << COM0B1) // PWM no invertido en OC0A y OC0B
          | (1 << WGM01)  | (1 << WGM00); // Fast PWM
  TCCR0B = (1 << CS01) | (1 << CS00);    // Prescaler = 64

  // Timer1 → controla D9 (OC1A) - Fast PWM 8 bits
  TCCR1A = (1 << COM1A1)                 // PWM no invertido en OC1A
          | (1 << WGM10);                // Fast PWM 8 bits
  TCCR1B = (1 << WGM12)                 // Fast PWM 8 bits
          | (1 << CS11) | (1 << CS10);  // Prescaler = 64
}

void setPWM_ENA(uint8_t valor) {
  OCR1A = valor;   // D9 - velocidad motor
}

void setPWM_LED_VEL(uint8_t valor) {
  OCR0B = valor;   // D5 - brillo LED velocidad
}

// =============================================
// INTERRUPCIONES EXTERNAS - INT0 (D2), INT1 (D3)
// =============================================
void configurarInterrupciones() {
  // Flanco de bajada en INT0 (D2) e INT1 (D3)
  EICRA |= (1 << ISC01) | (1 << ISC11); // flanco bajada INT0 e INT1
  EICRA &= ~((1 << ISC00) | (1 << ISC10));
  EIMSK |= (1 << INT0) | (1 << INT1);   // habilitar INT0 e INT1
  sei();                                  // habilitar interrupciones globales
}

// ISR pulsador STOP (D2)
ISR(INT0_vect) {
  motorDetenido = !motorDetenido;
  if (motorDetenido)
    PORTD |= (1 << 4);   // LED_STOP HIGH
  else
    PORTD &= ~(1 << 4);  // LED_STOP LOW
}

// ISR pulsador DIR (D3)
ISR(INT1_vect) {
  if (!motorDetenido) {
    direccion = !direccion;
    if (direccion)
      PORTD |= (1 << 6);   // LED_DIR HIGH
    else
      PORTD &= ~(1 << 6);  // LED_DIR LOW
  }
}

// =============================================
// SETUP Y LOOP
// =============================================
void setup() {
  configurarPines();
  configurarADC();
  configurarPWM();
  configurarInterrupciones();
}

void loop() {
  uint16_t valorPot = leerADC();
  uint8_t velocidad = valorPot >> 2;  // 0-1023 → 0-255 (división por 4)

  // LED velocidad refleja potenciómetro
  setPWM_LED_VEL(velocidad);

  if (motorDetenido) {
    // Freno: IN1=HIGH, IN2=HIGH, ENA=0
    PORTB |=  (1 << 0);  // IN1 HIGH (D8)
    PORTD |=  (1 << 7);  // IN2 HIGH (D7)
    setPWM_ENA(0);
  } else {
    if (direccion) {
      // Adelante: IN1=HIGH, IN2=LOW
      PORTB |=  (1 << 0);  // IN1 HIGH
      PORTD &= ~(1 << 7);  // IN2 LOW
    } else {
      // Atrás: IN1=LOW, IN2=HIGH
      PORTB &= ~(1 << 0);  // IN1 LOW
      PORTD |=  (1 << 7);  // IN2 HIGH
    }
    setPWM_ENA(velocidad);
  }

  // Delay manual ~50ms sin usar delay()
  // Timer ya corre solo, pequeña pausa con loop
  for (volatile uint16_t i = 0; i < 10000; i++);
}