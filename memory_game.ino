#define PLAYER_WAIT_TIME 2000  //timpul alocat apasarii unui buton este 2s 

#include <LiquidCrystal_I2C.h>
#include <SerialMP3Player.h>
#include <Wire.h>
#include <ezButton.h>

byte sequence[100];           //aici va fi retinuta succesiunea de LED-uri
byte  level=0;              //nivelul = numarul de aprinderi de LED
byte inputCount=0;          //numarul apasarilor corecte de butoane intr-un nivel 
byte lastInput=0;           //ultima apasare
byte  nextbtn=0;               //butonul care trebuie ales
bool  btnDwn=false;          //verifica daca butonul a fost apasat
bool wait=false;            //wait=false -> rândul programului, wait=true -> rândul jucătorului
bool  resetFlag=false;       //indica faptul ca jucatorul a pierdut

byte soundPin=5;            //buzzer-ul

byte nrPins=4;              //numarul de LED-uri
byte pins[]={2, 13, 10, 8};  //pini pentru input/output (buton/LED) 
                              
long inputTime=0;           //cat dureaza pana jucatorul apasa butoanele

LiquidCrystal_I2C lcd(0x27, 2, 1, 0, 4, 5, 6, 7, 3, POSITIVE);  //LCD

ezButton toggleSwitch(7);  //butonul ON-OFF

//Serial.print() si lcd.print() reprezinta afisarea pe Serial Monitor, respectiv pe ecranul LCD a unui mesaj 

void setup()  
{
  delay(1500);    //jocul incepe dupa 1.5s de la pornire
  lcd.backlight();  //pornirea LCD-ului
  lcd.begin(16, 2);
  Serial.begin(9600);  //porneste Serial Monitor-ul
  toggleSwitch.setDebounceTime(50);  
  Reset();
}

void setPinDirection(byte dir)  //seteaza pinii: input-output
{
  for(byte i=0; i<nrPins; i++)
  {
    pinMode(pins[i], dir); 
  }
}

void writeAllPins(byte val)   //sends the same value to all the LED pins
{
  for(byte i=0; i<nrPins; i++)
  {
    digitalWrite(pins[i], val); 
  }
}

void beep(byte per) //porneste buzzer-ul
{
  analogWrite(soundPin,  2);
  delay(per);
  analogWrite(soundPin, 0);
  delay(per);
}

//daca per are avloare mica -> repede, altfel -> incet

void flash(short per)  //aprinde toate LED-urile in acelasi timp
{
  setPinDirection(OUTPUT);  //seteaza pini ca si output
  for(int i=0; i<3; i++)
  {
    writeAllPins(HIGH); //aprinde LED-urile
    beep(100);
    delay(per);
    writeAllPins(LOW); //stinge LED-urile
    delay(per);
  }
}

void Reset()  //reseteaza valorile variabielor
{
  flash(500);
  level=0;
  inputCount=0;
  lastInput=0;
  nextbtn=0;
  btnDwn=false;
  wait=false;
  resetFlag=false;
}

void playSequence()  //jucatorului i se arata ce trebuie memorat
{                    //se aprinde succesiunea de LED-uri
  delay(1000);
  for(int i=0; i<level; i++)
  {
    Serial.print("Seq: ");
    Serial.print(i+1);
    Serial.print(" Pin: ");
    Serial.println(sequence[i]);
    digitalWrite(sequence[i],  HIGH);
    delay(550);
    digitalWrite(sequence[i], LOW);
    delay(250);
  } 
}

void DoLoseProcess()
{
  lcd.clear();
  flash(50);             //atentioneaza jucatorul ca a pierdut
  lcd.setCursor(3,0);  //scris pe mijlocul liniei 1
  lcd.print("GAME OVER");
  delay(1000);
  playSequence();     //reda ultima secventa, cea pe care jucatorul a gresit-o
  delay(1000);
  lcd.clear();
  Reset();            //reseteaza variabilele pentru a putea incepe un joc nou
}

int OnOff()  //functia pentru butonul de pronire-oprire
{
 toggleSwitch.loop();

 if (toggleSwitch.isPressed())
    Serial.println("The switch: OFF -> ON");

  if (toggleSwitch.isReleased())
    Serial.println("The switch: ON -> OFF");

  Serial.println();

  int state=toggleSwitch.getState();  //verifica starea butonului
   if (state==HIGH)  //OFF
   {
    Serial.println("The switch: OFF");
    lcd.print("OFF");
    delay(500);
    lcd.clear();
    level=0;
    return 0;
   }

   else  return 1;  //ON
}

void  loop()   //etapele jocului
{  
  while(OnOff())
 {
    if(!wait)   //Arduino
    {      
      lcd.clear();
      setPinDirection(OUTPUT);          //pregateste LED-urile            
      
      randomSeed(analogRead(A0));                   //apeleaza functia randomSeed pentru generarea unei secvente aleatorii de LED-uri
      sequence[level]=pins[random(0,nrPins)];    

      level++;                                     //creste nivelul
      Serial.print("Level: ");
      Serial.print(level);
      lcd.print("Level: ");
      lcd.print(level);

      playSequence();                               //arata jucatorului ce trebuie memorat
      beep(50);                                     //avertizeaza jucatorul ca urmeaza randul lui
      
      wait=true;                                  
      inputTime=millis();                         //porneste cronometrul
    }
    
    else   //este randul jucatorului
    { 
      setPinDirection(INPUT);                       //seteaza pini ca si input pentru a folosi butoanele

      if(millis()-inputTime>PLAYER_WAIT_TIME)       //verifica timpul, iar daca acesta este depasit -> Game Over
      {     
        DoLoseProcess();                            
        return;
      }      
          
      if(!btnDwn)
      {                                  
        nextbtn=sequence[inputCount];               //se verifica ce buton trebuie apasat
        Serial.print("Expected: ");                 
        Serial.println(nextbtn);                     
        
        for(int i=0; i<nrPins; i++)    //se verifica toti pinii
        {          
          if(pins[i]==nextbtn)                        
            continue;                               //este gasit si ignorat butonul corect (se trece la urmatorul pin)
          else if(digitalRead(pins[i])==HIGH)  //verifica daca butonul gresit a fost apasat
          {                                    //daca a fost apasat, jocul este pierdut
            lastInput=pins[i];
            resetFlag=true;                       //jocul a fost pierdut
            btnDwn=true;                          //opreste verificarea 
            Serial.print("Read: ");                 
            Serial.println(lastInput);              
          }
        }      
      }

      if(digitalRead(nextbtn)==1 && !btnDwn)        //butonul corect a fost apasat
      {
        inputTime=millis();                       //timpul alocat nu a fost depasit
        lastInput=nextbtn;
        inputCount++;                               
        btnDwn=true;                              //impiedica programul sa repete procesul -> nivel castigat
        Serial.print("Read: ");                     
        Serial.println(lastInput);                  
      }
      else
      {
        if(btnDwn && digitalRead(lastInput)==LOW)
        {  
          btnDwn=false;
          delay(20);
          if(resetFlag)                             //jocul a fost pierdut
          {                              
            DoLoseProcess();                          
          }
          else
          {
            if(inputCount==level)                   
            {  
              lcd.setCursor(3,2);  //scris pe mijlocul liniei 2
              lcd.print("GOOD JOB!");         
              wait=false;                           //urmeaza sa se afiseje urmatoarea secventa
              inputCount=0;                         //reseteaza numarul de apasari de buton pentru urmatorul nivel
              delay(1500);
            }
          }
        }
     }    
    }
  }
}
