

/*
PROJETO AUTOMAÇÃO E CONTROLE LUBRIFICAÇÃO DAS CORREIAS
PROJETISTA: ENG. FELIX BEZERRA
EMPRESA: ELETRONEVES MECATRÔNICA
DATA: 08/12/2023
VERSÃO: 2.0 - Rev8
10/10/2024 - Alteração do modo de comunicação do display LCD par I2C
06/02/2025 - Alteração do modo interação tempo display p/ apenas no firmware
04/06/2025 - Alteração do tempo de lubrificação das correias;
05/06/2025 - Alteração e implemento de um tempo em decremento mostrando no LCD ao iniciar lubrificação nas correias;
02/07/2025 - Alteração tempo C1L/R p/ 10s;
31/07/2025 - Alteração tempo das correias;
*/


#include <LiquidCrystal.h>
//LiquidCrystal lcd(7,6,5,4,3,2);
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define endereco  0x27 // Endereços comuns: 0x27, 0x3F
#define colunas   20
#define linhas    4

// INSTANCIANDO OBJETOS
LiquidCrystal_I2C lcd(endereco, colunas, linhas);

unsigned long currentTime=0;
unsigned long pastTime=0;
//unsigned long activationTime=20000;
//==============================================================================================================================================================================================================

//                                                       TEMPOS INTERVALO E LUBRIFICAÇÃO

//***************************************    ALTERAÇÃO TEMPO DE LUBRIFICAÇÃO DAS CORREIAS                 ********************************************************

unsigned long activationTime[12]={5000,50000,12000,22000,26000,34000,18000,10000,10000,30000,100,100}; //Intervalos tempo das 9 saídas {Desconsidera, A1, A2, A3, B1, B2, B3, C1L, C1R, C2, Desconsidera, Desconsidera}

//****************************************************************************************************************************************************************

unsigned long buttonTime=0;
unsigned long definedButtonTime=300;
int intervalMinutes=40;
int intervalHours=0;

//***************************************    ALTERAÇÃO TEMPO DE INTERVALO LUBRIFICAÇÃO DAS CORREIAS       ********************************************************  

int amountOfInterval = 90;   //Variável para definir o tempo de intervalo em frações de 20 segundos, supondo então 2 minutos de intervalo, o valor colocado deve 
//ser 120/20 que da 6, então colocar 6 na variável amountOfInterval == Ex: 30min (30*60) => 1.800s == 1.800/20=90

//****************************************************************************************************************************************************************

//==============================================================================================================================================================================================================


bool selectedTime=false;

int activationSeconds=20;
int activationMinutes=0;


int currentLine=0;

bool automaticStatus=false;

int outputs[11]={31,32,33,34,35,36,37,38,39,40,41};
bool outputsStates[11]={false,false,false,false,false,false,false,false,false,false,false};
String outputNames[11]={"A1","A2","A3","B1","B2","B3","C1L","C1R","C2","C3","Aux"};
int outputToActive=0;
int outputToBeBack=0;
/*
->A1=23
->A2=25
->A3=27
->B1=29
->B2=31
->B3=33
->C1L=35
->C1R=37
->C2=39
->C3=41
->Aux=43
*/

byte right_arrow[8] = {
  0b01000,
  0b01100,
  0b01110,
  0b01111,
  0b01110,
  0b01100,
  0b01000,
  0b00000
};

int buttonUp=22;
int buttonDown=23;
int buttonEnter=24;
int buttonOut=25;
bool buttonUpState=false;
bool buttonDownState=false;
bool buttonEnterState=false;

int safeSensor=26;
int pressostato1=27;
int pressostato2=28;
bool pressostato1State=false;  
bool pressostato2State=false;
bool oldpressostato1State=false;  
bool oldpressostato2State=false;  
bool safeSensorState=false;
bool oldsafeSensorState=false;
bool enableToActivate=false;


int currentScreen=0;

bool screenChanging=false;

// Variáveis para o contador decrescente
unsigned long remainingTime = 0;
String currentOutputName = "";
 
void setup()
{
  //lcd.begin(20,4);
  Serial.begin(9600);

  lcd.init(); // INICIA A COMUNICAÇÃO COM O DISPLAY
  lcd.backlight(); // LIGA A ILUMINAÇÃO DO DISPLAY
  //lcd.clear();
  
  lcd.setCursor(0,0);
  lcd.print("EletroneveMecatronic");
  lcd.setCursor(0,1);
  lcd.print("Automacao Especializ");
  lcd.setCursor(0,2);
  lcd.print(" Eng. Felix Bezerra ");
  lcd.setCursor(0,3);
  lcd.print("v2.0 - Rev8 Fev2025 ");
  delay(10000);
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("      VALE S/A      ");
  lcd.setCursor(0,1);
  lcd.print("   DL001 - RM900B   ");
  lcd.setCursor(0,2);
  lcd.print("  SISTEMA LUBRIFIC  ");
  lcd.setCursor(0,3);
  lcd.print("AUTOMATICO CORREIAS ");
  delay(6000);
  lcd.clear();
  //Serial.begin(9600);
  for(int i=0;i<11;i++){pinMode(outputs[i],OUTPUT);}
  for(int i=0;i<11;i++){digitalWrite(outputs[i],HIGH);}
  //lcd.begin(20,4);
  lcd.createChar(1,right_arrow);
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Clique para iniciar");
  lcd.setCursor(5,1);
  lcd.print("Automatic");
  lcd.setCursor(3,2);
  lcd.print("Lubrificacao");
  
  pinMode(buttonUp,INPUT_PULLUP);
  pinMode(buttonDown,INPUT_PULLUP);
  pinMode(buttonEnter,INPUT_PULLUP); 
  pinMode(buttonOut,INPUT_PULLUP);
  pinMode(safeSensor,INPUT_PULLUP); 
  pinMode(pressostato1,INPUT_PULLUP);
  pinMode(pressostato2,INPUT_PULLUP);
}

void updateCountdownDisplay() {
  if (outputToActive > 0 && outputToActive < 10) {
    unsigned long elapsed = millis() - pastTime;
    if (elapsed <= activationTime[outputToActive]) {
      remainingTime = (activationTime[outputToActive] - elapsed) / 1000;
      currentOutputName = outputNames[outputToActive-1];
      
      lcd.setCursor(1,2);
      lcd.print(currentOutputName);
      lcd.print(" ");
      if (remainingTime < 10) lcd.print("0");
      lcd.print(remainingTime);
      lcd.print("s  ");
    }
  } else if (automaticStatus == true && outputToActive >= 10) {
    lcd.setCursor(1,2);
    lcd.print("Intervalo       ");
  }
}
 
void loop(){
while(currentScreen==0){
if(digitalRead(buttonEnter)==LOW){
currentScreen=1; 
screenChanging=true; 
buttonEnterState=true;
}
}

while(currentScreen==1){
if(screenChanging==true){
lcd.clear();
lcd.setCursor(0,currentLine);
lcd.write(byte(1));
lcd.setCursor(1,0);lcd.print("Sistema Automatico");  
lcd.setCursor(1,1);lcd.print("Sistema Manual");  
//lcd.setCursor(1,2);lcd.print("Controle Tempo"); //Opção de controlar o tempo removida
screenChanging=false;  
}
if(digitalRead(buttonUp)==LOW && buttonUpState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonUpState=true;if(currentLine>0){currentLine--;screenChanging=true;}}
else if(digitalRead(buttonUp)==true){buttonUpState=false;}

if(digitalRead(buttonDown)==LOW && buttonDownState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonDownState=true;if(currentLine<1){currentLine++;screenChanging=true;}}
else if(digitalRead(buttonDown)==true){buttonDownState=false;}

if(digitalRead(buttonEnter)==LOW && buttonEnterState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonEnterState=true;currentScreen=currentLine+2;screenChanging=true;currentLine=0;}
else if(digitalRead(buttonEnter)==HIGH){buttonEnterState=false;}

}

while(currentScreen==2){
currentTime=millis();
pressostato1State=digitalRead(pressostato1);
pressostato2State=digitalRead(pressostato2);
safeSensorState=digitalRead(safeSensor);

if(screenChanging==true){
lcd.clear();
lcd.setCursor(0,currentLine);
lcd.write(byte(1));
lcd.setCursor(1,0);lcd.print("Ativar");  
lcd.setCursor(1,1);lcd.print("Desativar");
lcd.setCursor(1,2);

if(safeSensorState==LOW){
if(pressostato1State==false && pressostato2State==false){
if(outputToActive>0 && outputToActive<10){
lcd.print("Saida ");lcd.print(outputNames[outputToActive-1]);lcd.print(" ativa");
}else if(automaticStatus==true){lcd.print("Intervalo");}
}
else{lcd.print("Pressao bx: ");lcd.print(!pressostato1State);lcd.write('-');lcd.print(!pressostato2State);}
}
else{lcd.print("Corrente Escav. Off");}
lcd.setCursor(1,3);lcd.print("Status: ");if(automaticStatus==true){lcd.print("ON");}else{lcd.print("OFF");}  
screenChanging=false;  
}

if(digitalRead(buttonUp)==LOW && buttonUpState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonUpState=true;if(currentLine>0){currentLine--;screenChanging=true;}}
else if(digitalRead(buttonUp)==true){buttonUpState=false;}

if(digitalRead(buttonDown)==LOW && buttonDownState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonDownState=true;if(currentLine<1){currentLine++;screenChanging=true;}}
else if(digitalRead(buttonDown)==true){buttonDownState=false;}

if(digitalRead(buttonEnter)==LOW && buttonEnterState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonEnterState=true;
if(currentLine==0){automaticStatus=true;currentTime=millis();pastTime=millis()-activationTime[0];outputToActive=0;}
else if(currentLine==1){automaticStatus=false;for(int i=0;i<11;i++){digitalWrite(outputs[i],HIGH);}}screenChanging=true;}
else if(digitalRead(buttonEnter)==HIGH){buttonEnterState=false;}

if(digitalRead(buttonOut)==LOW){for(int i=0;i<11;i++){digitalWrite(outputs[i],HIGH);}currentScreen=1;screenChanging=true;automaticStatus=false;}

// Atualiza o display com o contador decrescente
updateCountdownDisplay();

if(automaticStatus==true){
  
if(safeSensorState!=oldsafeSensorState){

if(outputToActive<9){
  
if(safeSensorState==LOW){outputToActive=outputToBeBack;pastTime=currentTime-activationTime[outputToActive]-1;Serial.print("Saida ativada: ");Serial.println(outputToActive);Serial.print("Tempo de ativacao: ");Serial.println(activationTime[outputToActive]);}
else{outputToBeBack=outputToActive-1;Serial.print("Parou na saida:");Serial.println(outputNames[outputToBeBack]);}
screenChanging=true;oldsafeSensorState=safeSensorState;
}

}

if((pressostato1State!=oldpressostato1State) || (pressostato2State!=oldpressostato2State)){
screenChanging=true;
oldpressostato1State=pressostato1State;
oldpressostato2State=pressostato2State;
}

if(safeSensorState==LOW){
if(outputToActive<10){
if(currentTime-pastTime>activationTime[outputToActive]){
pastTime=currentTime;
if(outputToActive<9){
if(outputToActive>0){digitalWrite(outputs[outputToActive-1],HIGH);}
//Leitura dos pressostatos para liberar a ativação da respectiva saída
if(outputToActive>0 && outputToActive<8 || outputToActive==9){enableToActivate=!pressostato1State;}
else{enableToActivate=!pressostato2State;}

if(enableToActivate==true){
digitalWrite(outputs[outputToActive],LOW);
Serial.print("Saida ativada: ");
Serial.print(outputToActive);Serial.write('-');
Serial.print(outputNames[outputToActive]);
Serial.write('-');
Serial.println(millis());
Serial.print("Ativacao atual por: ");
Serial.println(activationTime[outputToActive+1]);
}else{Serial.println("Verificar Pressostato");}
screenChanging=true;
outputToActive++;
Serial.print("Proxima saida para ativar:");Serial.print(outputToActive);Serial.write('-');Serial.println(outputNames[outputToActive]);
/*Pressostato 1
B3,B2,B1,C1L, C1R, A3, A2
Pressostato 2
A1, C2*/
}else{
  pastTime=currentTime-20001;
  outputToActive++;
}
}
}
else{
if(currentTime-pastTime>20000){
pastTime=currentTime;
if(outputToActive==10){screenChanging=true;}
digitalWrite(outputs[8],HIGH);
outputToActive++;
if(outputToActive>(amountOfInterval+9)){outputToActive=0;pastTime=millis()-activationTime[outputToActive];}

Serial.print("Intervalo:");
Serial.print((outputToActive-11)*20);
Serial.println(" segundos");
Serial.print("Tempo atual: ");
Serial.println(millis());

}
}  

}else if(safeSensorState==HIGH){
pastTime=currentTime;for(int i=0;i<11;i++){digitalWrite(outputs[i],HIGH);}
}

}

}

while(currentScreen==3){
pressostato1State=digitalRead(pressostato1);
pressostato2State=digitalRead(pressostato2);


if((pressostato1State!=oldpressostato1State) || (pressostato2State!=oldpressostato2State)){
screenChanging=true;
oldpressostato1State=pressostato1State;
oldpressostato2State=pressostato2State;
}

if(screenChanging==true){
lcd.clear();
lcd.setCursor(0,currentLine);
lcd.write(byte(1));

for(int i=0;i<4;i++){
if(currentLine>3){lcd.setCursor(1,i);lcd.print(outputNames[currentLine+i-3]);lcd.write(':');
if(outputsStates[currentLine+i-3]==true){lcd.print("ON");}else{lcd.print("OFF");}
}
else{lcd.setCursor(1,i);lcd.print(outputNames[i]);lcd.write(':');
if(outputsStates[i]==true){lcd.print("ON");}else{lcd.print("OFF");}
}
if(pressostato1State==HIGH || pressostato2State==HIGH){
lcd.setCursor(9,0);lcd.print("BX V1: ");lcd.print(!pressostato1State);
lcd.setCursor(9,1);lcd.print("BX V2: ");lcd.print(!pressostato2State);
}
}  
screenChanging=false;  
}


if(digitalRead(buttonUp)==LOW && buttonUpState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonUpState=true;if(currentLine>0){currentLine--;screenChanging=true;}}
else if(digitalRead(buttonUp)==true){buttonUpState=false;}

if(digitalRead(buttonDown)==LOW && buttonDownState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonDownState=true;if(currentLine<9){currentLine++;screenChanging=true;}}
else if(digitalRead(buttonDown)==true){buttonDownState=false;}

if(digitalRead(buttonEnter)==LOW && buttonEnterState==false && millis()-buttonTime>definedButtonTime){buttonTime=millis();buttonEnterState=true;
if(currentLine>0 && currentLine<8 || currentLine==9){enableToActivate=!pressostato1State;}
else{enableToActivate=!pressostato2State;}
if(enableToActivate==true){
outputsStates[currentLine]=!outputsStates[currentLine];
digitalWrite(outputs[currentLine],!outputsStates[currentLine]);screenChanging=true;
Serial.print(outputNames[currentLine]);Serial.write(':');Serial.println(outputsStates[currentLine]);
}else{Serial.println("Verificar Pressostato");}
}
else if(digitalRead(buttonEnter)==HIGH){buttonEnterState=false;}

if(digitalRead(buttonOut)==LOW){for(int i=0;i<11;i++){digitalWrite(outputs[i],HIGH);}currentScreen=1;screenChanging=true;currentLine=0;}

 
}
}