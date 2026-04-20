const int pinoSensor = 27;     

// Números baseados em teste de recipientes:
const float pulsosPorLitro = 6740.0; 
const float fatorVazao = 112.33; // (6740 divido por 60 segundos)

volatile unsigned long contadorPulsos = 0;
unsigned long totalGeralPulsos = 0;
unsigned long tempoAnterior = 0;

volatile unsigned long ultimoTempoPulso = 0;

// Função de interrupção com FILTRO DE VELOCIDADE (Debounce)
void IRAM_ATTR icr_sensor() {
  unsigned long tempoAtual = micros();
  // Ignora pulsos mais rápidos que 2 milissegundos
  if (tempoAtual - ultimoTempoPulso > 2000) { 
    contadorPulsos++;
    ultimoTempoPulso = tempoAtual;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(pinoSensor, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pinoSensor), icr_sensor, RISING);

  Serial.println("\n--- SISTEMA DE VAZÃO CALIBRADO E ATIVO ---");
}

void loop() {
  if (millis() - tempoAnterior >= 1000) {
    
    noInterrupts();
    unsigned long pulsosNoSegundo = contadorPulsos;
    contadorPulsos = 0;
    interrupts();

    // --- FILTRO DE ZONA MORTA (DEADBAND) ---
    // Se o sensor leu menos de 3 pulsos em 1 segundo, é ruído/gota. Ignoramos.
    if (pulsosNoSegundo < 3) {
      pulsosNoSegundo = 0;
    }

    totalGeralPulsos += pulsosNoSegundo;

    float vazaoLmin = pulsosNoSegundo / fatorVazao;
    float volumeTotalL = totalGeralPulsos / pulsosPorLitro;

    Serial.print("Vazão: ");
    Serial.print(vazaoLmin, 2);
    Serial.print(" L/min | ");
    
    Serial.print("Volume: ");
    Serial.print(volumeTotalL, 3);
    Serial.print(" L | ");
    
    Serial.print("PULSOS TOTAIS: ");
    Serial.println(totalGeralPulsos); 

    tempoAnterior = millis();
  }
}