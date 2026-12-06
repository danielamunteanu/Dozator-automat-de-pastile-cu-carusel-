# Dozator-automat-de-pastile-cu-carusel-
Dozator automat de pastile: un servomotor rotește un carusel cu 3 compartimente și eliberează câte o doză la intervalul setat, un buzzer anunță doza, iar un senzor de proximitate confirmă că doza a fost luată (altfel se înregistrează ca ratată). Ceasul DS3231 dă baza de timp, numărul de doze luate și ratate se păstrează în EEPROM, iar starea apare pe un display TM1637. Programat la nivel de registru pe ATmega328P, cu carcasa proiectată și printată 3D (fișierele STL sunt în folderul stl).

## Poze

![Rotorul cu cele 3 compartimente pe placă](poze/rotor_si_placa.jpg)
Rotorul cu 3 compartimente pe placa din vârful carcasei, cu pastile în compartimente.

![Display-ul din carcasă](poze/display_si_carcasa.jpg)
Display-ul TM1637 montat în ușița din bază, iar în spate cutia cu electronica.

![Arduino Uno și senzorul HC-SR04](poze/arduino_si_senzor.jpg)
Arduino Uno în cutie și senzorul HC-SR04 în suportul lui.

![Interiorul cutiei](poze/interior_cutie.jpg)
Interiorul cutiei: Arduino Uno, DS3231 și cablajul.
