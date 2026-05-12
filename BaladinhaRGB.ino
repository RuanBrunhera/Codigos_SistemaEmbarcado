// =============================================================
//  Poste Inteligente — Arduino Uno
//  LDR + LED RGB + 2 Botões (VERSÃO SIMPLES)
//
//  Ligações:
//  - LDR: 5V → LDR → A0 → 10kΩ → GND
//  - LED RGB (catodo comum):
//      R → pino 9  (via resistor 220Ω)
//      G → pino 10 (via resistor 220Ω)
//      B → pino 11 (via resistor 220Ω)
//      Catodo → GND
//  - Botão 1: pino 2 → botão → GND  (GRADIENTE)
//  - Botão 2: pino 3 → botão → GND  (INSTANTÂNEO)
// =============================================================

// ─── Pinos ───────────────────────────────────────────────────
#define PIN_LDR   A0
#define PIN_R      9   // PWM
#define PIN_G     10   // PWM
#define PIN_B     11   // PWM
#define PIN_BTN1   2   // Botão Gradiente
#define PIN_BTN2   3   // Botão Instantâneo

// ─── Configurações ajustáveis ────────────────────────────────
#define LDR_ESCURO     920   // abaixo disso = escuro (CALIBRADO PARA SUA SALA)
#define GRAD_MS         10   // ms entre cada passo do gradiente
#define GRAD_STEPS     100   // quantos passos por transição
#define INST_MS       1500   // ms entre trocas no modo instantâneo

// ─── Paleta de cores (R, G, B) ──────────────────────────────
const byte N_CORES = 6;
const byte PALETA_R[] = {255, 255, 200,   0,   0, 140};
const byte PALETA_G[] = {  0,  80, 200, 220,   0,   0};
const byte PALETA_B[] = {  0,   0,   0,   0, 255, 255};

// Cores: vermelho, laranja, amarelo, verde, azul, violeta

// ─── Modos de operação ────────────────────────────────────────
#define GRADIENTE    0
#define INSTANTANEO  1

byte modo = GRADIENTE;
bool ledLigado = false;

// ─── Variáveis do modo GRADIENTE ─────────────────────────────
byte  gDe = 0, gPara = 1;
int   gPasso = 0;
unsigned long tGrad = 0;

// ─── Variáveis do modo INSTANTANEO ───────────────────────────
byte  iCor = 0;
unsigned long tInst = 0;

// ─── Estados anteriores dos botões ───────────────────────────
bool b1EstadoAnterior = HIGH;
bool b2EstadoAnterior = HIGH;

// =====================================================================
//  FUNÇÕES AUXILIARES
// =====================================================================

void setRGB(byte r, byte g, byte b) {
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

// Interpolação linear entre duas cores (t = 0.0 a 1.0)
void lerp(byte r1, byte g1, byte b1, byte r2, byte g2, byte b2, float t, byte &rOut, byte &gOut, byte &bOut) {
  rOut = (byte)((int)r1 + ((int)r2 - (int)r1) * t);
  gOut = (byte)((int)g1 + ((int)g2 - (int)g1) * t);
  bOut = (byte)((int)b1 + ((int)b2 - (int)b1) * t);
}

// Reinicia a animação
void resetAnimacao(unsigned long agora) {
  gDe = 0; 
  gPara = 1; 
  gPasso = 0; 
  tGrad = agora;
  iCor = 0; 
  tInst = agora;
}

// =====================================================================
//  LEITURA DOS BOTÕES
// =====================================================================

void lerBotoes(unsigned long agora) {
  // ── Botão 1: muda para GRADIENTE ────────────────────────────
  bool btn1Atual = digitalRead(PIN_BTN1);
  if (btn1Atual == LOW && b1EstadoAnterior == HIGH) {  // borda de descida
    modo = GRADIENTE;
    resetAnimacao(agora);
  }
  b1EstadoAnterior = btn1Atual;

  // ── Botão 2: muda para INSTANTANEO ──────────────────────────
  bool btn2Atual = digitalRead(PIN_BTN2);
  if (btn2Atual == LOW && b2EstadoAnterior == HIGH) {  // borda de descida
    modo = INSTANTANEO;
    resetAnimacao(agora);
  }
  b2EstadoAnterior = btn2Atual;
}

// =====================================================================
//  ANIMAÇÕES
// =====================================================================

// WHILE implícito: Enquanto a animação gradiente estiver rodando
void animGradiente(unsigned long agora) {
  if ((agora - tGrad) < GRAD_MS) return;  // aguarda GRAD_MS ms
  tGrad = agora;

  // Calcula cor interpolada entre gDe e gPara
  float t = (float)gPasso / GRAD_STEPS;
  byte rOut, gOut, bOut;
  lerp(PALETA_R[gDe], PALETA_G[gDe], PALETA_B[gDe],
       PALETA_R[gPara], PALETA_G[gPara], PALETA_B[gPara],
       t, rOut, gOut, bOut);
  setRGB(rOut, gOut, bOut);

  // Incrementa passo (FOR implícito)
  gPasso++;
  if (gPasso > GRAD_STEPS) {
    gPasso = 0;
    gDe   = gPara;
    gPara = (gPara + 1) % N_CORES;  // próxima cor
  }
}

// WHILE implícito: Enquanto a animação instantânea estiver rodando
void animInstantaneo(unsigned long agora) {
  if ((agora - tInst) < INST_MS) return;  // aguarda INST_MS ms
  tInst = agora;

  iCor = (iCor + 1) % N_CORES;  // próxima cor
  setRGB(PALETA_R[iCor], PALETA_G[iCor], PALETA_B[iCor]);
}

// =====================================================================
//  SETUP E LOOP PRINCIPAL
// =====================================================================

void setup() {
  pinMode(PIN_R,    OUTPUT);
  pinMode(PIN_G,    OUTPUT);
  pinMode(PIN_B,    OUTPUT);
  pinMode(PIN_BTN1, INPUT_PULLUP);
  pinMode(PIN_BTN2, INPUT_PULLUP);

  setRGB(0, 0, 0);  // LED apagado no início
  Serial.begin(9600);
}

void loop() {
  unsigned long agora = millis();

  // ── Lê o LDR ─────────────────────────────────────────────────
  int ldrVal = analogRead(PIN_LDR);
  bool escuro = (ldrVal < LDR_ESCURO);

  // Serial para calibrar (pode comentar depois):
  Serial.println(ldrVal);

  // ── Lê os botões ─────────────────────────────────────────────
  lerBotoes(agora);

  // ── WHILE: Enquanto estiver escuro, LED ligado ───────────────
  if (escuro) {
    if (!ledLigado) {
      ledLigado = true;
      resetAnimacao(agora);
    }

    // IF: Executa a animação conforme o modo
    if (modo == GRADIENTE) {
      animGradiente(agora);
    } else if (modo == INSTANTANEO) {
      animInstantaneo(agora);
    }

  } else {
    // Quando há luz, apaga o LED
    if (ledLigado) {
      ledLigado = false;
      setRGB(0, 0, 0);
    }
  }
}