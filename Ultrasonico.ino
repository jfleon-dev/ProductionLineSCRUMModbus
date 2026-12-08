// Pines del sensor ultrasónico
const int TRIG_PIN = 9;
const int ECHO_PIN = 8;

// Pines del módulo L298N (Motor DC)
const int IN1 = 2;
const int IN2 = 4;
const int ENA = 3; // Pin PWM para velocidad

// Parámetros configurables
const int VELOCIDAD_MOTOR = 100;          // Rango de 0 a 255
const unsigned long TIEMPO_IDA = 400;    // 1 segundo avanzando (en milisegundos)
const unsigned long TIEMPO_REGRESO = 327; // 1 segundo regresando (en milisegundos)

// Estados del ciclo del motor
enum EstadoMotor { DETENIDO, AVANZANDO, REGRESANDO };
EstadoMotor estadoActual = DETENIDO;

unsigned long tiempoInicioMotor = 0;
unsigned long ultimaMedicion = 0;

void setup() {
  Serial.begin(9600);
  Serial.setTimeout(10);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);

  detenerMotor();
}

void avanzarMotor(int velocidad) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, velocidad);
}

void regresarMotor(int velocidad) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, velocidad);
}

void detenerMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
  estadoActual = DETENIDO;
}

void actualizarMotor() {
  unsigned long ahora = millis();

  if (estadoActual == AVANZANDO && (ahora - tiempoInicioMotor >= TIEMPO_IDA)) {
    // Terminó el segundo de ida: invierte el giro para regresar
    estadoActual = REGRESANDO;
    tiempoInicioMotor = ahora;
    regresarMotor(VELOCIDAD_MOTOR);
  } 
  else if (estadoActual == REGRESANDO && (ahora - tiempoInicioMotor >= TIEMPO_REGRESO)) {
    // Terminó el segundo de regreso: se detiene por completo
    detenerMotor();
  }
}

void revisarSerial() {
  if (Serial.available() > 0) {
    String dato = Serial.readStringUntil('\n');
    dato.trim();
    dato.toUpperCase();

    if ((dato == "1" || dato == "ON") && estadoActual == DETENIDO) {
      estadoActual = AVANZANDO;
      tiempoInicioMotor = millis();
      avanzarMotor(VELOCIDAD_MOTOR);
    } else if (dato == "0" || dato == "OFF") {
      detenerMotor(); // Detención manual inmediata si lo necesitas
    }
  }
}

void loop() {
  revisarSerial();
  actualizarMotor();

  // Lectura independiente del ultrasónico cada 400 ms
  if (millis() - ultimaMedicion >= 400) {
    ultimaMedicion = millis();

    long sumaDuracion = 0;
    int lecturasValidas = 0;

    for (int i = 0; i < 5; i++) {
      digitalWrite(TRIG_PIN, LOW);
      delayMicroseconds(2);
      digitalWrite(TRIG_PIN, HIGH);
      delayMicroseconds(10);
      digitalWrite(TRIG_PIN, LOW);

      long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
      if (duracion > 0) {
        sumaDuracion += duracion;
        lecturasValidas++;
      }

      // Mantiene preciso el conteo de 1 segundo mientras mide
      revisarSerial();
      actualizarMotor();
      delay(30);
    }

    if (lecturasValidas > 0) {
      float promedioDuracion = (float)sumaDuracion / lecturasValidas;
      float distanciaReal = promedioDuracion * 0.0343 / 2.0;

      if (distanciaReal >= 2.0 && distanciaReal <= 400.0) {
        Serial.println(distanciaReal, 2);
      }
    }
  }
}