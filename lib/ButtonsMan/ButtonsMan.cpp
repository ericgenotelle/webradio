/*
 *   Gestionaire de bouttons 
 *
 */

#include "ButtonsMan.h"

// constructeur
ButtonsMan::ButtonsMan() {
    ;
}

/*
 * Efface l'état d'un boutton
 */
void ButtonsMan::clear(byte id) {
  if (id < NB_BUTTONS) {
    buttons[id].etat = false;
    buttons[id].etat_prev = false;
    buttons[id].pressed = false;
    buttons[id].pressing = false;
    buttons[id].time_pressing = 0;
  }
}

/*
 * ajout d'un boutton
 */ 
void ButtonsMan::add(byte id,const char * lib,byte pin) {
  buttons[nbButtons].id = id;
  buttons[nbButtons].lib = lib;
  buttons[nbButtons].pin = pin;
  clear(nbButtons);
  
  pinMode(pin, INPUT);

  nbButtons++;
}

/*
 * 
 */
void ButtonsMan::loop() {
  for (byte i=0;i<NB_BUTTONS;i++) 
  {
    buttons[i].etat = (digitalRead(buttons[i].pin)==HIGH) ? true : false;

    // on a appuyé sur le bouton ?
    if ( (buttons[i].etat == true) && (buttons[i].etat_prev == false) ) 
    {
      delay(ANTIREBOND);  // anti-rebond
      buttons[i].etat_prev = true;
      buttons[i].pressing = true;      
      buttons[i].time_pressing = millis();      
    }
    else
    {
      // on a relaché le bouton ?
      if ((buttons[i].etat == false) && (buttons[i].etat_prev == true) ) 
      {
        buttons[i].etat_prev = false;
        buttons[i].pressing = false;      
        buttons[i].time_pressing = 0;      
        buttons[i].pressed = true;
        DEBUG2(" ------- Boutton: ", buttons[i].lib);
        delay(ANTIREBOND);
      }
    }
  }
}

boolean ButtonsMan::isPressed(byte id)
{
    return (buttons[id].pressed);
}

boolean ButtonsMan::isPressed(byte id,bool released)
{
  bool ret = buttons[id].pressed;
  if ( ret && released)
    release(id);
  return ret;
}

/*
 * On "consomme" l'info indiquant que le boutton a été pressé
 */
void ButtonsMan::release(byte id)
{
  buttons[id].pressed = false;
  buttons[id].pressing = false;
  buttons[id].time_pressing = 0;
}

/* 
 * On indique si le boutton est appuyé depuis plus de x seconds
 */
boolean ButtonsMan::isPressingSince(byte id,int duree) {
  boolean ret=false;
  if ((buttons[id].pressing==true) && 
      ( (millis()-buttons[id].time_pressing) > (duree*1000) )
     ) {
    ret = true;
  }
  return ret;
}