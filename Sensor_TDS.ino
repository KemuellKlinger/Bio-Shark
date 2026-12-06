/*
  TESTE INDIVIDUAL - SENSOR TDS (módulo analógico tipo Gravity SEN0244)
  Ligações:
    Saída analógica -> A2
    VCC -> 5V
    GND -> GND

  Teste prático:
    - Água destilada/filtrada: valor bem baixo (0 a ~50 ppm)
    - Água da torneira: algumas dezenas a centenas de ppm
    - Dissolva uma pitada de sal: o valor deve subir

  ATENÇÃO: este tipo de sensor mede só de 0 a ~1000 ppm.
  Água de manguezal (salobra/salgada) passa muito disso, então o valor
  vai "estourar". Veja as observações na conversa.
*/

const int PIN_TDS = A2;
const float VREF = 5.0;
const int N_AMOSTRAS = 30;

// Quando tiver o sensor de temperatura, atualize esta variável
float temperaturaC = 25.0;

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

float tensaoParaTDS(float v, float tempC) {
  // compensação de temperatura (referência: 25 °C)
  float coef = 1.0 + 0.02 * (tempC - 25.0);
  float vComp = v / coef;
  // polinômio do fabricante
  float tds = (133.42 * vComp * vComp * vComp
               - 255.86 * vComp * vComp
               + 857.39 * vComp) * 0.5;
  return tds;
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("=== Teste do sensor TDS ==="));
}

void loop() {
  float v = lerTensao(PIN_TDS);
  float tds = tensaoParaTDS(v, temperaturaC);

  Serial.print(F("Tensao: "));
  Serial.print(v, 3);
  Serial.print(F(" V  |  TDS: "));
  Serial.print(tds, 0);
  Serial.println(F(" ppm"));

  delay(1000);
}