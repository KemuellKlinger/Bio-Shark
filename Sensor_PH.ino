/*
  TESTE INDIVIDUAL - SENSOR DE pH (módulo tipo PH-4502C)
  Ligações:
    Po (saída analógica) -> A0
    VCC -> 5V
    GND -> GND

  ETAPA 1 - Ajuste do offset (só no módulo PH-4502C, uma vez)
    - Curto-circuite o centro e a parte externa do conector BNC
      com um fio (sem a sonda ligada).
    - Gire o trimpot que fica PERTO do BNC até a tensão mostrada
      ficar em torno de 2.50 V.
    - Remova o fio e ligue a sonda.

  ETAPA 2 - Calibração de 2 pontos (Monitor Serial 9600, "Nova linha" ativado)
    1) Enxágue a sonda com água destilada e seque de leve (sem esfregar).
    2) Mergulhe na solução pH 7.0, espere 1 a 2 minutos até a tensão
       estabilizar, digite  7  e envie.
    3) Enxágue de novo, mergulhe na solução pH 4.0, espere estabilizar,
       digite  4  e envie.
    4) Copie os valores V_PH7 e V_PH4 mostrados para as linhas abaixo,
       para não perder a calibração ao reiniciar o Arduino.
*/

const int PIN_PH = A0;
const float VREF = 5.0;

// >>> Substitua pelos valores obtidos na calibração <<<
float V_PH7 = 2.50;   // tensão com a sonda em pH 7.0
float V_PH4 = 3.05;   // tensão com a sonda em pH 4.0

const int N_AMOSTRAS = 30;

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

bool calibracaoValida() {
  // pH 4 e pH 7 precisam dar tensões bem diferentes
  return fabs(V_PH4 - V_PH7) >= 0.2;
}

float tensaoParaPH(float v) {
  float inclinacao = (4.0 - 7.0) / (V_PH4 - V_PH7);   // pH por volt
  return 7.0 + inclinacao * (v - V_PH7);
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("=== Teste do sensor de pH ==="));
  Serial.println(F("Em pH 7.0 envie '7'  |  em pH 4.0 envie '4'"));
}

void loop() {
  float v = lerTensao(PIN_PH);

  // Comandos de calibração pelo Monitor Serial
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '7') {
      V_PH7 = v;
      Serial.print(F(">>> V_PH7 = "));
      Serial.print(V_PH7, 3);
      Serial.println(F(" V"));
    } else if (c == '4') {
      V_PH4 = v;
      Serial.print(F(">>> V_PH4 = "));
      Serial.print(V_PH4, 3);
      Serial.println(F(" V"));
    }
  }

  Serial.print(F("Tensao: "));
  Serial.print(v, 3);

  if (calibracaoValida()) {
    float ph = tensaoParaPH(v);
    Serial.print(F(" V  |  pH: "));
    Serial.println(ph, 2);
  } else {
    Serial.println(F(" V  |  calibracao invalida (V_PH4 e V_PH7 muito proximos)"));
  }

  delay(1000);
}
