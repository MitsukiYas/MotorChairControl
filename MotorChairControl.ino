// Pin numbers definition
const int ISENSE_A = 34;
const int VRy = 39; //VN
const int VRx = 36; //VP

const int PWM_B = 26; //32
const int PWM_A = 32; //26
const int PWM_A_CHANNEL = 1; 
const int PWM_B_CHANNEL = 2; 
const int FREQUENCY = 15000;
const int RESOLUTION = 8;

const int PIN_IN1_A = 27; //33
const int PIN_IN2_A = 14; //25
const int PIN_IN1_B = 33; //27
const int PIN_IN2_B = 25; //14

const int TRIG = 35;
const int EN1 = 12;
const int EN2 = 13;

// Global variables definition
int IA, IB, VR_X, VR_Y, COORD_X, COORD_Y, normX, normY, PWM_DUTY_A, PWM_DUTY_B;
bool IN_A1, IN_A2, IN_B1, IN_B2, SWITCH1, SWITCH2;

enum ESTADO {
  FREIO,
  DIREITA,
  ESQUERDA,
  AVANCAR,
  RECUAR,
  AVANCAR_DIREITA,
  AVANCAR_ESQUERDA,
  RECUAR_DIREITA,
  RECUAR_ESQUERDA
};

ESTADO ESTADO_ATUAL = FREIO;

// Global constants definition
// Analog values
const int centerX = 1550;
const int centerY = 1850;
// Mapped values
const int DZONE = 40; 
const int CORNER_THRESHOLD = 0;


void setup() {
  // Serial COM Init for testing
  Serial.begin(9600);
  delay(10);
  Serial.println("Starting...");
  //

  // Pin Init

  // INPUT
  pinMode(EN1, INPUT_PULLUP);
  pinMode(EN2, INPUT_PULLUP);
  pinMode(VRx, INPUT);
  pinMode(VRy, INPUT);
  // INPUT with pull-up

  // PWM 
  ledcAttachChannel(PWM_A, FREQUENCY, RESOLUTION, PWM_A_CHANNEL);
  ledcAttachChannel(PWM_B, FREQUENCY, RESOLUTION, PWM_B_CHANNEL);
  // OUTPUT
  pinMode(PIN_IN1_A, OUTPUT);
  pinMode(PIN_IN2_A, OUTPUT);
  pinMode(PIN_IN1_B, OUTPUT);
  pinMode(PIN_IN2_B, OUTPUT);
  pinMode(2, OUTPUT);
  digitalWrite(TRIG, HIGH);
  pinMode(TRIG, OUTPUT);
  //
  Serial.println("Started");

}

void loop() {

  SWITCH1 = digitalRead(EN1);
  SWITCH2 = digitalRead(EN2);

  if(!SWITCH1 && !SWITCH2){
    digitalWrite(TRIG, LOW);
    Controle_Function();
    PWM_Controle();
  }
  else{
    IN_A1 = 0; IN_A2 = 0; IN_B1 = 0; IN_B2 = 0;
    digitalWrite(TRIG, HIGH);
    ESTADO_ATUAL = FREIO;
    digitalWrite(2, LOW);
  }

  Motor_set();

  //delay(500);
}




void Controle_Function(){

  VR_X = analogRead(VRx);
  VR_Y = analogRead(VRy);

  Serial.print(VR_X);
  Serial.print("     ");
  Serial.println(VR_Y);
  Serial.println("-----------------------------");

  if (VR_X < centerX){
    COORD_X = map(VR_X, 0, centerX, -100, 0);
  }
  else{
    COORD_X = map(VR_X, centerX, 4095, 0, 100);
  }
  if (VR_Y < centerY){
    COORD_Y = map(VR_Y, 0, centerY, -100, 0);
  }
  else{
    COORD_Y = map(VR_Y, centerY, 4095, 0, 100);
  }


  if (COORD_X >= -DZONE && COORD_X <= DZONE && COORD_Y >= -DZONE && COORD_Y <= DZONE) {
    Serial.println("Freio");
    ESTADO_ATUAL = FREIO;
    IN_A1 = 0; IN_A2 = 0; IN_B1 = 0; IN_B2 = 0;
    digitalWrite(2, LOW);
  } 
  else if (COORD_Y >= -DZONE && COORD_Y <= DZONE) {
    if (COORD_X < -DZONE){
      Serial.println("Virar para a esquerda");
      ESTADO_ATUAL = ESQUERDA;
      IN_A1 = 0; IN_A2 = 1; IN_B1 = 0; IN_B2 = 1;
      digitalWrite(2, LOW);
    } 
    else if (COORD_X > DZONE){
      Serial.println("Virar para a direita");
      ESTADO_ATUAL = DIREITA;
      IN_A1 = 1; IN_A2 = 0; IN_B1 = 1; IN_B2 = 0;
      digitalWrite(2, LOW);    
    } 
  }
  else {
    if (COORD_Y > DZONE){
      if (COORD_X < -DZONE){
        Serial.println("Avançar e virar para a esquerda");
        ESTADO_ATUAL = AVANCAR_ESQUERDA;
        IN_A1 = 1; IN_A2 = 0; IN_B1 = 0; IN_B2 = 1;
        digitalWrite(2, LOW);
      }
      else if (COORD_X > DZONE){
        Serial.println("Avançar e virar para a direita");
        ESTADO_ATUAL = AVANCAR_DIREITA;
        IN_A1 = 1; IN_A2 = 0; IN_B1 = 0; IN_B2 = 1;
        digitalWrite(2, LOW);
      }
      else{
        Serial.println("Avançar");
        ESTADO_ATUAL = AVANCAR;
        IN_A1 = 1; IN_A2 = 0; IN_B1 = 0; IN_B2 = 1;
        digitalWrite(2,HIGH);
      }
    }
    else if (COORD_Y < -DZONE){
      if (COORD_X < -DZONE){
        Serial.println("Recuar e virar para a esquerda");
        ESTADO_ATUAL = RECUAR_ESQUERDA;
        IN_A1 = 0; IN_A2 = 1; IN_B1 = 1; IN_B2 = 0;
        digitalWrite(2, LOW);
      }
      else if (COORD_X > DZONE){
        Serial.println("Recuar e virar para a direita");
        ESTADO_ATUAL = RECUAR_DIREITA;
        IN_A1 = 0; IN_A2 = 1; IN_B1 = 1; IN_B2 = 0;
        digitalWrite(2, LOW);
      }
      else {
        Serial.println("Recuar");
        ESTADO_ATUAL = RECUAR;
        IN_A1 = 0; IN_A2 = 1; IN_B1 = 1; IN_B2 = 0;
        digitalWrite(2,LOW);
      }
    }
  }

}

void PWM_Controle(){

  int MIN_VEL = 40;
  int MAX_VEL = 100;

  switch(ESTADO_ATUAL){
    case FREIO:
      break;
    case AVANCAR:
      PWM_DUTY_A = map(COORD_Y, MIN_VEL, MAX_VEL, 255/8, 255/4);
      PWM_DUTY_B = PWM_DUTY_A;
      break;
    case RECUAR:
      PWM_DUTY_A = map(COORD_Y, -MIN_VEL, -MAX_VEL, 255/8, 255/4);
      PWM_DUTY_B = PWM_DUTY_A;
      break;
    case DIREITA:
      PWM_DUTY_A = map(COORD_X, MIN_VEL, MAX_VEL, 255/8, 255/4);
      PWM_DUTY_B = PWM_DUTY_A;
      break;
    case ESQUERDA:
      PWM_DUTY_A = map(COORD_X, -MIN_VEL, -MAX_VEL, 255/8, 255/4);
      PWM_DUTY_B = PWM_DUTY_A;
      break;
    case AVANCAR_DIREITA:
      PWM_DUTY_A = 255/8;
      PWM_DUTY_B = 255/4;
      break;
    case AVANCAR_ESQUERDA:
      PWM_DUTY_A = 255/4;
      PWM_DUTY_B = 255/8;
      break;
    case RECUAR_DIREITA:
      PWM_DUTY_A = 255/8;
      PWM_DUTY_B = 255/4;
      break;
    case RECUAR_ESQUERDA:
      PWM_DUTY_A = 255/4;
      PWM_DUTY_B = 255/8;
      break;
    default:
      PWM_DUTY_A = 0;
      PWM_DUTY_B = 0;
      break;
  }
}
void Motor_set(){ 

  ledcWrite(PWM_A, PWM_DUTY_A);
  ledcWrite(PWM_B, PWM_DUTY_B);

  digitalWrite(PIN_IN1_A, IN_A1);
  digitalWrite(PIN_IN2_A, IN_A2);
  
  digitalWrite(PIN_IN1_B, IN_B1);
  digitalWrite(PIN_IN2_B, IN_B2);

  Serial.print("Motor A: "); Serial.print(IN_A1); Serial.print("|"); Serial.println(IN_A2);
  Serial.print("Motor B: "); Serial.print(IN_B1); Serial.print("|"); Serial.println(IN_B2);
  Serial.println("-----------------------------");
}


