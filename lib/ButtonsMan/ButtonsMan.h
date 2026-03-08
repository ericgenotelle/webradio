#ifndef ButtonsMan_h
#define ButtonsMan_h

#include "Arduino.h"
#include "tools.h"

#define ANTIREBOND           50    // delai en ms puor contrôler d'antirebond
#define NB_BUTTONS 10

/*
 *   Bouton
 */
typedef struct Button Button;
struct Button
{
  byte id;
  const char * lib;
  byte pin;
  boolean etat;
  boolean etat_prev;
  boolean pressed;   // indique que le boutton a été pressé et relaché
  boolean pressing;  // indique que le boutton est actuellement pressé
  unsigned long time_pressing; // indique que l'heure à partir de laquelle le boutton a été pressed
};



class ButtonsMan {
//  private:

  public:
    int nbButtons = 0;
    Button buttons[NB_BUTTONS];

    ButtonsMan();

    void clear(byte id);
    void add(byte id,const char * lib,byte pin);
    void loop();
    boolean isPressed(byte id);
    boolean isPressed(byte id, bool released);
    void release(byte id);
    boolean isPressingSince(byte id,int duree);
};


#endif // ButtonsMan_h
