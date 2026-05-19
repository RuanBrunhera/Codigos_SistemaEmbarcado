// Pinos dos Botões
const int botaoA = 2;
const int botaoB = 3;

// Pinos do LED RGB
const int pinoRGBVermelho = 5;
const int pinoRGBAzul = 6;
const int pinoRGBVerde = 7; 

// Pinos dos LEDs indicadores
const int ledErroVermelho = 8;
const int ledSucessoVerde = 9;

// Pino do Sensor de Luz
const int pinoLDR = A0;

// Configuração da Senha (1 = Botão A, 2 = Botão B)
// Senha atual: A -> A -> B -> A
const int senhaCorreta[4] = {1, 1, 2, 1};
int senhaInserida[4] = {0, 0, 0, 0};
int cliques = 0;

int limiteEscuro = 0;
bool alarmeDisparado = false;
bool sistemaDesarmado = false;
bool bloqueadoPorErro = false;

void setup() {
  pinMode(botaoA, INPUT_PULLUP);
  pinMode(botaoB, INPUT_PULLUP);
  
  pinMode(pinoRGBVermelho, OUTPUT);
  pinMode(pinoRGBAzul, OUTPUT);
  pinMode(pinoRGBVerde, OUTPUT);
  pinMode(ledErroVermelho, OUTPUT);
  pinMode(ledSucessoVerde, OUTPUT);
  
  delay(500);
  limiteEscuro = analogRead(pinoLDR) + 350; 
}

void loop() {
  int luzAtual = analogRead(pinoLDR);

  // 1. Monitora se a gaveta abriu
  if (luzAtual > limiteEscuro && !alarmeDisparado && !sistemaDesarmado) {
    alarmeDisparado = true;
  }

  // 2. Se o alarme estiver tocando e não estiver travado na tela de erro
  if (alarmeDisparado && !sistemaDesarmado && !bloqueadoPorErro) {
    
    // Efeito Giroflex normal (Vermelho e Azul alternando)
    digitalWrite(pinoRGBVermelho, HIGH); digitalWrite(pinoRGBAzul, LOW); delay(60);
    digitalWrite(pinoRGBVermelho, LOW); digitalWrite(pinoRGBAzul, HIGH); delay(60);

    // Monitora Botão A (Dica: Segure por quase meio segundo para garantir que o Arduino leia)
    if (digitalRead(botaoA) == LOW) {
      delay(50);
      if (digitalRead(botaoA) == LOW) {
        // Dá um feedback piscando VERDE no RGB para indicar "Clique do Botão A registrado"
        piscarFeedbackRGB(0, 0, HIGH); 
        registrarClique(1);
        while(digitalRead(botaoA) == LOW); // Aguarda soltar
      }
    }
    
    // Monitora Botão B
    if (digitalRead(botaoB) == LOW) {
      delay(50);
      if (digitalRead(botaoB) == LOW) {
        // Dá um feedback piscando AZUL no RGB para indicar "Clique do Botão B registrado"
        piscarFeedbackRGB(LOW, HIGH, LOW); 
        registrarClique(2);
        while(digitalRead(botaoB) == LOW); // Aguarda soltar
      }
    }
  }
}

// Função rápida para piscar o RGB quando um botão for pressionado
void piscarFeedbackRGB(int r, int b, int g) {
  digitalWrite(pinoRGBVermelho, r);
  digitalWrite(pinoRGBAzul, b);
  digitalWrite(pinoRGBVerde, g);
  delay(200);
  digitalWrite(pinoRGBVermelho, LOW);
  digitalWrite(pinoRGBAzul, LOW);
  digitalWrite(pinoRGBVerde, LOW);
}

void registrarClique(int botaoPressionado) {
  senhaInserida[cliques] = botaoPressionado;
  cliques++;

  if (cliques == 4) {
    bool senhaCorretaChecada = true;
    
    for (int i = 0; i < 4; i++) {
      if (senhaInserida[i] != senhaCorreta[i]) {
        senhaCorretaChecada = false;
      }
    }

    if (senhaCorretaChecada) {
      // ACERTOU A SENHA!
      sistemaDesarmado = true;
      alarmeDisparado = false;
      
      // Apaga o azul/vermelho do alarme
      digitalWrite(pinoRGBVermelho, LOW);
      digitalWrite(pinoRGBAzul, LOW);
      digitalWrite(ledErroVermelho, LOW);
      
      // ACENDE TUDO VERDE (O LED comum E o LED RGB)
      digitalWrite(ledSucessoVerde, HIGH);
      digitalWrite(pinoRGBVerde, HIGH); 
    } else {
      // ERROU A SENHA...
      bloqueadoPorErro = true; // Pausa o giroflex temporariamente
      
      // ACENDE TUDO VERMELHO (O LED comum E o LED RGB)
      digitalWrite(ledErroVermelho, HIGH);
      digitalWrite(pinoRGBVermelho, HIGH);
      digitalWrite(pinoRGBAzul, LOW);
      digitalWrite(pinoRGBVerde, LOW);
      
      delay(2000); // Mantém o aviso de erro por 2 segundos
      
      // Apaga os avisos de erro e volta pro Giroflex
      digitalWrite(ledErroVermelho, LOW);
      digitalWrite(pinoRGBVermelho, LOW);
      cliques = 0; 
      bloqueadoPorErro = false;
    }
  }
}