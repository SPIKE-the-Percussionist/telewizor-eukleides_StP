 //***********************************************************************************************************************************************
//**                                                         RAZMASYNTH TELEWIZOR FR4 - SPIKE GEOMETRIES
//**                                                     (c) Benoit Bender & Kévin Tkac 2016/2026
//**                                                    
//**
//***********************************************************************************************************************************************

/*INFO:
 
 
 -Ressource de la librairie: https://code.google.com/p/arduino-tvout/
 
 Cablage de l'arduino Uno:
 -Sortie Sync sur Digital 9 + resistance de 1K (Sur les petits écran de Telewizor c'est 750r)
 -Sortie Video sur Digital 7 + Resistance 470r (Chez moi c'est 330r) Les deux sorties sont sommés par ces resistances pour former le signal composite.
 -Sortie audio de la librairie TVout sur digital 11, pas utilisé.
 -Boutton de Menu sur port 4
 -Boutton FX sur port 3
 -Boutton de Trig IN sur port 6
 */
//cablage du bouton poussoir
//...........................

// un resistor de 2.2k relie le +5V au pin D6 via le switch du jack de Trig


//***********************************************************************************************************************************************
//**
//**                                                           BIBLIOTHEQUES
//**
//***********************************************************************************************************************************************

//attention les bibliothèque doivent être installées sur l'ordinateur hôte

//permet l'utilisation d'une télévision, écran LCD couleur.....
#include <TVout.h>
#include <fontALL.h>

//  permet la lecture des type de variable classique uint8_t et le reste
#include <stdint.h>

//permet d'utiliser l'EEPROM
#include <EEPROM.h>

//le logo d'initialisation + les Bitmaps d'animations
#include "LOGORAZ.h"
#include "LOGOVECTOR.h"
// SPIKE 2026-12-21: each pattern keeps its own stack space. Without this the compiler merges them all into main() and adds their
// arrays together: with 19 patterns only 6 bytes were left between the stack and the screen memory.
#define PATTERN __attribute__((noinline))
#include "geo_state.h"  // SPIKE: the geometry patterns' state

//***********************************************************************************************************************************************
//**
//**                                                     VARIABLES GLOBALES
//**
//***********************************************************************************************************************************************

//input pins     
const uint8_t inputPin = 0; // Le numero de la pin analo d'entrée CV
//const uint8_t scalePin = 2; // Le numero de la pin du boutton de scale utilisé aussi pour faire défiler le menu textuel, enlevé pour DU et Vector
const uint8_t samplePin = 3; // Le numero de la pin du boutton de sample urilisé aussi pour valider le choix du sous programme dans le menu textuel
const uint8_t menuPin = 4; //le numéro du pin pour la selection dans le menu
const uint8_t trigIn = 6; //le numéro du pin pour l'entrée Trig

// SPIKE: button wiring. The FR4 code reads a pressed button as HIGH (INPUT, resistor on the board);
// the 26' reads it as LOW (INPUT_PULLUP). Set FR4_BUTTONS to 0 for 26'-style buttons.
#define FR4_BUTTONS 1

// SPIKE 2026-12-21: the last pattern in the menu (MENU wraps back to 0 after it)
#define MENU_LAST 18

#if FR4_BUTTONS
#define BTN_DOWN HIGH
#define BTN_MODE INPUT
#else
#define BTN_DOWN LOW
#define BTN_MODE INPUT_PULLUP
#endif

//pour les boutons poussoirs
uint8_t variable_couleur = 0 ;     
uint8_t memoireBoutonCouleur=0;
uint8_t fm_BoutonCouleur=0;
//
int modeVector = 0; // pour le switch case de Vector
int valVector = 0; // Pin 13 HIGH/LOW Status
int butStateVector = 0; // Last Button State
int modeStateVector = 0; // Last Mode State

//Pour l'oscilloscope
// SPIKE 2026-12-21: the old oscilloscope's settings (graph offsets, scale, sampleSize, timing) removed with it.
const int graphWidth = 102;      // readings per sweep (lectureADC and the oscilloscope)

int minValue, maxValue, avgValue; // avgValue: the CV, 0..1023. min/maxValue: the oscilloscope's auto-fit range

uint8_t data[graphWidth];   // SPIKE 2026-12-21: was int; readings kept as 0..255 (ADC >> 2), frees 102 bytes of RAM
// uint8_t dispY[graphWidth];  SPIKE 2026-12-20: removed (102 bytes of RAM); the oscilloscope clears the screen every time anyway

// pour la gestion de la bibliothèque TVout
TVout TV;


//pour le timer 0
//compteur principal ct comme compteur timer, sur DU passé de uint16_t à uint8_t
uint8_t ct0 ;
uint8_t ct1 ;
uint8_t ct2 ;
uint8_t ct3 ;
uint8_t ct4 ;
uint8_t ct5 ;
uint8_t ct6 ;
uint8_t ct7 ;

//compteur relair cr
uint8_t cr0 ;
uint8_t cr1 ;
uint8_t cr2 ;
uint8_t cr3 ;
uint8_t cr4 ;
uint8_t cr5 ;
uint8_t cr6 ;
uint8_t cr7 ;

//commutateur des compteur relais
//intervient en ISR et en loop
uint8_t commutateurCompteur=0;

//permet une gestion du defilement des lignes
uint8_t ecart;

//compteur en timer0 à la fréquence réelle
uint16_t compteurISRglobal ;

// SPIKE 2026-12-20: countdown (61 Hz ticks) for the pattern number shown after a MENU press
volatile uint8_t numFrames = 0;

uint8_t blackScreen;         // variable for reading the Trig Input status //************************************


  volatile int x1 = 0;  //Volatile pour Pattern Vecteur Y
  volatile int y1 = 0;
  volatile int x2 = 0;
  volatile int y2 = 0;


//***********************************************************************************************************************************************
//**
//**                                                    INITIALISATION
//**
//***********************************************************************************************************************************************

void setup()
{
  //    TIMER 0  61Hz
  //......................

  cli();//stop interrupts

  TCCR0A = 0;// set entire TCCR2A register to 0
  TCCR0B = 0;// same for TCCR2B
  TCNT0  = 0;//initialize counter value to 0
  // set compare match register for 2khz increments
  OCR0A = 255;// = (must be <256)
  // turn on CTC mode
  TCCR0A |= (1 << WGM01);
  // Set CS10 and CS12 bits for 1024 prescaler
  TCCR0B |= (1 << CS12) | (1 << CS10);  
  // enable timer compare interrupt
  TIMSK0 |= (1 << OCIE0A);

  //f=arduino clock sppeed/ ( prescaler * (compar match register +1) ) = 61.0351Hz
  
  //pour les boutons poussoirs 
  //pinMode(scalePin, INPUT);               // Initialize la pin du boutton comme une entree, enlevé pour DU et Vector
// Boutons tactiles normalement ouverts, câblés entre la pin et GND.
// Repos = HIGH ; appui = LOW.
pinMode(samplePin, BTN_MODE);
pinMode(menuPin, BTN_MODE);

// Entrée Eurorack inchangée : ne pas activer son pull-up ici.
pinMode(trigIn, INPUT);

  //initialisation de la bibliothèque TV: NTSC ou PAL
  // TV.begin(PAL,120,96);

  TV.begin(NTSC,120,96);                                     //°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°Reso changée NTSC 120,96

  intro(); //Appelle de la fonction ""intro"                                                                                            °°°INTRO°°°

  //pour l'oscilloscope sur DU fonction cleargraph et drawscale enlevé. Cleargraph remplacé par fonction blackscreen du debug switch

  //selection du pattern de démarrage en EEPROM
  variable_couleur = EEPROM.read(0);
  if (digitalRead(menuPin) == BTN_DOWN) variable_couleur = 0;  // SPIKE: MENU held at power-up = start on pattern 0
  numFrames = 75; // SPIKE: show which pattern it starts on

   //ou par choix programmé:
 //variable_couleur=0; //permet de démarrer ou on veut dans le switch case °°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°

  //mise ne route TIMER 0
  sei();

}


//***********************************************************************************************************************************************
//**
//**                                                    INITIALISATION DE L OSCILLOSCOPE
//**
//**                                 **********     OSCILLOSCOPE       fonction secondaire      **********
//**
//**
//***********************************************************************************************************************************************



//..............................................................................
// Credit: initADC, readFast and waitFor come from "TVout-Oscilloscope v1.1", (c) Juerg Wullschleger 2011,
// http://creativecommons.org/licenses/by/3.0/ (fast analog reading based on code by Anatoly Kuzmenko). Modified here.
//                                  initADC
void initADC(int speed)
{
  // speed == 1: normal analogread.
  // speed in [-4,0]: faster (-4 is the fastest)

  ADCSRA = 0x87; //default
  if ( speed >= 1 ) ADCSRA = 0x87;   // turn on adc, freq  = 1/128,  125 kHz. 
  if ( speed == 0 ) ADCSRA = 0x86;   // turn on adc, freq  = 1/64,   250 kHz. 
  if ( speed == -1 ) ADCSRA = 0x85;   // turn on adc, freq  = 1/32,   500 kHz. 
  if ( speed == -2 ) ADCSRA = 0x84;   // turn on adc, freq  = 1/16 ,    1 MHz. 
  if ( speed == -3 ) ADCSRA = 0x83;   // turn on adc, freq  = 1/8,      2 MHz. 
  if ( speed == -4 ) ADCSRA = 0x82;   // turn on adc, freq  = 1/4,      4 MHz. 
  // does not seem to work:
  // if ( speed == -5 ) ADCSRA = 0x81;   // turn on adc, freq  = 1/2,      8 MHz.  

  ADMUX = 0x40;
  ADCSRA |= (1<<ADSC);
  while(!(ADCSRA & 0x10));
}

//..............................................................................
//                                    resetADC
void resetADC()
{
  ADCSRA = 0x00;
}

//..............................................................................
//                                 readFast
void readFast(int speed)
{
  // fills array with data on analog-pin 0.
  // speed >= 1: sample "speed" times and take the adverage.
  // speed in [-4,0]: read faster (-4 is the fastest)

  uint8_t * data_ptr = data; // pointer to array (SPIKE: 8-bit now)

  volatile char i = graphWidth; // iterator in array, init with array size
  volatile int val = 0, sum;

  initADC(speed);

  // (SPIKE: startTime removed)
  if(speed > 1){
    ADCSRA |= (1<<ADSC); // start reading the first value
    do{
      sum = 0;
      for(int j=0; j<speed; j++){
        while(!(ADCSRA & 0x10)); // wait for output
        val = ADCL;  // read out low data bits
        val += (ADCH << 8); // read out high data bits
        ADCSRA |= (1<<ADSC); // already start reading the next value for more speed
        sum += val;
      }
      *data_ptr++ = (sum / speed) >> 2;
    }
    while(--i);
  }
  else{
    ADCSRA |= (1<<ADSC); // start reading the first value
    do{
      while(!(ADCSRA & 0x10));
      val = ADCL;
      val += (ADCH << 8);
      ADCSRA |= (1<<ADSC); // already start reading the next value for more speed
      *data_ptr++ = val >> 2;
    }
    while(--i);
  }
  resetADC();
}

//..............................................................................
//                                       waitFor
void waitFor(int speed, int threshold)
{
  volatile int val = 0;

  initADC(speed);

  boolean wasLow = false;
  ADCSRA |= (1<<ADSC); // start reading first value
  for(int w=0 ; w<400 ; w++){
    while(!(ADCSRA & 0x10));
    val = ADCL;
    val += (ADCH << 8);
    ADCSRA |= (1<<ADSC); // already start reading next value for more speed
    if(val < threshold){
      wasLow = true;
    }
    else if((val > threshold) && wasLow){
      break;
    }
  }
  resetADC();
}












//..............................................................................                        
//                           PAS DANS UNE FONCTION
//                   lecture de bouton poussoir archaïque




//***********************************************************************************************************************************************
//**
//**                                                    TIMER 0
//**
//***********************************************************************************************************************************************


ISR(TIMER0_COMPA_vect)
{

  //    rappel variables globales
  //.................................
  //détermine l'écartement entre les différente ligne 
  //max = 10
  //mini = 7
  //c'est un uint8_t    "ecart"
  // en uint16 compteurISRglobal


  //  variables locales
  //..........................
  static uint8_t ISRcompteur ;
  ISRcompteur ++;
  const uint8_t compareMatchRegister = 2; 



  //pour une autres fonction d'affichage
  //.......................................
  compteurISRglobal ++ ;
  if (numFrames) numFrames-- ; // SPIKE: pattern number countdown


  //   DIVISION DE FREQUENCE  
  //.................................
  //ici on virtualise le timer en implémentant un timer dans le timer.... :)

  if (ISRcompteur >  compareMatchRegister )
  {
    //A partir de là tout est virtualisé !!    :)
    // differents compteur sur timer 0
    //ct0 est le compteur "maitre" c'est de lui que viennent les autres compteurs
    ct0 ++ ;

    //          explications
    //........................................

    //il y a 2 groupes de compteurs, u ngroupe principal et un groupe de relais
    //le groupe principal est composé de 8 compteurs ct0 à ct7 (ct comme compteur timer)
    //ceux ci démarrre à interval régulier "ecart"
    //ces  compteurs sont remis à "0" quand le premier atteint la reinitialisation du Compteur "reInitialisation"

    //le groupe de relai est composé de compteurs; il servent à combler les "trous" laissés par la remise à zero des compteur du groupe principal
    //ils commence quand le "commutateurCompteur" passe à "1"
    //ils sont reinitialisé quand le dernier compteur atteint le "reInitialisation"  
    //ils sont synchronisés au groupe principal quand démarre le un compteur principal  
    //ils sont nommés cr (cr comme compteur relais) 

    //  l'initialisation des compteur principaux et compteur relais pilote
    //......................................................................
    if (ct0 > ecart*1)
    {
      ct1 ++;

    }
    if (ct0 > ecart*2)
    {
      ct2 ++;

    }
    if (ct0 > ecart*3)
    {
      ct3 ++;  

    }
    if (ct0 > ecart*3)
    {
      ct4 ++;  

    }
    if (ct0 > ecart*4)
    {
      ct5 ++; 
      commutateurCompteur=1;  
    }
    if (ct0 > ecart*5)
    {
      ct6 ++; 

    }
    if (ct0 > ecart*6)
    {
      ct7 ++; 

    } 

    //  l'initialisation des compteur  relais pilote
    //....................................................
    if (1 == commutateurCompteur)
    {
      cr0 ++;
    }
    if (cr0 > ecart*1)
    {
      cr1 ++;
    }
    if (cr0 > ecart*2)
    {
      cr2 ++;
    }
    if (cr0 > ecart*3)
    {
      cr3 ++;
    }
    if (cr0 > ecart*4)
    {
      cr4 ++;
    }
    if (cr0 > ecart*5)
    {
      cr5 ++;
    }

    // ré initialisation des variables
    //...................................

    //il faut reajuster le delai minimal lorsque l'on touche à l'"ecart" entre les lignes 
    //c'est la raison pour laquelle on multiple ecart par 4 avec "ecart<<2"
    //on ne peut dépasser une valeur maximal sinon les ligne viennent de tout en haut de l'écran
    //par calcul on obtient le mini  ctx*ctx/32=40 quand y=90

    const uint8_t reInitialisation =  ( ( ecart << 2 ) + 44 );

    if (ct0 >=   reInitialisation  )
    {
      ct0=0;  
      ct1=0;
      ct2=0;
      ct3=0;  
      ct4=0;
      ct5=0;
    }

    if ( ( cr0 >= reInitialisation )   )
    {
      cr0=0; 
      cr1=0;
      cr2=0;
      cr3=0;
      cr4=0;
      cr5=0;
      commutateurCompteur=0; 
    }

    //remise à zero du compteur 60Hz
    ISRcompteur = 0;

  }
}




//***********************************************************************************************************************************************
//**
//**                                                    PROGRAMME PRINCIPAL
//**
//***********************************************************************************************************************************************

void loop()
{
  // Lecture du bouton MENU à chaque boucle.
  BoutonPoussoir();

  // SPIKE 2026-12-21: the GEOMETRIES set (mock-ups/geometries_module.html). Nothing from the 26' or Cyberpunk.
  switch(variable_couleur)
  {
    case 0:  wireframe();      break;   // card A
    case 1:  ripples();        break;   // card C
    case 2:  harmonograph();   break;   // card I
    case 3:  moireFans();      break;   // card R
    case 4:  ribbon();         break;   // card U
    case 5:  phaseLoop();      break;   // card V4
    case 6:  stringArt();      break;   // card V6
    case 7:  truchet();        break;   // card G1
    case 8:  polygonWhirl();   break;   // card G3
    case 9:  polarTrace();     break;   // card P    (SPIKE: in place of Fractal curves)
    case 10: maurerRose();     break;   // card G8   (SPIKE: Torus knot taken out, too like the Harmonograph)
    case 11: epicycles();      break;   // card N1
    case 12: compassRuler();   break;   // card E1
    case 13: goldenSpiral();   break;   // card E3
    case 14: moebius();        break;   // card E5
    case 15: shapeBreather();  break;   // card E6
    case 16: tesseract();      break;   // card G6
    case 17: waveRidges();     break;   // card N4
    case 18: circlePacking();  break;   // card N3   (SPIKE: the one to drop if room runs out)

    default:
      // Pas normal, on repart au début
      variable_couleur = 0;
  }
}

// SPIKE 2026-12-20: the pattern number in the top-left corner for about 1.2 s after MENU, then erased.
// Drawn pixel by pixel from a tiny 3x5 font (TVout's print used too much of the Nano's little stack and
// killed the video). Each digit = 15 bits, rows top to bottom, 3 bits a row (bit 2 = left pixel).
// SPIKE 2026-12-21: the same table, now with A-F, > and # after the digits (the cyberpunk patterns' hex text)
const uint16_t font3x5[18] PROGMEM = {
  0x7B6F, 0x2C97, 0x73E7, 0x72CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF,   // 0-9
  0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4,                                   // A-F
  0x4454, 0x5F7D                                                                    // > #
};
// SPIKE 2026-12-21: the title above the logo in plain 5x7 letters (no L33T, no typing): EUKLEIDES StP
// Each letter 7 rows, top first, 5 bits a row (bit 4 = left pixel). 255 = space.
const uint8_t font5x7[9][7] PROGMEM = {
  {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},   // E
  {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},   // U
  {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},   // K
  {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},   // L
  {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},   // I
  {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},   // D
  {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},   // S
  {0x04, 0x04, 0x0E, 0x04, 0x04, 0x04, 0x03},   // t
  {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},   // P
};
const uint8_t titleLine[13] PROGMEM = { 0, 1, 2, 3, 0, 4, 5, 0, 6, 255, 6, 7, 8 };
#define G_PROMPT 16
#define G_HASH 17

void drawDigit3x5(uint8_t x, uint8_t d)
{
  const uint16_t bits = pgm_read_word(&font3x5[d]);
  for (uint8_t i = 0; i < 15; i++)
  {
    if (bits & (0x4000 >> i)) TV.set_pixel(x + (i % 3), 1 + (i / 3), 1);
  }
}

void showPatternNumber()
{
  static boolean shown = false;
  if (numFrames)
  {
    TV.draw_rect(0, 0, 9, 6, 0, 0); // a black box behind it
    if (variable_couleur >= 10) drawDigit3x5(1, variable_couleur / 10);
    drawDigit3x5(5, variable_couleur % 10);
    shown = true;
  }
  else if (shown)
  {
    TV.draw_rect(0, 0, 9, 6, 0, 0); // time's up: erase it
    shown = false;
  }
}


//************************************************************************************************************************************************************************************************
//**
//**                                                    LOGICIELS SECONDAIRES
//**
//************************************************************************************************************************************************************************************************





//****************************************************BASIC: INTRO + OSCILLOSCPE*******************************************************************
//*************************************************************************************************************************************

//                                          "intro" fait descendre TVOlogo, rangé dans le void loop. NB: Le bitmap nommé Vector affiche FR-4 dans le kit de Telewizor FR-4
//.........................................................................................................................................
//******************************************************************************************************************************************

// SPIKE 2026-12-21: triangle, square, circle for the title's ruled line: 9 rows each, 9 bits a row (bit 8 = left pixel)
const uint16_t titlePoly[3][9] PROGMEM = {
  { 0x010, 0x028, 0x028, 0x044, 0x044, 0x082, 0x082, 0x101, 0x1FF },
  { 0x000, 0x0FF, 0x081, 0x081, 0x081, 0x081, 0x081, 0x081, 0x0FF },
  { 0x038, 0x0C6, 0x082, 0x101, 0x101, 0x101, 0x082, 0x0C6, 0x038 }
};
const uint8_t polyX[3] PROGMEM = { 36, 55, 75 };

void intro() {
  unsigned char w,l,wb;
  int index;
  w = pgm_read_byte(LOGORAZ);
  l = pgm_read_byte(LOGORAZ+1);


  if (w&7)
    wb = w/8 + 1;
  else
    wb = w/8;
  index = wb*(l-1) + 2;
  for ( unsigned char i = 1; i < l; i++ ) {
    TV.bitmap((TV.hres() - w)/2,0,LOGORAZ,index,w,i);
    index-= wb;

    TV.delay_frame(2);   // SPIKE 2026-12-21: was 5 (the draw-in now ~1 s instead of ~2.6 s)
  }
  for (unsigned char i = 0; i < (TV.vres() - l)/2; i++) {
    TV.bitmap((TV.hres() - w)/2,i,LOGORAZ);

    TV.delay_frame(5); //              Descente Logo

  }

  for (uint8_t k = 0; k < 13; k++)                               // SPIKE: EUKLEIDES StP, plain, all at once (13 letters x 6 px, centred)
  {
    const uint8_t g = pgm_read_byte(&titleLine[k]);
    if (g == 255) continue;
    for (uint8_t r = 0; r < 7; r++)
    {
      const uint8_t bits = pgm_read_byte(&font5x7[g][r]);
      for (uint8_t c = 0; c < 5; c++) if (bits & (0x10 >> c)) TV.set_pixel(21 + k * 6 + c, 12 + r, 1);
    }
  }
  for (uint8_t w = 1; w <= 40; w++) { TV.set_pixel(60 - w, 25, 1); TV.set_pixel(59 + w, 25, 1); if (!(w & 1)) TV.delay_frame(1); }   // a ruled line drawn out from the middle
  for (uint8_t k = 0; k < 3; k++)                                // SPIKE: three little shapes threaded on the line, one by one
  {
    TV.delay_frame(12);
    const uint8_t x = pgm_read_byte(&polyX[k]);
    for (uint8_t r = 0; r < 9; r++)
    {
      const uint16_t bits = pgm_read_word(&titlePoly[k][r]);
      for (uint8_t c = 0; c < 9; c++) TV.set_pixel(x + c, 21 + r, (bits >> (8 - c)) & 1);   // (also blanks the line inside)
    }
  }
  TV.delay_frame(64);                                            // (was 100: the startup takes as long as before)


 TV.bitmap(7,60,LOGOVECTOR);

  TV.delay_frame(200);

  TV.clear_screen();
}


void BoutonPoussoir()
{
  const uint8_t lectureBPcouleur = digitalRead(menuPin);

  // INPUT_PULLUP :
  // LOW = bouton appuyé
  // HIGH = bouton relâché

  if ((memoireBoutonCouleur == LOW) && (lectureBPcouleur == BTN_DOWN))
  {
    // Premier passage pendant l’appui.
    memoireBoutonCouleur = HIGH;
    fm_BoutonCouleur = HIGH;
  }
  else if (lectureBPcouleur != BTN_DOWN)
  {
    // Bouton relâché : réarmement.
    memoireBoutonCouleur = LOW;
    fm_BoutonCouleur = LOW;
  }
  else if (memoireBoutonCouleur == HIGH)
  {
    // Bouton toujours maintenu : pas de nouvel incrément.
    fm_BoutonCouleur = LOW;
  }

  if (fm_BoutonCouleur == HIGH)
  {
    variable_couleur++;

    if (variable_couleur > MENU_LAST) // SPIKE: the last pattern's number
    {
      variable_couleur = 0;
    }

    numFrames = 75; // SPIKE: show the pattern number for about 1.2 s

    if (EEPROM.read(0) != variable_couleur)
    {
      EEPROM.write(0, variable_couleur);
    }
  }
}





//                                                        IMPLEMENTATION ADC
//                                                  renvoie "avgValue" de 0 à 1023 
//.........................................................................................................................................
//******************************************************************************************************************************************



void lectureADC()
{
  // SPIKE 2026-12-21: slimmed down. Every pattern only uses avgValue (0..1023): the average of 102 quick readings
  // at CV IN, taken exactly as before (readFast at the fastest ADC speed). The old timing, min/max and slow-timebase
  // code belonged to the old oscilloscope and is gone.
  readFast(-4);
  uint16_t sum = 0;                                   // 102 x 255 = 26010: fits
  for (uint8_t i = 0; i < graphWidth; i++) sum += data[i];
  avgValue = (int)(((uint32_t)sum << 2) / graphWidth);
}

// the CV as Brett1 read it on the 26': 0..63
uint8_t brettCV()
{
  lectureADC();
  return (uint8_t)(avgValue >> 4);
}

uint16_t rnd16State = 0xBEEF;
uint8_t rnd8()                                               // quick random (random() is slow)
{
  rnd16State ^= rnd16State << 7; rnd16State ^= rnd16State >> 9; rnd16State ^= rnd16State << 8;
  return (uint8_t)rnd16State;
}

uint8_t cvSpan(uint8_t v)                                    // 0..28 from the CV, as in landing
{
  return (v < 26) ? 0 : (v > 54) ? 28 : v - 26;
}

// SPIKE 2026-12-21: SHARED SCRATCH MEMORY. Only one pattern runs at a time, so the patterns that need memory share
// this one block instead of each keeping its own (RAM is the Nano's tightest limit). Every pattern that uses it
// calls scratchFresh() each frame: it is true on the pattern's first frame after a switch, to set its part up again.
uint8_t scratch[144];  // 144: Circle packing (46 circles) is the biggest user
uint8_t scratchOwner = 255;
uint8_t fxInverted = 0;                                        // (fxHold's: is the picture inverted right now)
boolean scratchFresh()
{
  if (scratchOwner == variable_couleur) return false;
  scratchOwner = variable_couleur;
  fxInverted = 0;                                              // SPIKE: a new pattern starts the right way round
  return true;
}

// shared by the new patterns (only one runs at a time):
// trigEvent: true on a rising edge at TRIG IN; with no trig for 1 s, true every `every` calls by itself
uint8_t evLast = HIGH;
uint8_t lastFr = 0;                                            // the video frame of the last picture (trigEvent, elapsed)
uint16_t evIdle = 0;
boolean trigEvent(uint16_t every)
{
  const uint8_t t = digitalRead(trigIn);
  const boolean edge = (t == HIGH && evLast == LOW);
  evLast = t;
  if (edge) { evIdle = 0; return true; }
  // SPIKE 2026-12-22: counts video frames (60 a second), not pictures: the heavy patterns only draw 4 to 20 pictures a second,
  // so their own events came far too late (Polygon whirl ~100 s instead of 6). At most 30 at once (after FX or a switch).
  uint8_t el = (uint8_t)display.frames - lastFr; lastFr += el;
  evIdle += el > 30 ? 30 : el;
  if (evIdle >= 60 + every) { evIdle = 60; return true; }
  return false;
}
// fxHold: FX held = the picture inverted and paused (returns true while held: the pattern then does nothing)
boolean fxHold()
{
  if (digitalRead(samplePin) == BTN_DOWN) { if (!fxInverted) { TV.invert(); fxInverted = 1; } return true; }
  if (fxInverted) { TV.invert(); fxInverted = 0; }
  return false;
}
// a 64-step sine, -127..127 (one full turn)
const int8_t sin64[64] PROGMEM = {
  0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
  0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12
};
inline int8_t sinT(uint8_t i) { return (int8_t)pgm_read_byte(&sin64[i & 63]); }

//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-21: GEOMETRIES MODULE PATTERNS   (mock-ups/geometries_module.html)
//**
//**  Every pattern: CV 26..54 (SPIKE's LFO range) = the whole range. Trig = an event (rising edge); with nothing
//**  in trig, each one makes its own events. FX held = the picture inverted and paused (fxHold).
//**  Memory: each pattern keeps its state in the shared scratch block (set up again by scratchFresh()).
//**  Drawing: everything goes through px / ln / lnDot / fillB / ellArc, which never draw off the 120x96 screen
//**  (TVout's own line only checks x > 120 and y > 96, so x = 120 or y = 96 would already write past the screen).
//**
//************************************************************************************************************************************************************************************************

// ---------- drawing helpers, all clipped to the screen ----------
inline void px(int16_t x, int16_t y, uint8_t c) { if ((uint16_t)x < 120 && (uint16_t)y < 96) TV.set_pixel(x, y, c); }

uint8_t outCode(int16_t x, int16_t y) { return (x < 0) | ((x > 119) << 1) | ((y < 0) << 2) | ((y > 95) << 3); }

// cut a line to the screen (Cohen-Sutherland); false = all of it is off screen
boolean clipLn(int16_t &x0, int16_t &y0, int16_t &x1, int16_t &y1)
{
  uint8_t a = outCode(x0, y0), b = outCode(x1, y1);
  while (a | b)
  {
    if (a & b) return false;                             // all of it off screen
    const uint8_t o = a ? a : b;
    int16_t x, y;
    if (o & 8)      { x = x0 + (int32_t)(x1 - x0) * (95 - y0) / (y1 - y0); y = 95; }
    else if (o & 4) { x = x0 + (int32_t)(x1 - x0) * (0 - y0) / (y1 - y0);  y = 0; }
    else if (o & 2) { y = y0 + (int32_t)(y1 - y0) * (119 - x0) / (x1 - x0); x = 119; }
    else            { y = y0 + (int32_t)(y1 - y0) * (0 - x0) / (x1 - x0);   x = 0; }
    if (o == a) { x0 = x; y0 = y; a = outCode(x0, y0); } else { x1 = x; y1 = y; b = outCode(x1, y1); }
  }
  return true;
}

// a straight line, cut to the screen first, then drawn by TVout
void ln(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
  if (clipLn(x0, y0, x1, y1)) TV.draw_line(x0, y0, x1, y1, c);
}

// SPIKE 2026-12-21: the same, white only and about 3x quicker: walks through the screen memory with a pointer and a bit
// instead of working out each pixel's place. For the patterns that redraw everything in the blank gap (after wipe()).
// lnQ: both ends MUST be on the screen (0..119, 0..95). lnF: cut to the screen first.
void lnQ(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by)
{
  if (ax > bx) { uint8_t t = ax; ax = bx; bx = t; t = ay; ay = by; by = t; }   // always left to right
  uint8_t *p = display.screen + ay * 15 + (ax >> 3);
  uint8_t m = 0x80 >> (ax & 7);
  const int8_t dx = bx - ax, dy = by > ay ? by - ay : ay - by, sy = by > ay ? 15 : -15;
  if (dx >= dy)
  {
    int8_t e = dx >> 1;
    for (uint8_t n = dx + 1; n; n--) { *p |= m; m >>= 1; if (!m) { m = 0x80; p++; } e -= dy; if (e < 0) { e += dx; p += sy; } }
  }
  else
  {
    int8_t e = dy >> 1;
    for (uint8_t n = dy + 1; n; n--) { *p |= m; p += sy; e -= dx; if (e < 0) { e += dy; m >>= 1; if (!m) { m = 0x80; p++; } } }
  }
}

void lnF(int16_t ax, int16_t ay, int16_t bx, int16_t by) { if (clipLn(ax, ay, bx, by)) lnQ(ax, ay, bx, by); }

// wait for the blank gap, then wipe the screen
void wipe() { TV.delay_frame(1); memset(display.screen, 0, 1440); }

// video frames since the last picture (1..6): the new patterns move by time, so a slow picture doesn't slow them down
uint8_t elapsed()
{
  uint8_t el = (uint8_t)display.frames - lastFr; lastFr += el;
  return el < 1 ? 1 : el > 6 ? 6 : el;
}

// trigEvent counted in video frames instead of pictures
boolean trigFrames(uint8_t el, uint16_t every)
{
  const uint8_t t = digitalRead(trigIn);
  const boolean edge = (t == HIGH && evLast == LOW);
  evLast = t;
  if (edge) { evIdle = 0; return true; }
  evIdle += el;
  if (evIdle >= 120 + every) { evIdle = 120; return true; }
  return false;
}

// a dotted line: every other pixel
void lnDot(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
  const int16_t dx = abs(x1 - x0), dy = -abs(y1 - y0);
  const int8_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  int16_t e = dx + dy;
  for (uint8_t n = 0; ; n++)
  {
    if (!(n & 1)) px(x0, y0, c);
    if (x0 == x1 && y0 == y1) return;
    const int16_t e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}

// a filled box, w x h pixels
void fillB(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c)
{
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > 120) w = 120 - x;
  if (y + h > 96) h = 96 - y;
  if (w <= 0 || h <= 0) return;
  for (int16_t j = 0; j < h; j++) TV.draw_row(y + j, x, x + w - 1, c);
}

// an outlined box, w x h pixels
void boxB(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c)
{
  ln(x, y, x + w - 1, y, c); ln(x, y + h - 1, x + w - 1, y + h - 1, c);
  ln(x, y, x, y + h - 1, c); ln(x + w - 1, y, x + w - 1, y + h - 1, c);
}

// sine with 16384 steps a turn (sin64 with the steps in between filled in): -127..127
int16_t sinP(uint16_t ph)
{
  ph &= 16383;
  const uint8_t i = ph >> 8, f = ph & 255;
  const int16_t a = sinT(i), b = sinT(i + 1);
  return a + (((b - a) * (int16_t)f) >> 8);
}
inline int16_t cosP(uint16_t ph) { return sinP(ph + 4096); }

// an ellipse (or part of one) as n straight pieces, from angle a0 over span (16384 = a whole turn).
// dash > 0: only the pieces with (k % dash) < dash / 2 are drawn.
void ellArc(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t a0, uint16_t span, uint8_t n, uint8_t dash, uint8_t c)
{
  int16_t ox = cx + (cosP(a0) * rx) / 127, oy = cy + (sinP(a0) * ry) / 127;
  for (uint8_t k = 1; k <= n; k++)
  {
    const uint16_t a = a0 + (uint32_t)span * k / n;
    const int16_t x = cx + (cosP(a) * rx) / 127, y = cy + (sinP(a) * ry) / 127;
    if (!dash || (k % dash) < dash / 2) ln(ox, oy, x, y, c);
    ox = x; oy = y;
  }
}

// four corner brackets round a w x h box, each arm L pixels
void brackets(int16_t x, int16_t y, int16_t w, int16_t h, int16_t L, uint8_t c)
{
  const int16_t r = x + w - 1, b = y + h - 1;
  ln(x, y, x + L, y, c); ln(x, y, x, y + L, c); ln(r, y, r - L, y, c); ln(r, y, r, y + L, c);
  ln(x, b, x + L, b, c); ln(x, b, x, b - L, c); ln(r, b, r - L, b, c); ln(r, b, r, b - L, c);
}

// the 3x5 font (font3x5, with the menu number's digits): 0-9, A-F, then > and #
void glyph(int16_t x, int16_t y, uint8_t g)
{
  const uint16_t bits = pgm_read_word(&font3x5[g]);
  for (uint8_t i = 0; i < 15; i++) if (bits & (0x4000 >> i)) px(x + i % 3, y + i / 3, 1);
}
void hexOut(int16_t x, int16_t y, uint16_t v, uint8_t n)   // n hex digits, 4 px apart
{
  for (uint8_t i = 0; i < n; i++) glyph(x + 4 * i, y, (v >> (4 * (n - 1 - i))) & 15);
}

uint8_t cvS() { return cvSpan(brettCV()); }               // the CV, 0..28 over SPIKE's LFO range

#define FX_PAUSE  if (fxHold()) { TV.delay_frame(1); return; }


//                                                     WIREFRAME (card A)
//  A spinning 3D wire shape in perspective: cube, pyramid, octahedron, star burst.
//  CV = spin speed. Trig = next shape (~every 2.5 s alone).
//  No clearing: each edge is taken off where it was and drawn where it is now, one edge at a time.
//  Scratch: angle, shape, the corners' last screen places.
//.........................................................................................................................................
const int8_t wireV[38][3] PROGMEM = {                            // corners, 64 = 1.0
  {-64,-64,-64}, {64,-64,-64}, {64,64,-64}, {-64,64,-64}, {-64,-64,64}, {64,-64,64}, {64,64,64}, {-64,64,64},      // cube 0-7
  {0,-83,0}, {-64,51,-64}, {64,51,-64}, {64,51,64}, {-64,51,64},                                                     // pyramid 8-12
  {0,-96,0}, {0,96,0}, {-96,0,0}, {96,0,0}, {0,0,-96}, {0,0,96},                                                     // octahedron 13-18
  {0,0,0}, {0,-102,0}, {0,102,0}, {-102,0,0}, {102,0,0}, {0,0,-102}, {0,0,102}, {64,64,64}, {-64,-64,-64}, {64,-64,64}, {-64,64,-64},  // star 19-29
};
const uint8_t wireE[42][2] PROGMEM = {                           // edges, corner numbers within the shape
  {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7},                                          // cube 0-11
  {0,1},{0,2},{0,3},{0,4},{1,2},{2,3},{3,4},{4,1},                                                                  // pyramid 12-19
  {0,2},{0,3},{0,4},{0,5},{1,2},{1,3},{1,4},{1,5},{2,4},{4,3},{3,5},{5,2},                                          // octahedron 20-31
  {0,1},{0,2},{0,3},{0,4},{0,5},{0,6},{0,7},{0,8},{0,9},{0,10},                                                     // star 32-41
};
const uint8_t wireShape[4][4] PROGMEM = { {0, 8, 0, 12}, {8, 5, 12, 8}, {13, 6, 20, 12}, {19, 11, 32, 10} };   // first corner, corners, first edge, edges

PATTERN void wireframe()
{
  WireS &S = *(WireS*)scratch;
  if (scratchFresh()) { S.a = 0; S.k = 0; S.n = 0; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean next = trigEvent(150);
  const uint8_t s = cvS();
  S.a += 26 + s * 11;                                            // 0.01 .. 0.12 radians a frame
  uint8_t nx[11], ny[11];
  const uint8_t v0 = pgm_read_byte(&wireShape[S.k][0]), nv = pgm_read_byte(&wireShape[S.k][1]);
  const uint8_t e0 = pgm_read_byte(&wireShape[S.k][2]), ne = pgm_read_byte(&wireShape[S.k][3]);
  const int16_t ca = cosP(S.a), sa = sinP(S.a), cb = cosP(S.a * 7 / 10), sb = sinP(S.a * 7 / 10);
  for (uint8_t i = 0; i < nv; i++)
  {
    const int16_t x = (int8_t)pgm_read_byte(&wireV[v0 + i][0]), y = (int8_t)pgm_read_byte(&wireV[v0 + i][1]), z = (int8_t)pgm_read_byte(&wireV[v0 + i][2]);
    const int16_t X = (x * ca - z * sa) / 127; int16_t Z = (x * sa + z * ca) / 127;   // turn round the up axis
    const int16_t Y = (y * cb - Z * sb) / 127; Z = (y * sb + Z * cb) / 127;         // and tip it
    nx[i] = 60 + (int32_t)X * 57 / (Z + 256); ny[i] = 48 + (int32_t)Y * 57 / (Z + 256);
  }
  TV.delay_frame(1);
  if (next || !S.n)                                              // a new shape: off with the whole old one first
  {
    if (S.n) TV.clear_screen();
    if (next && S.n) { S.k = (S.k + 1) & 3; S.n = 0; showPatternNumber(); return; }
    for (uint8_t e = 0; e < ne; e++) { const uint8_t i = pgm_read_byte(&wireE[e0 + e][0]), j = pgm_read_byte(&wireE[e0 + e][1]); ln(nx[i], ny[i], nx[j], ny[j], 1); }
  }
  else
    for (uint8_t e = 0; e < ne; e++)                             // edge by edge: off where it was, on where it is
    {
      const uint8_t i = pgm_read_byte(&wireE[e0 + e][0]), j = pgm_read_byte(&wireE[e0 + e][1]);
      ln(S.sx[i], S.sy[i], S.sx[j], S.sy[j], 0);
      ln(nx[i], ny[i], nx[j], ny[j], 1);
    }
  for (uint8_t e = 0; e < ne; e++) { const uint8_t i = pgm_read_byte(&wireE[e0 + e][0]), j = pgm_read_byte(&wireE[e0 + e][1]); ln(nx[i], ny[i], nx[j], ny[j], 1); }   // mend any cuts
  memcpy(S.sx, nx, nv); memcpy(S.sy, ny, nv); S.n = nv;
  showPatternNumber();
}


//                                                     RIPPLES (card C)
//  Drops land and send out a pair of rings that grow and fade away, up to 6 at once, like rain on a pond.
//  CV = how fast the rings spread. Trig = a drop at a random spot (~every 1.5 s alone).
//  No clearing: all the old rings off, then all the new ones on. Scratch: 6 drops (where, how big in 1/16 px).
//.........................................................................................................................................
void rippleRings(uint8_t x, uint8_t y, uint16_t r16, uint8_t c)
{
  const int16_t r = r16 >> 4;
  if (r16 == 0xFFFF || r >= 46) return;
  const uint8_t n = 8 + (r >> 1);
  ellArc(x, y, r, r, 0, 16384, n, 0, c);
  if (r > 6) { const int16_t r2 = r * 5 / 8; ellArc(x, y, r2, r2, 0, 16384, 8 + (r2 >> 1), 0, c); }
}

PATTERN void ripples()
{
  RippleS &S = *(RippleS*)scratch;
  if (scratchFresh()) { for (uint8_t d = 0; d < 6; d++) S.r[d] = 0xFFFF; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean drop = trigEvent(90);
  const uint8_t s = cvS();
  TV.delay_frame(1);
  // SPIKE 2026-12-21 (rack: "very blinky"): a drop's rings are only taken off and put back when they have grown
  // a whole pixel, one drop at a time; then all the rings are drawn again over any cuts.
  boolean moved = false;
  for (uint8_t d = 0; d < 6; d++) if (S.r[d] != 0xFFFF)
  {
    uint16_t r = S.r[d] + 5 + s * 26 / 28;
    if ((r >> 4) >= 46) r = 0xFFFF;
    if (r == 0xFFFF || (r >> 4) != (S.r[d] >> 4)) { rippleRings(S.x[d], S.y[d], S.r[d], 0); rippleRings(S.x[d], S.y[d], r, 1); moved = true; }
    S.r[d] = r;
  }
  if (drop)
  {
    uint8_t d = 0, oldest = 0;
    for (; d < 6; d++) { if (S.r[d] == 0xFFFF) break; if (S.r[d] > S.r[oldest]) oldest = d; }
    if (d == 6) { d = oldest; rippleRings(S.x[d], S.y[d], S.r[d], 0); }   // all busy: the biggest one goes
    S.x[d] = 15 + rnd8() % 90; S.y[d] = 12 + rnd8() % 72; S.r[d] = 0; moved = true;
  }
  if (moved) for (uint8_t d = 0; d < 6; d++) rippleRings(S.x[d], S.y[d], S.r[d], 1);   // mend any cuts
  showPatternNumber();
}


//                                                     HARMONOGRAPH (card I)
//  Two swinging pendulums steer a pen, like the Victorian drawing machine. The swing dies down, so the figure
//  spirals inward, then it starts again with a new push. Old lines fade slowly (2 random pixels off a frame).
//  CV = tuning between the two swings. Trig = a new push now (~every 10 s alone, or when the swing has died).
//  Scratch: 4 swing phases (in 1/256 steps), the swing's size, the pen.
//.........................................................................................................................................
void harmStart(HarmS &S)
{
  S.p1 = (uint32_t)rnd8() << 14; S.p3 = (uint32_t)rnd8() << 14; S.p2 = 0; S.p4 = 0;   // random starting phases
  S.amp = 65535; S.fresh = 1;
  TV.clear_screen();
}

PATTERN void harmonograph()
{
  HarmS &S = *(HarmS*)scratch;
  if (scratchFresh()) { TV.delay_frame(1); harmStart(S); }
  FX_PAUSE
  const boolean push = trigEvent(600);
  const uint8_t s = cvS();
  const uint32_t inc3 = 48922UL + (uint32_t)s * 71;              // 1.47 .. 1.53 x the first swing
  TV.delay_frame(1);
  if (push || S.amp < 3932) harmStart(S);
  px(rnd8() % 120, rnd8() % 96, 0); px(rnd8() % 120, rnd8() % 96, 0);   // the slow fade
  for (uint8_t k = 0; k < 6; k++)
  {
    S.p1 += 33280; S.p3 += inc3; S.p2 += inc3 * 2; S.p4 += 66893;   // 0.05 radians a step, x 1, f2, 2 f2, 2.01
    S.amp -= S.amp >> 9;                                          // x 0.998 a step
    const int32_t a = S.amp >> 8;
    const int16_t vx = 34 * sinP(S.p1 >> 8) + 14 * sinP(S.p2 >> 8), vy = 30 * sinP(S.p3 >> 8) + 12 * sinP(S.p4 >> 8);
    const uint8_t x = 60 + (int32_t)vx * a / 32385, y = 48 + (int32_t)vy * a / 32385;   // 127 x 255
    if (!S.fresh) ln(S.px, S.py, x, y, 1);
    S.fresh = 0; S.px = x; S.py = y;
  }
  showPatternNumber();
}


//                                                     MOIRE FANS (card R)
//  Two fans of straight lines spread from two points drifting round the screen; where they cross, shimmering
//  interference patterns slide around. CV = how many lines (sparse to dense). Trig = the fans swap to the sides.
//  No clearing: line by line, each old line goes off and its new one goes on. Scratch: 4 drift phases, last fan.
//.........................................................................................................................................
void moireFan(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by, uint8_t st, uint8_t k, uint8_t c)
{
  if (!k) for (uint8_t x = 0; x < 120; x += st) { ln(ax, ay, x, 95, c); ln(bx, by, x, 0, c); }
  else    for (uint8_t y = 0; y < 96; y += st)  { ln(ax, ay, 119, y, c); ln(bx, by, 0, y, c); }
}

PATTERN void moireFans()
{
  MoireS &S = *(MoireS*)scratch;
  if (scratchFresh()) { S.ph[0] = 0; S.ph[1] = 0; S.ph[2] = 1336000000UL; S.ph[3] = 668000000UL; S.k = 0; S.drawn = 0; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean swap = trigEvent(720);                             // SPIKE 2026-12-22: every 12 s
  const uint8_t s = cvS(), st = 10 - s * 7 / 28;
  S.ph[0] += 8812; S.ph[1] += 13619; S.ph[2] += 7210; S.ph[3] += 10415;   // 0.012 radians a frame x 1.1, 1.7, 0.9, 1.3
  const uint8_t ax = 60 + sinP(S.ph[0] >> 8) * 50 / 127, ay = 48 + sinP(S.ph[1] >> 8) * 40 / 127;
  const uint8_t bx = 60 + sinP(S.ph[2] >> 8) * 50 / 127, by = 48 + sinP(S.ph[3] >> 8) * 40 / 127;
  const uint8_t k = swap ? S.k ^ 1 : S.k;
  TV.delay_frame(1);
  if (!S.drawn || st != S.step || k != S.k)                      // a different fan: the old one off, the new one on
  {
    if (S.drawn) moireFan(S.ax, S.ay, S.bx, S.by, S.step, S.k, 0);
    moireFan(ax, ay, bx, by, st, k, 1);
  }
  else                                                           // only a fan whose point has moved a pixel
  {
    const boolean mA = (ax != S.ax || ay != S.ay), mB = (bx != S.bx || by != S.by);
    if (!mA && !mB) { showPatternNumber(); return; }
    if (!k) for (uint8_t x = 0; x < 120; x += st) { if (mA) { ln(S.ax, S.ay, x, 95, 0); ln(ax, ay, x, 95, 1); } if (mB) { ln(S.bx, S.by, x, 0, 0); ln(bx, by, x, 0, 1); } }
    else    for (uint8_t y = 0; y < 96; y += st)  { if (mA) { ln(S.ax, S.ay, 119, y, 0); ln(ax, ay, 119, y, 1); } if (mB) { ln(S.bx, S.by, 0, y, 0); ln(bx, by, 0, y, 1); } }
  }
  moireFan(ax, ay, bx, by, st, k, 1);                            // mend any cuts
  S.ax = ax; S.ay = ay; S.bx = bx; S.by = by; S.step = st; S.k = k; S.drawn = 1;
  showPatternNumber();
}


//                                                     RIBBON (card U)
//  A line whose two ends trace different looping paths, its last 14 places left behind as echoes, so it sweeps
//  out a twisting ribbon. CV = the twist between the two ends. Trig = a new figure (~every 5 s alone).
//  No clearing: the oldest echo goes off, the new one goes on, then all of them are drawn again over any cuts.
//  Scratch: time (1/256 steps), the figure, 14 echoes.
//.........................................................................................................................................
const uint8_t ribbonSets[4][4] PROGMEM = { {2, 3, 3, 2}, {1, 2, 3, 1}, {3, 4, 2, 5}, {2, 5, 4, 3} };

PATTERN void ribbon()
{
  RibbonS &S = *(RibbonS*)scratch;
  if (scratchFresh()) { S.t = 0; S.k = 0; S.n = 0; S.odd = 0; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  if (trigEvent(300)) S.k = (S.k + 1) & 3;
  const uint8_t s = cvS();
  S.t = (S.t + 8011) & 0xFFFFFF;                                 // 0.012 radians a frame (wraps after 4 turns: all the figures meet up)
  TV.delay_frame(1);
  if ((S.odd ^= 1))
  {
    const uint8_t a1 = pgm_read_byte(&ribbonSets[S.k][0]), b1 = pgm_read_byte(&ribbonSets[S.k][1]);
    const uint8_t a2 = pgm_read_byte(&ribbonSets[S.k][2]), b2 = pgm_read_byte(&ribbonSets[S.k][3]);
    const uint16_t tw = (uint16_t)s * 233;                       // 0 .. 2.5 radians
    const uint8_t x1 = 60 + sinP(((S.t * a1) >> 8)) * 55 / 127, y1 = 48 + sinP(((S.t * b1) >> 8) + 1304) * 44 / 127;
    const uint8_t x2 = 60 + sinP(((S.t * a2) >> 8) + tw) * 55 / 127, y2 = 48 + sinP(((S.t * b2) >> 8) + tw + 2608) * 44 / 127;
    if (S.n == 14) { ln(S.L[13][0], S.L[13][1], S.L[13][2], S.L[13][3], 0); S.n = 13; }   // the oldest off
    memmove(S.L[1], S.L[0], S.n * 4);
    S.L[0][0] = x1; S.L[0][1] = y1; S.L[0][2] = x2; S.L[0][3] = y2; S.n++;
    for (uint8_t i = 0; i < S.n; i++) ln(S.L[i][0], S.L[i][1], S.L[i][2], S.L[i][3], 1);
  }
  showPatternNumber();
}


//                                                     PHASE LOOP (card V4)
//  Point = (CV now, CV a moment ago), so a sine LFO traces an oval and a triangle makes a diamond, like an X/Y
//  scope with one input. The tail is the last 40 frames. Trig = a longer 'moment ago' (4, 8, 12, then 20 frames),
//  from a thin line to a round loop. No clearing: the tail's end goes off, the new piece on, the tail drawn again.
//  Scratch: the last 64 CV readings, the pen.
//.........................................................................................................................................
const uint8_t phaseLag[4] PROGMEM = { 4, 8, 12, 20 };
inline uint8_t phaseX(uint8_t v) { return 6 + v * 108 / 28; }
inline uint8_t phaseY(uint8_t v) { return 90 - v * 84 / 28; }

void phaseTail(PhaseS &S, uint8_t c)
{
  const uint8_t d = pgm_read_byte(&phaseLag[S.k]);
  for (uint8_t j = 0; j < 40; j++)
  {
    const uint8_t a0 = S.h[(S.i - j) & 63], a1 = S.h[(S.i - j - 1) & 63], b0 = S.h[(S.i - j - d) & 63], b1 = S.h[(S.i - j - 1 - d) & 63];
    ln(phaseX(a1), phaseY(b1), phaseX(a0), phaseY(b0), c);
  }
}

PATTERN void phaseLoop()
{
  PhaseS &S = *(PhaseS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { memset(S.h, s, 64); S.i = 0; S.k = 1; S.drawn = 0; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean lag = trigEvent(60000);                          // trig only
  TV.delay_frame(1);
  if (lag) { S.k = (S.k + 1) & 3; TV.clear_screen(); S.drawn = 0; }
  if (S.drawn)
  {
    const uint8_t d = pgm_read_byte(&phaseLag[S.k]);             // the tail's last piece off, and the pen
    const uint8_t a0 = S.h[(S.i - 39) & 63], a1 = S.h[(S.i - 40) & 63], b0 = S.h[(S.i - 39 - d) & 63], b1 = S.h[(S.i - 40 - d) & 63];
    ln(phaseX(a1), phaseY(b1), phaseX(a0), phaseY(b0), 0);
    fillB(S.penX - 1, S.penY - 1, 3, 3, 0);
  }
  S.i = (S.i + 1) & 63; S.h[S.i] = s;
  phaseTail(S, 1);
  const uint8_t d = pgm_read_byte(&phaseLag[S.k]);
  S.penX = phaseX(S.h[S.i]); S.penY = phaseY(S.h[(S.i - d) & 63]);
  fillB(S.penX - 1, S.penY - 1, 3, 3, 1);
  S.drawn = 1;
  showPatternNumber();
}


//                                                     STRING ART (card V6)
//  On each trig a thread is stretched between two edges, top to bottom, then left to right, and so on: one end
//  is the CV now, the other the CV at the last trig. With an LFO the threads build curved webs. After 48 threads
//  the screen wipes and starts again. With nothing in trig: a thread every half second. Scratch: count, last CV.
//.........................................................................................................................................
PATTERN void stringArt()
{
  StringS &S = *(StringS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { S.n = 0; S.last = s; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean step = trigEvent(30);
  TV.delay_frame(1);
  if (step)
  {
    if (S.n >= 48) { TV.clear_screen(); S.n = 0; }
    if (!(S.n & 1)) ln(s * 119 / 28, 0, S.last * 119 / 28, 95, 1);
    else            ln(0, s * 95 / 28, 119, S.last * 95 / 28, 1);
    S.last = s; S.n++;
  }
  showPatternNumber();
}


//                                                     TRUCHET TILES (card G1)
//  A grid of 10 x 8 tiles of 12 px, each holding two quarter circles that join their neighbours' into long
//  winding paths. Tiles flip one at a time, so the paths keep re-routing. CV = how fast tiles flip.
//  Trig = next style: quarter circles, diagonals, then both in a checkerboard (~every 8 s alone).
//  The tiles live on the screen; scratch keeps which way each one faces (80 bits).
//.........................................................................................................................................
const uint16_t truchetTile[4][12] PROGMEM = {
  { 0x060, 0x060, 0x040, 0x0C0, 0x180, 0xF03, 0xC0F, 0x018, 0x030, 0x020, 0x060, 0x060 },
  { 0x060, 0x060, 0x020, 0x030, 0x018, 0xC0F, 0xF03, 0x180, 0x0C0, 0x040, 0x060, 0x060 },
  { 0x800, 0x400, 0x200, 0x100, 0x080, 0x040, 0x020, 0x010, 0x008, 0x004, 0x002, 0x001 },
  { 0x001, 0x002, 0x004, 0x008, 0x010, 0x020, 0x040, 0x080, 0x100, 0x200, 0x400, 0x800 }
};

// SPIKE 2026-12-21 (rack: "sometimes ignores the button"): a tile is now written straight into the screen memory,
// 2 bytes a row, instead of 144 single pixels, so even redrawing all 80 tiles is quick and MENU is read in time.
void truchetDraw(TruchetS &S, uint8_t t)
{
  const uint8_t i = t % 10, j = t / 10;
  const uint8_t b = (S.g[t >> 3] >> (t & 7)) & 1;
  const uint8_t diag = (S.k == 1) || (S.k == 2 && ((i + j) & 1));
  const uint16_t *tile = truchetTile[(diag ? 2 : 0) + b];
  uint8_t *row = display.screen + (uint16_t)j * 12 * 15 + (i * 12) / 8;   // 15 bytes a screen row
  const boolean half = i & 1;                                    // odd tiles start halfway into a byte
  for (uint8_t r = 0; r < 12; r++, row += 15)
  {
    const uint16_t bits = pgm_read_word(&tile[r]);
    if (!half) { row[0] = bits >> 4; row[1] = (row[1] & 0x0F) | ((bits & 0x0F) << 4); }
    else       { row[0] = (row[0] & 0xF0) | (bits >> 8); row[1] = bits & 0xFF; }
  }
}

PATTERN void truchet()
{
  TruchetS &S = *(TruchetS*)scratch;
  const boolean fresh = scratchFresh();
  if (fresh) { for (uint8_t b = 0; b < 10; b++) S.g[b] = rnd8(); S.k = 0; S.acc = 0; }
  FX_PAUSE
  const boolean restyle = trigEvent(480);
  const uint8_t s = cvS();
  TV.delay_frame(1);
  if (fresh || restyle)
  {
    if (restyle) S.k = (S.k + 1) % 3;
    for (uint8_t t = 0; t < 80; t++) truchetDraw(S, t);
  }
  S.acc += 13 + (uint16_t)s * 18;                                // 0.05 .. 2 flips a frame
  while (S.acc >= 256)
  {
    S.acc -= 256;
    const uint8_t t = rnd8() % 80;
    S.g[t >> 3] ^= 1 << (t & 7);
    truchetDraw(S, t);
  }
  showPatternNumber();
}


//                                                     POLYGON WHIRL (card G3)
//  Fourteen shapes nested inside each other, each with its corners on the sides of the one round it, so the
//  corners trace spiral arms. It turns slowly. CV = the twist (squares inside squares to a tight spiral).
//  Trig = next shape: triangle, square, pentagon, hexagon (~every 6 s alone).
//  No clearing: shape by shape, the old one goes off and the new one on (the old one is worked out again from
//  the last turn and twist). Scratch: the turn, the shape, the last twist.
//.........................................................................................................................................
inline void whirlXY(const int16_t *P, uint8_t i, int16_t *x, int16_t *y) { *x = 60 + ((int32_t)P[i * 2] * 37 >> 11); *y = 48 + (P[i * 2 + 1] >> 6); }

void whirlStep(int16_t *P, uint8_t S, uint8_t f)                // corners slide along their sides by f/256
{
  const int16_t q0x = P[0], q0y = P[1];
  for (uint8_t i = 0; i < S; i++)
  {
    const uint8_t j = (i + 1 < S) ? i + 1 : 0;
    const int16_t bx = j ? P[j * 2] : q0x, by = j ? P[j * 2 + 1] : q0y;
    P[i * 2] += ((int32_t)(bx - P[i * 2]) * f) >> 8; P[i * 2 + 1] += ((int32_t)(by - P[i * 2 + 1]) * f) >> 8;
  }
}

void whirlLevel(const int16_t *O, const int16_t *N, uint8_t S, boolean old, uint8_t mode)   // mode 0: moved edges off+on, 1: all on
{
  for (uint8_t i = 0; i < S; i++)
  {
    const uint8_t j = (i + 1 < S) ? i + 1 : 0;
    int16_t a, b, c, d, e, f, g, h;
    whirlXY(N, i, &a, &b); whirlXY(N, j, &c, &d);
    if (mode == 0 && old)
    {
      whirlXY(O, i, &e, &f); whirlXY(O, j, &g, &h);
      if (a == e && b == f && c == g && d == h) continue;        // not moved a pixel: leave it
      ln(e, f, g, h, 0);
    }
    ln(a, b, c, d, 1);
  }
}

void whirlStart(int16_t *P, uint8_t S, uint16_t rot)
{
  for (uint8_t i = 0; i < S; i++) { const uint16_t a = rot + (uint32_t)i * 16384 / S - 4096; P[i * 2] = cosP(a) * 23; P[i * 2 + 1] = sinP(a) * 23; }   // radius 46 px
}

PATTERN void polygonWhirl()
{
  WhirlS &S = *(WhirlS*)scratch;
  if (scratchFresh()) { S.rot = 0; S.k = 1; S.drawn = 0; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean next = trigEvent(360);
  const uint8_t s = cvS(), f = 10 + s * 67 / 28;                 // 0.04 .. 0.30
  const uint16_t rot = S.rot + 26;                               // 0.01 radians a frame
  TV.delay_frame(1);
  if (next) { S.k = (S.k + 1) & 3; TV.clear_screen(); S.drawn = 0; }
  const uint8_t n = S.k + 3;
  int16_t O[12], N[12];
  whirlStart(O, n, S.rot); whirlStart(N, n, rot);
  int16_t B[12];                                                 // the level before, to mend straight away what this one cut
  for (uint8_t l = 0; l < 14; l++)
  {
    whirlLevel(O, N, n, S.drawn, 0);
    if (l) whirlLevel(B, B, n, false, 1);
    memcpy(B, N, sizeof B); whirlStep(O, n, S.f); whirlStep(N, n, f);
  }
  whirlStart(N, n, rot);
  for (uint8_t l = 0; l < 14; l++) { whirlLevel(N, N, n, false, 1); whirlStep(N, n, f); }   // mend any cuts
  S.rot = rot; S.f = f; S.drawn = 1;
  showPatternNumber();
}


//                                                     POLAR TRACE (card P)
//  Like an oscilloscope bent into a circle: the CV's last 64 readings go round a closed loop that slowly turns,
//  so an LFO becomes a flower or a cog. CV = the radius. Trig = petals: 1, 3 or 5 copies round the circle
//  (~every 12 s alone). No clearing: piece by piece, the old piece goes off and the new one on (the old loop is
//  worked out again from the last turn and the reading that was replaced), then the loop is drawn again over any
//  cuts. Scratch: 64 readings, newest, turn, petals, the replaced reading.
//.........................................................................................................................................
const uint8_t polarRep[3] PROGMEM = { 1, 3, 5 };

void polarPt(PolarS &S, uint8_t i, uint16_t rot, uint8_t slot, uint8_t slotVal, uint8_t rep, uint8_t j, int16_t *x, int16_t *y)
{
  const uint8_t idx = (uint8_t)((j & 63) * rep) & 63, at = (i - idx) & 63;
  const uint8_t v = (at == slot) ? slotVal : S.h[at];
  const uint16_t a = rot + (uint16_t)(j & 63) * 256;             // 64 points round the turn
  const int16_t r = 6 + v * 38 / 28;
  *x = 60 + (int32_t)cosP(a) * r * 6 / 635; *y = 48 + sinP(a) * r / 127;   // x stretched 1.2
}

PATTERN void polarTrace()
{
  PolarS &S = *(PolarS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { memset(S.h, s, 64); S.i = 0; S.rot = 0; S.k = 0; S.drawn = 0; TV.delay_frame(1); TV.clear_screen(); }
  FX_PAUSE
  const boolean petals = trigEvent(720);                             // SPIKE 2026-12-22: every 12 s
  TV.delay_frame(1);
  const uint8_t oi = S.i, orep = pgm_read_byte(&polarRep[S.k]);
  const uint16_t orot = S.rot;
  if (petals) S.k = (S.k + 1) % 3;
  S.i = (S.i + 1) & 63;
  const uint8_t replaced = S.h[S.i];                             // the oldest reading, about to go
  S.h[S.i] = s; S.rot += 26;                                     // 0.01 radians a frame
  const uint8_t rep = pgm_read_byte(&polarRep[S.k]);
  int16_t ox, oy, nx, ny;
  polarPt(S, oi, orot, S.i, replaced, orep, 0, &ox, &oy); polarPt(S, S.i, S.rot, 255, 0, rep, 0, &nx, &ny);
  for (uint8_t j = 1; j <= 64; j++)
  {
    int16_t ox1, oy1, nx1, ny1;
    polarPt(S, oi, orot, S.i, replaced, orep, j, &ox1, &oy1); polarPt(S, S.i, S.rot, 255, 0, rep, j, &nx1, &ny1);
    if (!S.drawn || ox != nx || oy != ny || ox1 != nx1 || oy1 != ny1)
    {
      if (S.drawn) ln(ox, oy, ox1, oy1, 0);
      ln(nx, ny, nx1, ny1, 1);
    }
    ox = ox1; oy = oy1; nx = nx1; ny = ny1;
  }
  for (uint8_t j = 1; j <= 64; j++) { int16_t x1, y1; polarPt(S, S.i, S.rot, 255, 0, rep, j, &x1, &y1); if (j > 1) ln(nx, ny, x1, y1, 1); nx = x1; ny = y1; }   // mend
  { int16_t x1, y1; polarPt(S, S.i, S.rot, 255, 0, rep, 1, &x1, &y1); ln(nx, ny, x1, y1, 1); }
  TV.draw_circle(60, 48, 2, 1);                                  // the middle (on screen)
  S.drawn = 1;
  showPatternNumber();
}


//                                                     EPICYCLES (card N1)
//  Four circles riding on each other's rims, each turning at its own speed, like the old planet machines. A pen
//  on the last one draws a looping figure (its last 44 places); the circles and arms stay in view.
//  CV = how fast the whole machine turns: the big wheel 2.4 (CV low or nothing patched) .. 28.8 radians a second.
//  (SPIKE: "1/4th the speed of the demo". The mock-up's LFO swings its outer wheels by CV x the time since the page
//  was opened, so they race: about 9 after 45 s. This matches that, without speeding up for ever.)
//  Trig = a new set of wheels (~every 14 s alone).
//  No clearing: the wheels and arms go off where they were and on where they are, the trail loses its oldest
//  piece and gains a new one, then the trail is drawn again over any cuts.
//  SPIKE 2026-12-21 (rack: "nowhere near as fast as the demo"): timed on an emulated Nano (_tools_nano_timing) it
//  only made 12 pictures a second. Now the sums are done while the screen is being shown and the drawing is short
//  enough for the blank gap between video frames: whole-number circles (TVout's own; the wheels can't reach the
//  edge of the screen), the places the wheels were are remembered, everything is drawn once a picture.
//  Scratch: wheel sizes and speeds, 4 turning angles, where the joints were, the trail.
//.........................................................................................................................................
static_assert(sizeof(EpiS) <= sizeof(scratch), "EpiS too big for scratch");
void epiWheels(EpiS &S, uint8_t c)                              // the moving circles and all the arms, where the joints are now
{
  TV.draw_circle(S.jx[1], S.jy[1], S.r[1], c);                   // (at most 48 + 22 + 16 + 8 = 94: always on screen)
  TV.draw_circle(S.jx[2], S.jy[2], S.r[2], c);
  for (uint8_t i = 0; i < 4; i++) ln(S.jx[i], S.jy[i], S.jx[i + 1], S.jy[i + 1], c);
}

void epiNew(EpiS &S)
{
  S.r[0] = 22; S.r[1] = 11 + rnd8() % 6; S.r[2] = 5 + rnd8() % 4; S.r[3] = 2 + rnd8() % 3;
  S.f[0] = 1; S.f[1] = -(int8_t)(2 + rnd8() % 3); S.f[2] = 3 + rnd8() % 4; S.f[3] = -(int8_t)(5 + rnd8() % 5);
  S.n = 0; S.head = 0; S.drawn = 0; S.turn = 255;                // 255: the trail's first point straight away
}

void epiJoints(EpiS &S, int8_t *x, int8_t *y)                   // the 4 wheel centres and the pen, from the angles
{
  x[0] = 60; y[0] = 48;
  for (uint8_t i = 0; i < 4; i++)
  {
    const int16_t c = cosP(S.ph[i]) * S.r[i], v = sinP(S.ph[i]) * S.r[i];
    x[i + 1] = x[i] + ((c + (c >> 3) + (c >> 5) + 64) >> 7);     // x stretched 1.15; shifts, as the Nano divides slowly
    y[i + 1] = y[i] + ((v + 64) >> 7);
  }
}

const uint8_t EPI_GAP = 160;                                     // a trail point each 0.06 radians of the big wheel
const uint8_t EPI_NEW = 25;                                      // at most this many new trail points a picture

PATTERN void epicycles()
{
  EpiS &S = *(EpiS*)scratch;
  if (scratchFresh()) { for (uint8_t i = 0; i < 4; i++) S.ph[i] = 0; S.lastF = display.frames; epiNew(S); }
  FX_PAUSE
  if (trigEvent(840)) epiNew(S);
  const uint16_t sp32 = 128 + cvS() * 1408U / 28;                  // CV = the whole machine's speed
  uint8_t el = (uint8_t)display.frames - S.lastF; S.lastF += el;
  if (el > 6) el = 6;                                            // video frames since the last picture (not after a pause)

  // the sums, done while the picture is on screen: turn the wheels in short steps, noting each trail point on the way
  uint16_t left = min((uint32_t)26 * el * sp32 / 32, (uint32_t)EPI_GAP * (EPI_NEW - 1));
  int8_t nx[5], ny[5];
  uint8_t *qx = data, *qy = data + EPI_NEW, nq = 0;              // (data[] is free between CV readings)
  for (;;)
  {
    const uint8_t need = S.turn >= EPI_GAP ? 0 : EPI_GAP - S.turn;
    const uint8_t d = min(left, (uint16_t)need);
    for (uint8_t i = 0; i < 4; i++) S.ph[i] += (int16_t)d * S.f[i];
    left -= d; S.turn += d;
    if (S.turn < EPI_GAP) break;                                 // nothing left to turn
    epiJoints(S, nx, ny);
    qx[nq] = constrain(nx[4], 0, 119); qy[nq] = constrain(ny[4], 0, 95); nq++;
    S.turn = 0;
  }
  epiJoints(S, nx, ny);
  const uint8_t penX = constrain(nx[4], 0, 119), penY = constrain(ny[4], 0, 95);

  // the drawing, in the blank gap
  TV.delay_frame(1);
  if (S.drawn)
  {
    epiWheels(S, 0);
    fillB(S.jx[4] - 1, S.jy[4] - 1, 3, 3, 0);                    // the old pen
    const uint8_t l = (S.head + S.n - 1) % 44;
    TV.draw_line(S.tx[l], S.ty[l], constrain(S.jx[4], 0, 119), constrain(S.jy[4], 0, 95), 0);   // the loose end, last trail point to pen
  }
  else TV.clear_screen();
  for (uint8_t k = 0; k < nq; k++)                               // the new trail points: the figure is the same length at any speed
  {
    if (S.n == 44)                                               // the trail's oldest piece off
    {
      const uint8_t a = S.head, b = a == 43 ? 0 : a + 1;
      TV.draw_line(S.tx[a], S.ty[a], S.tx[b], S.ty[b], 0);
      S.n--; S.head = b;
    }
    const uint8_t t = (S.head + S.n) % 44;
    S.tx[t] = qx[k]; S.ty[t] = qy[k]; S.n++;
  }
  memcpy(S.jx, nx, 5); memcpy(S.jy, ny, 5); S.drawn = 1;
  epiWheels(S, 1);
  fillB(nx[4] - 1, ny[4] - 1, 3, 3, 1);                          // the pen
  TV.draw_circle(60, 48, 22, 1);                                 // the big circle never moves: drawn again over any cuts
  uint8_t a = S.head;
  for (uint8_t q = 1; q < S.n; q++)                              // and the trail
  {
    const uint8_t b = a == 43 ? 0 : a + 1;
    TV.draw_line(S.tx[a], S.ty[a], S.tx[b], S.ty[b], 1);
    a = b;
  }
  TV.draw_line(S.tx[a], S.ty[a], penX, penY, 1);
  showPatternNumber();
}


//                                                     MAURER ROSE (card G8)
//  Points walk round a rose curve in big fixed jumps and straight lines join them, weaving a string-art lace one
//  thread a frame. When 120 threads are in it holds half a second, wipes and weaves again.
//  CV = the jump angle (each setting a different lace), read when a weave starts. Trig = next number of petals
//  (2 to 7) and a new weave (~every 6 s alone). Scratch: petals, jump, thread count, last point.
//.........................................................................................................................................
const uint8_t roseD[17] PROGMEM = { 19, 29, 31, 37, 39, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97 };

void rosePoint(uint8_t n, uint16_t deg, int8_t *X, int8_t *Y)
{
  const uint16_t th = (uint32_t)(deg % 360) * 16384 / 360;
  const int16_t r = sinP(n * th) * 44 / 127;
  *X = 60 + (int32_t)cosP(th) * r * 37 / 4064; *Y = 48 + sinP(th) * r / 127;   // x stretched 1.15
}

PATTERN void maurerRose()
{
  RoseS &S = *(RoseS*)scratch;
  const uint8_t s = cvS();
  const boolean fresh = scratchFresh();
  if (fresh) { S.n = 3; S.c = 0; }
  FX_PAUSE
  const boolean next = trigEvent(360);
  TV.delay_frame(1);
  if (next) { S.n = S.n >= 7 ? 2 : S.n + 1; S.c = 0; }
  if (S.c == 0)                                                  // a new weave
  {
    TV.clear_screen();
    S.d = pgm_read_byte(&roseD[s * 16 / 28]);
    rosePoint(S.n, 0, &S.px, &S.py);
  }
  if (S.c < 120)
  {
    int8_t x, y;
    rosePoint(S.n, (uint16_t)(S.c + 1) * S.d, &x, &y);
    ln(S.px, S.py, x, y, 1);
    S.px = x; S.py = y;
  }
  if (++S.c > 150) S.c = 0;
  showPatternNumber();
}


//************************************************************************************************************************************************************************************************
//**   SPIKE 2026-12-21, second round: Compass & ruler, Golden spiral, Moebius strip, Shape breather, Tesseract, Wave ridges, Circle packing.
//**   They move by time (elapsed() = video frames), at the mock-ups' own speeds. Most of them work out all their points while
//**   the picture is on screen, then wipe and redraw everything in the blank gap with the quick line (lnF), so nothing blinks.
//************************************************************************************************************************************************************************************************

//                                                     COMPASS & RULER (card E1)
//  Euclid's constructions drawn live: equilateral triangle, hexagon flower, square, pentagon + pentagram. The finished parts stay on
//  the screen; the compass's leg, the ruler's line on its way and the pencil are drawn inverted and taken off again the same way.
//  CV = how fast the hand draws. Trig = the next construction (by itself 2.5 s after one is finished).
//  Each step: { x0, y0, x1, y1, 0 } = a ruled line, or { x, y, start (256 a turn), sweep (64 a turn), radius } = a compass arc.
//.........................................................................................................................................
const int8_t buildOps[41][5] PROGMEM = {
  { -16, 9, 16, 9, 0 },
  { -16, 9, 0, 64, 32 },
  { 16, 9, -128, 64, 32 },
  { -16, 9, 0, -19, 0 },
  { 16, 9, 0, -19, 0 },
  { 0, 0, 0, 64, 22 },
  { 22, 0, -128, 64, 22 },
  { 11, 19, -85, 64, 22 },
  { -11, 19, -43, 64, 22 },
  { -22, 0, 0, 64, 22 },
  { -11, -19, 43, 64, 22 },
  { 11, -19, 85, 64, 22 },
  { 22, 0, 11, 19, 0 },
  { 11, 19, -11, 19, 0 },
  { -11, 19, -22, 0, 0 },
  { -22, 0, -11, -19, 0 },
  { -11, -19, 11, -19, 0 },
  { 11, -19, 22, 0, 0 },
  { -44, 0, 44, 0, 0 },
  { 0, 0, 0, 64, 30 },
  { -30, 0, -39, 19, 42 },
  { 30, 0, 89, 19, 42 },
  { 0, -42, 0, 42, 0 },
  { 0, -30, 30, 0, 0 },
  { 30, 0, 0, 30, 0 },
  { 0, 30, -30, 0, 0 },
  { -30, 0, 0, -30, 0 },
  { 0, 0, 0, 64, 38 },
  { -38, 0, 38, 0, 0 },
  { 0, -38, 0, 38, 0 },
  { 19, 0, -83, -11, 42 },
  { 0, -38, 36, -12, 0 },
  { 36, -12, 22, 31, 0 },
  { 22, 31, -22, 31, 0 },
  { -22, 31, -36, -12, 0 },
  { -36, -12, 0, -38, 0 },
  { 0, -38, 22, 31, 0 },
  { 22, 31, -36, -12, 0 },
  { -36, -12, 36, -12, 0 },
  { 36, -12, -22, 31, 0 },
  { -22, 31, 0, -38, 0 }
};
const uint8_t buildEnd[5] PROGMEM = { 0, 5, 18, 27, 41 };

int16_t stretch(int16_t v) { return (v * 37 + 16) >> 5; }         // x 1.15: the TV's pixels are taller than wide

void compassTemp(CompassS &S)                                    // the moving parts on or off (inverted)
{
  if (S.leg) ln(S.cx, S.cy, S.tx, S.ty, 2);
  ln(S.px, S.py, S.tx, S.ty, 2);
  for (uint8_t k = 0; k < 9; k++) px(S.tx - 1 + k % 3, S.ty - 1 + k / 3, 2);
}

PATTERN void compassRuler()
{
  CompassS &S = *(CompassS*)scratch;
  const uint8_t s = cvS();
  boolean next = false;
  FX_PAUSE                                                       // (first: with FX held at the switch, the set-up waits for the release)
  if (scratchFresh()) { S.k = 3; next = true; }
  const uint8_t el = elapsed();
  if (trigFrames(el, 60000) || S.hold > 150) next = true;
  if (next)
  {
    S.k = (S.k + 1) & 3; S.i = pgm_read_byte(&buildEnd[S.k]); S.p = 0; S.hold = 0; S.j = 0; S.on = 0;
    wipe();
  }
  else TV.delay_frame(1);
  if (S.on) { compassTemp(S); S.on = 0; }
  if (S.i >= pgm_read_byte(&buildEnd[S.k + 1])) S.hold += el;    // finished: look at it for a while
  else
  {
    int8_t o[5];
    memcpy_P(o, buildOps[S.i], 5);
    S.p += (uint16_t)el * (8 + s * 72 / 28);                     // 1/16 pixels along the line
    if (!o[4])                                                   // the ruler
    {
      const int16_t ax = 60 + stretch(o[0]), ay = 48 + o[1], dx = stretch(o[2] - o[0]), dy = o[3] - o[1];
      const uint8_t u = abs(dx), v = abs(dy);
      const uint16_t len = 16 * (u > v ? u + v / 3 : v + u / 3);
      if (S.p >= len) { ln(ax, ay, ax + dx, ay + dy, 1); S.p = 0; S.i++; }
      else
      {
        S.px = ax; S.py = ay; S.leg = 0;
        S.tx = ax + (int32_t)dx * S.p / len; S.ty = ay + (int32_t)dy * S.p / len;
        compassTemp(S); S.on = 1;
      }
    }
    else                                                         // the compass: straight pieces of 1/32 turn stay, the rest is on its way
    {
      const uint16_t len = (uint16_t)o[4] * abs(o[3]) * 11 / 7;  // the whole arc: 2 pi r sweep / 64, in 1/16 pixels
      const uint8_t n = abs(o[3]) / 2;
      const boolean done = S.p >= len;
      const uint16_t f = done ? n * 256 : (uint32_t)n * 256 * S.p / len;       // how far, in 1/256 pieces
      const int16_t cx = 60 + stretch(o[0]), cy = 48 + o[1];
      for (;;)                                                   // S.j pieces are in
      {
        const uint16_t g = min(f, (uint16_t)(S.j * 256 + 256));
        const uint16_t a0 = (uint16_t)(uint8_t)o[2] * 64;
        const uint16_t a1 = o[3] > 0 ? a0 + S.j * 512 : a0 - S.j * 512, a2 = o[3] > 0 ? a0 + g * 2 : a0 - g * 2;
        S.px = cx + stretch((cosP(a1) * o[4] + 64) >> 7); S.py = cy + ((sinP(a1) * o[4] + 64) >> 7);
        S.tx = cx + stretch((cosP(a2) * o[4] + 64) >> 7); S.ty = cy + ((sinP(a2) * o[4] + 64) >> 7);
        if (g < (uint16_t)(S.j * 256 + 256)) break;
        ln(S.px, S.py, S.tx, S.ty, 1);
        if (++S.j >= n) break;
      }
      if (done) { S.p = 0; S.j = 0; S.i++; }
      else { S.cx = cx; S.cy = cy; S.leg = 1; compassTemp(S); S.on = 1; }
    }
  }
  showPatternNumber();
}


//                                                     GOLDEN SPIRAL (card E3)
//  Golden rectangles, each cut into a square and a smaller golden rectangle a quarter turn further on, with the spiral through
//  them. Zooming in by the golden ratio while turning a quarter gives the same picture again, so it never ends.
//  CV = how fast you fall in. Trig = turn round: out instead of in (~every 15 s alone).
//.........................................................................................................................................
const int16_t goldPt[10][2] PROGMEM = { { -4796, 1132 }, { -4717, 333 }, { -4484, -435 }, { -4105, -1144 }, { -3596, -1764 }, { -2975, -2274 }, { -2267, -2652 }, { -1499, -2885 }, { -700, -2964 }, { -700, 1132 } };   // the quarter arc (0-8), the cut's other end (9), from the spiral's eye, x4096
const uint16_t goldQ[11] PROGMEM = { 11405, 7049, 4356, 2692, 1664, 1028, 636, 393, 243, 150, 93 };   // each level's size, 1/64 pixels

uint8_t *goldLine(GoldS &S, uint8_t m) { return m < 34 ? S.l[m] : data + (m - 34) * 4; }

PATTERN void goldenSpiral()
{
  GoldS &S = *(GoldS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { S.z = 0; S.out = 0; }
  FX_PAUSE
  const uint8_t el = elapsed();
  if (trigFrames(el, 900)) S.out = !S.out;
  const uint16_t d = el * (65 + (uint16_t)(s * 143U / 7));       // 16384 = one level
  S.z = (S.out ? S.z - d : S.z + d) & 16383;
  const uint16_t z = S.z >> 4;                                   // the golden ratio to the power z, x4096 (a curve through 3 points)
  const uint16_t g = 4096 + (uint32_t)z * (1968 + ((uint32_t)z * 564 >> 10)) / 4096;
  uint8_t m = 0;                                                 // the lines, worked out and cut to the screen beforehand:
  for (uint8_t k = 0; k < 11; k++)                               // 34 fit in scratch, 25 more in data[] (free between readings)
  {
    const uint16_t a = k * 4096 - (S.z >> 2);                    // (k = 4 is the middle level: 4 quarter turns)
    const int16_t q = (uint32_t)pgm_read_word(&goldQ[k]) * g >> 12;
    const int16_t c = (int32_t)cosP(a) * q >> 7, n = (int32_t)sinP(a) * q >> 7;
    int16_t ox = 0, oy = 0;
    const uint8_t step = k < 6 ? 1 : k < 8 ? 2 : 4;
    for (uint8_t j = 0; j <= 9; j += (j == 8 ? 1 : step))
    {
      const int16_t X = pgm_read_word(&goldPt[j][0]), Y = pgm_read_word(&goldPt[j][1]);
      const int16_t x = 60 + stretch(((int32_t)X * c - (int32_t)Y * n) >> 18), y = 48 + (((int32_t)X * n + (int32_t)Y * c) >> 18);
      if (j && m < 59)
      {
        int16_t ax = ox, ay = oy, bx = x, by = y;
        if (clipLn(ax, ay, bx, by)) { uint8_t *l = goldLine(S, m++); l[0] = ax; l[1] = ay; l[2] = bx; l[3] = by; }
      }
      ox = x; oy = y;
    }
  }
  wipe();
  for (uint8_t k = 0; k < m; k++) { const uint8_t *l = goldLine(S, k); lnQ(l[0], l[1], l[2], l[3]); }
  showPatternNumber();
}


//                                                     MOEBIUS STRIP (card E5)
//  A band with a half twist (one side, one edge) turning in space, 24 ribs flowing round it.
//  CV = how fast it turns. Trig = one more half twist: 1, 2, 3 (~every 12 s alone).
//.........................................................................................................................................
PATTERN void moebius()
{
  MoebS &S = *(MoebS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { S.a = 0; S.u = 0; S.k = 1; }
  FX_PAUSE
  const uint8_t el = elapsed();
  if (trigFrames(el, 720)) S.k = S.k >= 3 ? 1 : S.k + 1;
  S.a += el * (8 + s * 55 / 28);
  S.u += el * 26; if (S.u >= 683) S.u -= 683;
  const int8_t ca = cosP(S.a), sa = sinP(S.a);
  for (uint8_t i = 0; i < 24; i++)
  {
    const uint16_t u = S.u + (uint16_t)(i * 2048U) / 3, h = (u >> 1) * S.k;
    const int8_t cu = cosP(u), su = sinP(u), vr = (cosP(h) * 24 + 64) >> 7, vz = (sinP(h) * 24 + 64) >> 7;
    for (uint8_t e = 0; e < 2; e++)                              // the two ends of the rib
    {
      const int8_t w = e ? 64 + vr : 64 - vr, z0 = e ? vz : -vz;
      const int8_t x0 = (w * cu + 64) >> 7, y0 = (w * su + 64) >> 7;
      const int8_t y1 = (y0 * 94 - z0 * 87) >> 7, z1 = (y0 * 87 + z0 * 94) >> 7;   // tilted towards us
      const int16_t x2 = (x0 * ca - z1 * sa) >> 7, z2 = 256 + ((x0 * sa + z1 * ca) >> 7);
      S.p[i][e * 2] = 60 + x2 * 136 / z2; S.p[i][e * 2 + 1] = 48 + y1 * 118 / z2;
    }
  }
  wipe();
  for (uint8_t i = 0; i < 24; i++)
  {
    const uint8_t *a = S.p[i], *b = S.p[i == 23 ? 0 : i + 1];
    const uint8_t t = (i == 23 && (S.k & 1)) ? 2 : 0;            // after an odd number of half twists the edges change places
    lnQ(a[0], a[1], a[2], a[3]);
    lnQ(a[0], a[1], b[t], b[t + 1]);
    lnQ(a[2], a[3], b[2 - t], b[3 - t]);
  }
  showPatternNumber();
}


//                                                     SHAPE BREATHER (card E6)
//  Seven copies of one outline, one inside the other, turning against each other.
//  CV = how pointed it is: pebble, polygon, sharp star. Trig = more points: 3, 4, 5, 6, 8 (~every 14 s alone).
//.........................................................................................................................................
const uint8_t breathN[5] PROGMEM = { 3, 4, 5, 6, 8 };

PATTERN void shapeBreather()
{
  BreathS &S = *(BreathS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { S.r1 = S.r2 = 12288; S.k = 0; S.e = 112; }
  FX_PAUSE
  const uint8_t el = elapsed();
  if (trigFrames(el, 840)) S.k = S.k >= 4 ? 0 : S.k + 1;
  S.r1 += el * 20; S.r2 -= el * 12;
  S.e += ((int16_t)(s * 8) - S.e) / 4;                           // glides after the CV
  const uint8_t n = pgm_read_byte(&breathN[S.k]) * 2, in = 127 - (uint16_t)S.e * 79 / 224;
  for (uint8_t j = 0; j < n; j++)                                // the corners' directions, for the odd and the even copies
  {
    const uint16_t t = j * 16384UL / n;
    const uint8_t w = (j & 1) ? in : 127;
    S.d[0][j][0] = cosP(S.r1 + t) * w >> 7; S.d[0][j][1] = sinP(S.r1 + t) * w >> 7;
    S.d[1][j][0] = cosP(S.r2 + t) * w >> 7; S.d[1][j][1] = sinP(S.r2 + t) * w >> 7;
  }
  wipe();
  for (uint8_t q = 7; q > (n == 16 ? 2 : 0); q--)                // (8 points: the two smallest are a blob anyway)
  {
    const uint8_t rx = q * 243 >> 5, ry = q * 211 >> 5;
    const int8_t (*d)[2] = S.d[q & 1];
    uint8_t ox = 60 + ((d[n - 1][0] * rx + 64) >> 7), oy = 48 + ((d[n - 1][1] * ry + 64) >> 7);
    for (uint8_t j = 0; j < n; j++)
    {
      const uint8_t x = 60 + ((d[j][0] * rx + 64) >> 7), y = 48 + ((d[j][1] * ry + 64) >> 7);
      lnQ(ox, oy, x, y);
      ox = x; oy = y;
    }
  }
  showPatternNumber();
}


//                                                     TESSERACT (card G6)
//  A 4D cube (16 corners, 32 edges) turning in four dimensions, in perspective. SPIKE: a bit bigger than the first mock-up.
//  CV = how fast it turns through the 4th dimension. Trig = turn through another pair of axes (~every 10 s alone).
//.........................................................................................................................................
PATTERN void tesseract()
{
  TessS &S = *(TessS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh()) { S.a = 0; S.b = 0; S.k = 0; }
  FX_PAUSE
  const uint8_t el = elapsed();
  if (trigFrames(el, 600)) S.k = S.k >= 2 ? 0 : S.k + 1;
  S.a += el * (10 + s * 65 / 28); S.b += el * 9;
  const int8_t c = cosP(S.a) / 2, n = sinP(S.a) / 2, cb = cosP(S.b), sb = sinP(S.b);
  for (uint8_t i = 0; i < 16; i++)
  {
    int16_t q[3];
    for (uint8_t j = 0; j < 3; j++) q[j] = (i >> j) & 1 ? 63 : -63;
    const int8_t u = (i >> S.k) & 1 ? 1 : -1, w = i & 8 ? 1 : -1;
    q[S.k] = u * c - w * n;                                      // turned in the plane of axis k and the 4th
    const int16_t f = 381 - 2 * (u * n + w * c);                 // how far away in the 4th dimension
    for (uint8_t j = 0; j < 3; j++) q[j] = q[j] * 203 / f;
    const int16_t x = (q[0] * cb - q[2] * sb) / 127, z = 256 + (q[0] * sb + q[2] * cb) / 127;
    S.p[i][0] = 60 + x * 106 / z; S.p[i][1] = 48 + q[1] * 92 / z;
  }
  wipe();
  for (uint8_t i = 0; i < 16; i++)
    for (uint8_t b = 1; b < 16; b <<= 1)
      if (!(i & b)) lnQ(S.p[i][0], S.p[i][1], S.p[i | b][0], S.p[i | b][1]);
  showPatternNumber();
}


//                                                     WAVE RIDGES (card N4)
//  Sixteen lines from back to front with four peaks rolling through them; the nearer lines hide the ones behind.
//  CV = how tall the peaks rise. Trig = the peaks move to new places (~every 13 s alone).
//  Worked out in upright strips 8 pixels wide, each finished in a buffer (the ADC's data[], free between readings) and copied to
//  the screen in one go, so the screen is never wiped.
//.........................................................................................................................................
const uint8_t bell[28] PROGMEM = { 255, 253, 247, 238, 225, 210, 192, 174, 155, 135, 117, 99, 83, 68, 55, 44, 35, 27, 20, 15, 11, 8, 6, 4, 3, 2, 1, 1 };   // a bell curve, 8 steps to one width

PATTERN void waveRidges()
{
  RidgeS &S = *(RidgeS*)scratch;
  const uint8_t s = cvS();
  FX_PAUSE                                                       // (first: with FX held at the switch, the set-up waits for the release)
  const boolean fresh = scratchFresh();
  const uint8_t el = elapsed();
  if (trigFrames(el, 800) || fresh)
    for (uint8_t p = 0; p < 4; p++) { S.x[p] = 25 + rnd8() % 70; S.inv[p] = 128 / (4 + rnd8() % 7); S.f[p] = 20 + (rnd8() & 63); }
  if (fresh) wipe();
  const uint8_t H = 24 + s * 120 / 28;                           // the tallest a peak can be, 1/4 pixels
  for (uint8_t p = 0; p < 4; p++)
  {
    S.ph[p] += el * S.f[p];
    for (uint8_t w = 0; w < 16; w++) S.amp[w][p] = (uint8_t)(70 + (sinP(S.ph[p] + w * 1564U) * 29 >> 6)) * H >> 7;
  }
  memset(data, 0, 96);
  uint8_t had = 1;
  for (uint8_t j = 0; j < 52; j++)                               // 52 columns, 2 pixels wide
  {
    const uint8_t x = 8 + j * 2;
    uint8_t g[4], id[4], na = 0;                                 // the peaks that reach this column
    for (uint8_t p = 0; p < 4; p++)
    {
      const uint16_t i = (uint16_t)abs((int8_t)(x - S.x[p])) * S.inv[p] >> 4;
      if (i < 28) { g[na] = pgm_read_byte(&bell[i]); id[na++] = p; }
    }
    const uint8_t m = 0xC0 >> ((j & 3) * 2), m1 = m & 0xAA;      // the line itself 2 pixels wide, the joins 1
    int8_t top = 96;
    uint16_t b8 = 95 * 8 + 3;                                    // the line's resting height, 1/8 pixels: 20 .. 89
    const boolean flat = !na && !had;                            // no peak here nor in the column before: just the resting lines
    had = na;
    for (uint8_t w = 16; w--; )                                  // front line first
    {
      b8 -= 37;
      if (flat && j) { data[b8 >> 3] |= m; continue; }
      uint8_t h = 0;
      const uint8_t *am = S.amp[w];
      for (uint8_t p = 0; p < na; p++) h += (uint8_t)((uint16_t)(am[id[p]] * g[p]) >> 8) >> 2;
      const int8_t y = (uint8_t)(b8 >> 3) - h, was = j ? S.was[w] : y;   // (above the screen = negative: just not seen)
      S.was[w] = y;
      if (y < top)                                               // in front of nothing: show it, joined to the column before
      {
        int8_t a = y, b = y;
        if (was < y) a = was + 1; else if (was > y) b = was - 1;
        if (b >= top) b = top - 1;
        if (a < 0) a = 0;
        for (; a <= b; a++) data[a] |= m1;
        if (y >= 0) data[y] |= m;
        top = y;
      }
    }
    if ((j & 3) == 3)                                            // a strip is full: onto the screen
    {
      uint8_t *d = display.screen + 1 + (j >> 2);
      for (uint8_t v = 0; v < 96; v++) { *d = data[v]; data[v] = 0; d += 15; }
    }
  }
  showPatternNumber();
}


//                                                     CIRCLE PACKING (card N3)
//  Seeds drop at random and grow into circles until they touch a neighbour or the edge. Up to 46 circles, 3 growing at a time.
//  CV = how fast they grow. Trig = clear and start again (by itself when the screen is full).
//.........................................................................................................................................
boolean packFits(PackS &S, uint8_t i, uint8_t x, uint8_t y, uint8_t r)  // room for circle i with radius r?
{
  if (x < r || y < r || x + r > 119 || y + r > 95) return false;
  for (uint8_t j = 0; j < S.n; j++)
  {
    if (j == i) continue;
    const int16_t dx = x - S.c[j][0], dy = y - S.c[j][1];
    const uint8_t d = r + (S.c[j][2] & 127) + 2;
    if ((uint16_t)(dx * dx + dy * dy) < (uint16_t)d * d) return false;
  }
  return true;
}

PATTERN void circlePacking()
{
  PackS &S = *(PackS*)scratch;
  const uint8_t s = cvS();
  FX_PAUSE                                                       // (first: with FX held at the switch, the set-up waits for the release)
  boolean next = scratchFresh();
  const uint8_t el = elapsed();
  if (trigFrames(el, 60000) || S.full > 120) next = true;
  if (next) { wipe(); S.n = 0; S.full = 0; S.acc = 0; }
  else TV.delay_frame(1);
  uint8_t live = 0;
  S.acc += el * (19 + s * 102 / 28);                             // 256 = one pixel of radius
  const boolean grow = S.acc >= 256;
  if (grow) S.acc -= 256;
  for (uint8_t i = 0; i < S.n; i++)
  {
    uint8_t *c = S.c[i];
    if (!(c[2] & 128)) continue;                                 // (top bit: still growing)
    const uint8_t r = c[2] & 127;
    if (!grow) { live++; continue; }
    if (!packFits(S, i, c[0], c[1], r + 1)) { c[2] = r; continue; }
    if (r) TV.draw_circle(c[0], c[1], r, 0); else TV.set_pixel(c[0], c[1], 0);
    TV.draw_circle(c[0], c[1], r + 1, 1);
    c[2]++; live++;
  }
  if (live < 3 && S.n < 46)
  {
    uint8_t t = 12;
    for (; t; t--)
    {
      const uint8_t x = 2 + rnd8() % 116, y = 2 + rnd8() % 92;
      if (!packFits(S, 255, x, y, 1)) continue;
      uint8_t *c = S.c[S.n++];
      c[0] = x; c[1] = y; c[2] = 128;
      TV.set_pixel(x, y, 1);
      break;
    }
    if (!t && S.full < 200) S.full += el;                        // no room found
    else if (t) S.full = 0;
  }
  else if (!live) S.full += el;
  showPatternNumber();
}
