#include <Arduino.h>
#include <RH_ASK.h>
#include <SPI.h>

const int pinoPonto = 2;
const int pinoTraco = 3;
const int pinoRFReceber = 11;
const int pinoRFEnviar = 12;
const int pinoRFPtt = 10;
const int pinoRFAnalogico = A0;

RH_ASK radio(2000, pinoRFReceber, pinoRFEnviar, pinoRFPtt);

#ifdef MODO_TRANSMISSOR
int lastPonto = HIGH;
int lastTraco = HIGH;

unsigned long lastDebounceTime = 0;
unsigned long tempoUltimoInput = 0;
const int intervaloLetra = 1000;

String sequenciaAtual = "";
bool processado = true;
#endif

#ifdef MODO_TRANSMISSOR
char traduzirMorse(String morse) {
  if (morse == ".-") return 'A';
  else if (morse == "-...") return 'B';
  else if (morse == "-.-.") return 'C';
  else if (morse == "-..") return 'D';
  else if (morse == ".") return 'E';
  else if (morse == "..-.") return 'F';
  else if (morse == "--.") return 'G';
  else if (morse == "....") return 'H';
  else if (morse == "..") return 'I';
  else if (morse == ".---") return 'J';
  else if (morse == "-.-") return 'K';
  else if (morse == ".-..") return 'L';
  else if (morse == "--") return 'M';
  else if (morse == "-.") return 'N';
  else if (morse == "---") return 'O';
  else if (morse == ".--.") return 'P';
  else if (morse == "--.-") return 'Q';
  else if (morse == ".-.") return 'R';
  else if (morse == "...") return 'S';
  else if (morse == "-") return 'T';
  else if (morse == "..-") return 'U';
  else if (morse == "...-") return 'V';
  else if (morse == ".--") return 'W';
  else if (morse == "-..-") return 'X';
  else if (morse == "-.--") return 'Y';
  else if (morse == "--..") return 'Z';
  else if (morse == "") return '\0';
  return '?';
}

void enviarLetra(char letra) {
  if (letra == '\0') {
    return;
  }

  char mensagem[] = {letra, '\0'};
  radio.send((uint8_t *)mensagem, strlen(mensagem));
  radio.waitPacketSent();
}

void finalizarLetraAtual() {
  char letra = traduzirMorse(sequenciaAtual);

  if (letra != '\0') {
    Serial.print(letra);
    enviarLetra(letra);
  }

  processado = true;
  sequenciaAtual = "";
}
#endif

#ifdef MODO_RECEPTOR
void receberRadio() {
  uint8_t buffer[RH_ASK_MAX_MESSAGE_LEN];
  uint8_t tamanho = sizeof(buffer);

  if (radio.recv(buffer, &tamanho)) {
    Serial.print("[RF] ");

    for (uint8_t i = 0; i < tamanho; i++) {
      Serial.print((char)buffer[i]);
    }

    Serial.println();
  }
}
#endif

#ifdef MODO_ANALISE_RF
void plotarRFAnalogico() {
  int leitura = analogRead(pinoRFAnalogico);
  Serial.print(leitura);
  Serial.print(' ');
  Serial.print(0);
  Serial.print(' ');
  Serial.println(1023);
}
#endif

void setup() {
#ifdef MODO_TRANSMISSOR
  pinMode(pinoPonto, INPUT_PULLUP);
  pinMode(pinoTraco, INPUT_PULLUP);
#endif

#ifdef MODO_ANALISE_RF
  Serial.begin(115200);
#else
  Serial.begin(9600);
#endif

#if defined(MODO_TRANSMISSOR) || defined(MODO_RECEPTOR)
  if (!radio.init()) {
    Serial.println("Falha ao iniciar radio RF");
  }
#endif

#ifdef MODO_TRANSMISSOR
  Serial.println("--- Transmissor Morse RF 433 MHz ---");
#endif

#ifdef MODO_RECEPTOR
  Serial.println("--- Receptor Morse RF 433 MHz ---");
#endif

#ifdef MODO_ANALISE_RF
  Serial.println("--- Analise RF 433 MHz ---");
#endif
}

void loop() {
#ifdef MODO_RECEPTOR
  receberRadio();
#endif

#ifdef MODO_ANALISE_RF
  plotarRFAnalogico();
#endif

#ifdef MODO_TRANSMISSOR
  int readingPonto = digitalRead(pinoPonto);
  int readingTraco = digitalRead(pinoTraco);
  unsigned long agora = millis();

  if (readingPonto == LOW && lastPonto == HIGH && (agora - lastDebounceTime > 200)) {
    sequenciaAtual += ".";
    Serial.print("."); 

    tempoUltimoInput = agora;
    processado = false;
    lastDebounceTime = agora;
  }

  if (readingTraco == LOW && lastTraco == HIGH && (agora - lastDebounceTime > 200)) {
    sequenciaAtual += "-";
    Serial.print("-");

    tempoUltimoInput = agora;
    processado = false;
    lastDebounceTime = agora;
  }

  if (!processado && (agora - tempoUltimoInput > intervaloLetra)) {
    Serial.print(" -> ");
    finalizarLetraAtual();
    Serial.println();
  }

  lastPonto = readingPonto;
  lastTraco = readingTraco;
#endif
}
