/*
  MONITORAMENTO DE ÁGUA - pH + TURBIDEZ + TDS (Arduino UNO)
  Projeto FLL - manguezais

  Ligações:
    pH        (Po)     -> A0
    Turbidez  (sinal)  -> A1
    TDS       (sinal)  -> A2
    Todos: VCC -> 5V, GND -> GND (GND comum)

  Funcionamento:
    A cada 3 segundos UM sensor é lido (pH -> turbidez -> TDS -> pH ...).
    Assim os sensores não interferem uns nos outros e o código não
    trava com delay(), o que facilita adicionar o SIM800L depois.
    Depois que os 3 foram lidos, imprime o resumo do ciclo completo.
*/

// ---------- Pinos ----------
const int PIN_PH       = A0;
const int PIN_TURBIDEZ = A1;
const int PIN_TDS      = A2;

// ---------- Constantes gerais ----------
const float VREF = 5.0;
const int N_AMOSTRAS = 30;
const unsigned long INTERVALO = 3000;   // 3 s entre leituras

// ---------- Calibração do pH (substitua pelos seus valores) ----------
float V_PH7 = 2.50;   // tensão em solução pH 7.0
float V_PH4 = 3.05;   // tensão em solução pH 4.0

// ---------- Calibração da turbidez ----------
// Tensão medida com o sensor em água LIMPA (use o teste 2 para descobrir)
float V_CLARA = 4.15;

// ---------- Temperatura (fixa até o sensor chegar) ----------
float temperaturaC = 25.0;

// ---------- Variáveis de resultado ----------
float ph = 0, tensaoTurb = 0, turbPct = 0, tds = 0;

// ---------- Controle de tempo ----------
unsigned long ultimaLeitura = 0;
byte etapa = 0;   // 0 = pH, 1 = turbidez, 2 = TDS

// Lê o pino várias vezes, ignora extremos e devolve a tensão média
float lerTensao(int pino) {
  int a[N_AMOSTRAS];
  for (int i = 0; i < N_AMOSTRAS; i++) {
    a[i] = analogRead(pino);
    delay(10);
  }
  for (int i = 1; i < N_AMOSTRAS; i++) {
    int chave = a[i];
    int j = i - 1;
    while (j >= 0 && a[j] > chave) {
      a[j + 1] = a[j];
      j--;
    }
    a[j + 1] = chave;
  }
  long soma = 0;
  for (int i = 5; i < N_AMOSTRAS - 5; i++) soma += a[i];
  float media = soma / (float)(N_AMOSTRAS - 10);
  return media * VREF / 1023.0;
}

float lerPH() {
  float v = lerTensao(PIN_PH);
  float inclinacao = (4.0 - 7.0) / (V_PH4 - V_PH7);
  return 7.0 + inclinacao * (v - V_PH7);
}

// 0% = água limpa (V_CLARA), 100% = tensão zero
float lerTurbidezPct(float &vOut) {
  float v = lerTensao(PIN_TURBIDEZ);
  vOut = v;
  float p = (1.0 - v / V_CLARA) * 100.0;
  return constrain(p, 0.0, 100.0);
}

float lerTDS() {
  float v = lerTensao(PIN_TDS);
  float coef = 1.0 + 0.02 * (temperaturaC - 25.0);
  float vc = v / coef;
  return (133.42 * vc * vc * vc - 255.86 * vc * vc + 857.39 * vc) * 0.5;
}

void imprimirResumo() {
  Serial.println(F("------ CICLO COMPLETO ------"));
  Serial.print(F("pH: "));             Serial.println(ph, 2);
  Serial.print(F("Turbidez (%): "));   Serial.println(turbPct, 1);
  Serial.print(F("TDS (ppm): "));      Serial.println(tds, 0);
  Serial.println(F("----------------------------"));
  // >>> Aqui, no futuro, chamar a função de envio via SIM800L/Adafruit <<<
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("Iniciando monitoramento..."));
  ultimaLeitura = millis();
}

void loop() {
  if (millis() - ultimaLeitura >= INTERVALO) {
    ultimaLeitura = millis();

    switch (etapa) {
      case 0:
        ph = lerPH();
        Serial.print(F("[pH] "));
        Serial.println(ph, 2);
        break;
      case 1:
        turbPct = lerTurbidezPct(tensaoTurb);
        Serial.print(F("[Turbidez] "));
        Serial.print(tensaoTurb, 2);
        Serial.print(F(" V -> "));
        Serial.print(turbPct, 1);
        Serial.println(F(" %"));
        break;
      case 2:
        tds = lerTDS();
        Serial.print(F("[TDS] "));
        Serial.print(tds, 0);
        Serial.println(F(" ppm"));
        imprimirResumo();
        break;
    }

    etapa = (etapa + 1) % 3;
  }
}