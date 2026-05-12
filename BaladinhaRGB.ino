// =============================================================
//  Poste Inteligente — Arduino Uno
//  LDR + LED RGB + 2 Botões
//
//  Ligações sugeridas:
//  - LDR: 5V → LDR → A0 → 10kΩ → GND   (escuro = valor baixo)
//  - LED RGB (catodo comum):
//      R → pino 9  (via resistor 220Ω)
//      G → pino 10 (via resistor 220Ω)
//      B → pino 11 (via resistor 220Ω)
//      Catodo → GND
//  - Botão 1: pino 2 → botão → GND  (usa INPUT_PULLUP)
//  - Botão 2: pino 3 → botão → GND  (usa INPUT_PULLUP)
// =============================================================

// ─── Pinos ───────────────────────────────────────────────────
#define PIN_LDR   A0
#define PIN_R      9   // PWM
#define PIN_G     10   // PWM
#define PIN_B     11   // PWM
#define PIN_BTN1   2
#define PIN_BTN2   3

// ─── Configurações ajustáveis ────────────────────────────────
#define LDR_ESCURO     400   // abaixo disso = escuro (calibrar!)
#define GRAD_MS         10   // ms entre cada passo do gradiente
#define GRAD_STEPS     100   // quantos passos por transição
#define INST_MS       1500   // ms entre trocas no modo instantâneo
#define FADE_MS          6   // ms entre cada passo do fade
#define DEBOUNCE_MS     50   // ms de debounce dos botões
#define DBL_CLICK_MS   380   // janela para detectar duplo clique (ms)

// ─── Estrutura de cor RGB ─────────────────────────────────────
struct RGB { uint8_t r, g, b; };

// ─── Paleta de cores ─────────────────────────────────────────
const RGB PALETA[] = {
  {255,   0,   0},   // vermelho
  {255,  80,   0},   // laranja
  {200, 200,   0},   // amarelo
  {  0, 220,   0},   // verde
  {  0,   0, 255},   // azul
  {140,   0, 255},   // violeta
};
const byte N_CORES = sizeof(PALETA) / sizeof(PALETA[0]);

// ─── Modos de operação ────────────────────────────────────────
enum Modo { GRADIENTE, INSTANTANEO, FADE };
Modo modo = GRADIENTE;
bool ledLigado = false;

// ─── Variáveis do modo GRADIENTE ─────────────────────────────
byte  gDe = 0, gPara = 1;
int   gPasso = 0;
unsigned long tGrad = 0;

// ─── Variáveis do modo INSTANTANEO ───────────────────────────
byte  iCor = 0;
unsigned long tInst = 0;

// ─── Variáveis do modo FADE ───────────────────────────────────
byte  fCor = 0;
int   fBrilho = 255;   // começa cheio e vai apagando
unsigned long tFade = 0;

// ─── Variáveis do Botão 1 (duplo clique) ─────────────────────
bool  b1RawAnt      = HIGH;
bool  b1Estavel     = HIGH;
unsigned long b1TDebounce = 0;
byte  b1Clicks      = 0;
unsigned long b1TUltimoClick = 0;
bool  b1Aguarda     = false;

// ─── Variáveis do Botão 2 (clique simples) ───────────────────
bool  b2RawAnt      = HIGH;
bool  b2Estavel     = HIGH;
unsigned long b2TDebounce = 0;

// =====================================================================
//  FUNÇÕES AUXILIARES
// =====================================================================

void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

// Interpolação linear entre duas cores (t = 0.0 a 1.0)
RGB lerp(RGB a, RGB b, float t) {
  return {
    (uint8_t)((int)a.r + ((int)b.r - (int)a.r) * t),
    (uint8_t)((int)a.g + ((int)b.g - (int)a.g) * t),
    (uint8_t)((int)a.b + ((int)b.b - (int)a.b) * t)
  };
}

// Reinicia todas as animações do zero
void resetAnimacao(unsigned long agora) {
  gDe = 0; gPara = 1; gPasso = 0; tGrad = agora;
  iCor = 0; tInst = agora;
  fCor = 0; fBrilho = 255; tFade = agora;
}

// =====================================================================
//  LEITURA DOS BOTÕES (não-bloqueante)
// =====================================================================

void lerBotoes(unsigned long agora) {

  // ── Botão 1: detecta clique simples e duplo clique ──────────────
  bool raw1 = digitalRead(PIN_BTN1);

  if (raw1 != b1RawAnt) {          // mudança detectada → reinicia debounce
    b1TDebounce = agora;
  }
  b1RawAnt = raw1;

  if ((agora - b1TDebounce) > DEBOUNCE_MS) {
    if (b1Estavel == HIGH && raw1 == LOW) {   // borda de descida (press)
      b1Estavel = LOW;
      b1Clicks++;
      b1TUltimoClick = agora;
      b1Aguarda = true;
    }
    if (raw1 == HIGH) b1Estavel = HIGH;       // borda de subida (release)
  }

  // Após a janela de duplo clique, decide o que fazer
  if (b1Aguarda && (agora - b1TUltimoClick) > DBL_CLICK_MS) {
    if (b1Clicks == 1) {
      modo = GRADIENTE;
    } else {                        // 2 ou mais cliques = duplo clique
      modo = FADE;
    }
    resetAnimacao(agora);
    b1Clicks  = 0;
    b1Aguarda = false;
  }

  // ── Botão 2: troca para modo instantâneo ────────────────────────
  bool raw2 = digitalRead(PIN_BTN2);

  if (raw2 != b2RawAnt) {
    b2TDebounce = agora;
  }
  b2RawAnt = raw2;

  if ((agora - b2TDebounce) > DEBOUNCE_MS) {
    if (b2Estavel == HIGH && raw2 == LOW) {   // press
      b2Estavel = LOW;
      modo = INSTANTANEO;
      resetAnimacao(agora);
    }
    if (raw2 == HIGH) b2Estavel = HIGH;
  }
}

// =====================================================================
//  ANIMAÇÕES (cada uma executa sem bloquear o loop)
// =====================================================================

void animGradiente(unsigned long agora) {
  if ((agora - tGrad) < GRAD_MS) return;
  tGrad = agora;

  float t = (float)gPasso / GRAD_STEPS;
  RGB c = lerp(PALETA[gDe], PALETA[gPara], t);
  setRGB(c.r, c.g, c.b);

  gPasso++;
  if (gPasso > GRAD_STEPS) {
    gPasso = 0;
    gDe   = gPara;
    gPara = (gPara + 1) % N_CORES;
  }
}

void animInstantaneo(unsigned long agora) {
  if ((agora - tInst) < INST_MS) return;
  tInst = agora;

  iCor = (iCor + 1) % N_CORES;
  setRGB(PALETA[iCor].r, PALETA[iCor].g, PALETA[iCor].b);
}

void animFade(unsigned long agora) {
  if ((agora - tFade) < FADE_MS) return;
  tFade = agora;

  // Aplica cor atual com o brilho atual
  float br = fBrilho / 255.0;
  RGB c = PALETA[fCor];
  setRGB((uint8_t)(c.r * br), (uint8_t)(c.g * br), (uint8_t)(c.b * br));

  fBrilho -= 2;
  if (fBrilho < 0) {
    fBrilho = 255;                        // reinicia brilho cheio
    fCor    = (fCor + 1) % N_CORES;       // avança para próxima cor
  }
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

  setRGB(0, 0, 0);      // garante LED apagado no início
  Serial.begin(9600);
}

void loop() {
  unsigned long agora = millis();

  // ── Lê o LDR ─────────────────────────────────────────────────
  int ldrVal = analogRead(PIN_LDR);
  bool escuro = (ldrVal < LDR_ESCURO);

  // Serial para calibrar o LDR (pode remover depois):
  // Serial.println(ldrVal);

  // ── Lê os botões sempre (independente de luz) ─────────────────
  lerBotoes(agora);

  // ── Controla o LED como poste ─────────────────────────────────
  if (escuro) {
    if (!ledLigado) {
      ledLigado = true;
      resetAnimacao(agora);
      // Aplica cor inicial ao ligar (evita piscar com valor antigo)
      if (modo == INSTANTANEO) setRGB(PALETA[iCor].r, PALETA[iCor].g, PALETA[iCor].b);
    }

    switch (modo) {
      case GRADIENTE:   animGradiente(agora);   break;
      case INSTANTANEO: animInstantaneo(agora); break;
      case FADE:        animFade(agora);        break;
    }

  } else {
    if (ledLigado) {
      ledLigado = false;
      setRGB(0, 0, 0);      // apaga o LED quando há luz
    }
  }
}
