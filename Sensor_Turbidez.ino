/*
  TESTE INDIVIDUAL - SENSOR DE TURBIDEZ (módulo analógico)
  Ligações:
    Saída analógica (sinal) -> A1
    VCC -> 5V
    GND -> GND

  Como calibrar (turbidez RELATIVA à água limpa):
    1) Carregue o código e abra o Monitor Serial (9600 baud)
       com "Nova linha" ativado no envio.
    2) Coloque a ponta do sensor em água LIMPA, longe de luz forte.
    3) Espere a tensão estabilizar e digite  c  no Monitor Serial e envie.
       O código passa a usar essa tensão como "0% de turbidez".
    4) Anote o valor mostrado e coloque em V_CLARA abaixo,
       para não perder a calibração quando o Arduino reiniciar.

  Resultado:
    0%   = tão limpa quanto a água de referência
    100% = sensor totalmente bloqueado (tensão perto de 0 V)
*/

const int PIN_TURBIDEZ = A1;
const float VREF = 5.0;
const int N_AMOSTRAS = 30;

// >>> Substitua pela tensão medida em água limpa <<<
float V_CLARA = 4.15;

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

// 0% = água limpa (V_CLARA), 100% = tensão zero
float turbidezPercentual(float v) {
  float p = (1.0 - v / V_CLARA) * 100.0;
  return constrain(p, 0.0, 100.0);
}

const char* classificar(float p) {
  if (p < 10) return "Limpa";
  if (p < 40) return "Turbidez moderada";
  return "Muito turva";
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("=== Teste do sensor de turbidez ==="));
  Serial.println(F("Sensor em agua limpa -> envie 'c' para calibrar"));
}

void loop() {
  float v = lerTensao(PIN_TURBIDEZ);

  // Comando de calibração pelo Monitor Serial
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'c' || c == 'C') {
      V_CLARA = v;
      Serial.print(F(">>> Calibrado! V_CLARA = "));
      Serial.print(V_CLARA, 3);
      Serial.println(F(" V (copie este valor para o codigo)"));
    }
  }

  float p = turbidezPercentual(v);

  Serial.print(F("Tensao: "));
  Serial.print(v, 3);
  Serial.print(F(" V  |  Turbidez: "));
  Serial.print(p, 1);
  Serial.print(F(" %  |  "));
  Serial.println(classificar(p));

  delay(1000);
}
