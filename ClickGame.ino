// ============================================
//  JOGO DE CLIQUES
//  Quem clicar 10 vezes primeiro ganha!
//
//  Jogador 1 → Botão D2 → LED Azul  (D9)
//  Jogador 2 → Botão D3 → LED Verde (D10)
//  Fim de jogo          → LED Verm. (D11)
// ============================================

const int BTN_J1  = 2;
const int BTN_J2  = 3;
const int LED_AZL = 9;
const int LED_VRD = 10;
const int LED_VRM = 11;

const int CLIQUES_PARA_GANHAR = 10;

int clicks1 = 0;
int clicks2 = 0;
bool gameOver = false;

bool ultimoBtn1 = HIGH;
bool ultimoBtn2 = HIGH;

void setup() {
  pinMode(BTN_J1,  INPUT_PULLUP);
  pinMode(BTN_J2,  INPUT_PULLUP);
  pinMode(LED_AZL, OUTPUT);
  pinMode(LED_VRD, OUTPUT);
  pinMode(LED_VRM, OUTPUT);

  // Pisca os 3 LEDs 3x: jogo pronto!
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_AZL, HIGH);
    digitalWrite(LED_VRD, HIGH);
    digitalWrite(LED_VRM, HIGH);
    delay(250);
    digitalWrite(LED_AZL, LOW);
    digitalWrite(LED_VRD, LOW);
    digitalWrite(LED_VRM, LOW);
    delay(250);
  }
}

void animacaoVencedor(int ledVencedor) {
  for (int i = 0; i < 10; i++) {
    digitalWrite(ledVencedor, HIGH);
    digitalWrite(LED_VRM, HIGH);
    delay(200);
    digitalWrite(ledVencedor, LOW);
    digitalWrite(LED_VRM, LOW);
    delay(150);
  }
  digitalWrite(ledVencedor, HIGH);
  digitalWrite(LED_VRM, HIGH);
}

void loop() {
  if (gameOver) return;

  bool btn1 = digitalRead(BTN_J1);
  bool btn2 = digitalRead(BTN_J2);

  // Jogador 1 clicou
  if (btn1 == LOW && ultimoBtn1 == HIGH) {
    clicks1++;
    digitalWrite(LED_AZL, HIGH);
    delay(80);
    digitalWrite(LED_AZL, LOW);

    if (clicks1 >= CLIQUES_PARA_GANHAR) {
      gameOver = true;
      animacaoVencedor(LED_AZL);
      return;
    }
  }

  // Jogador 2 clicou
  if (btn2 == LOW && ultimoBtn2 == HIGH) {
    clicks2++;
    digitalWrite(LED_VRD, HIGH);
    delay(80);
    digitalWrite(LED_VRD, LOW);

    if (clicks2 >= CLIQUES_PARA_GANHAR) {
      gameOver = true;
      animacaoVencedor(LED_VRD);
      return;
    }
  }

  ultimoBtn1 = btn1;
  ultimoBtn2 = btn2;

  delay(15);
}