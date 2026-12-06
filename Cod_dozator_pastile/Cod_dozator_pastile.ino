#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#ifndef INTERVAL_S
#define INTERVAL_S  30
#endif
#ifndef TIMEOUT_S
#define TIMEOUT_S   60
#endif
#define PRAG_CM     10
#define CITIRI_MANA 5
#define NR_COMP     3
#define BUZZER_ACTIV_LOW 0
#define SERVO_INVERS     0

const uint8_t POZITIE[NR_COMP + 1] = { 0, 50, 100, 140 };

volatile uint32_t ms = 0;
volatile uint32_t echo_start = 0, echo_lat = 0;
volatile uint8_t  echo_gata = 0;
volatile uint16_t servo_crt = 1000, servo_tinta = 1000;
volatile uint8_t  alarma_on = 0;
volatile uint16_t alarma_cnt = 0;

ISR(TIMER0_COMPA_vect) { ms++; }

uint32_t timp(void) { cli(); uint32_t m = ms; sei(); return m; }

ISR(INT0_vect)
{
    uint8_t t = TCNT0;
    uint32_t m = ms;
    if ((TIFR0 & (1 << OCF0A)) && t < 125) m++;
    uint32_t acum = m * 250 + t;
    if (PIND & (1 << PD2)) echo_start = acum;
    else { echo_lat = acum - echo_start; echo_gata = 1; }
}

ISR(TIMER1_OVF_vect)
{
    if (servo_crt < servo_tinta) servo_crt += (servo_tinta - servo_crt > 20) ? 20 : servo_tinta - servo_crt;
    if (servo_crt > servo_tinta) servo_crt -= (servo_crt - servo_tinta > 20) ? 20 : servo_crt - servo_tinta;
    OCR1A = servo_crt;
}

ISR(TIMER2_COMPA_vect)
{
    if (alarma_on && ++alarma_cnt >= 1000) alarma_cnt = 0;
    uint8_t on = alarma_on && (alarma_cnt < 150 || (alarma_cnt >= 300 && alarma_cnt < 450));
    if (on != BUZZER_ACTIV_LOW) PORTB |= (1 << PB3);
    else PORTB &= ~(1 << PB3);
}

uint16_t grade_in_puls(uint8_t grade)
{
    if (grade > 180) grade = 180;
    if (SERVO_INVERS) grade = 180 - grade;
    return 1000 + (uint32_t)grade * 4000 / 180;
}

void servo_la(uint8_t grade)
{
    uint16_t v = grade_in_puls(grade);
    cli(); servo_tinta = v; sei();
}

uint8_t servo_ajuns(void)
{
    cli(); uint8_t r = (servo_crt == servo_tinta); sei(); return r;
}

void alarma(uint8_t on) { cli(); alarma_on = on; alarma_cnt = 0; sei(); }

uint16_t distanta_cm(void)
{
    cli(); uint8_t g = echo_gata; uint32_t w = echo_lat; echo_gata = 0; sei();
    PORTD |= (1 << PD3); _delay_us(10); PORTD &= ~(1 << PD3);
    if (!g || w > 7500) return 999;
    return w * 2 / 29;
}

uint8_t twi(uint8_t cmd, uint8_t status)
{
    TWCR = cmd;
    uint16_t n = 20000;
    while (!(TWCR & (1 << TWINT))) if (--n == 0) return 1;
    return status && (TWSR & 0xF8) != status;
}

uint8_t rtc_secunde(uint8_t *s)
{
    uint8_t err = twi((1 << TWINT) | (1 << TWSTA) | (1 << TWEN), 0x08);
    if (!err) { TWDR = 0xD0; err = twi((1 << TWINT) | (1 << TWEN), 0x18); }
    if (!err) { TWDR = 0x00; err = twi((1 << TWINT) | (1 << TWEN), 0x28); }
    if (!err) err = twi((1 << TWINT) | (1 << TWSTA) | (1 << TWEN), 0x10);
    if (!err) { TWDR = 0xD1; err = twi((1 << TWINT) | (1 << TWEN), 0x40); }
    if (!err) err = twi((1 << TWINT) | (1 << TWEN), 0);
    if (!err) *s = ((TWDR >> 4) & 7) * 10 + (TWDR & 0x0F);
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    return err;
}

uint8_t ee_citeste(uint16_t a)
{
    while (EECR & (1 << EEPE));
    EEAR = a; EECR |= (1 << EERE);
    return EEDR;
}

void ee_scrie(uint16_t a, uint8_t v)
{
    while (EECR & (1 << EEPE));
    EEAR = a; EEDR = v;
    cli(); EECR |= (1 << EEMPE); EECR |= (1 << EEPE); sei();
}

void tm_linie(uint8_t bit, uint8_t v)
{
    if (v) DDRD &= ~(1 << bit); else DDRD |= (1 << bit);
    _delay_us(5);
}

void tm_octet(uint8_t b)
{
    for (uint8_t i = 0; i < 8; i++, b >>= 1) {
        tm_linie(PD4, 0); tm_linie(PD5, b & 1); tm_linie(PD4, 1);
    }
    tm_linie(PD4, 0); tm_linie(PD5, 1); tm_linie(PD4, 1); tm_linie(PD4, 0);
}

void tm_start(void) { tm_linie(PD5, 1); tm_linie(PD4, 1); tm_linie(PD5, 0); }
void tm_stop(void)  { tm_linie(PD4, 0); tm_linie(PD5, 0); tm_linie(PD4, 1); tm_linie(PD5, 1); }

void afiseaza(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    tm_start(); tm_octet(0x40); tm_stop();
    tm_start(); tm_octet(0xC0); tm_octet(a); tm_octet(b); tm_octet(c); tm_octet(d); tm_stop();
    tm_start(); tm_octet(0x8F); tm_stop();
}

const uint8_t CIFRE[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };

void afiseaza_timp(uint16_t s)
{
    uint8_t m = s / 60, sec = s % 60;
    afiseaza(CIFRE[m / 10], CIFRE[m % 10] | 0x80, CIFRE[sec / 10], CIFRE[sec % 10]);
}

int main(void)
{
    DDRD |= (1 << PD3);
    PORTD &= ~((1 << PD4) | (1 << PD5));
    DDRB |= (1 << PB1) | (1 << PB3);
    if (BUZZER_ACTIV_LOW) PORTB |= (1 << PB3);

    servo_crt = servo_tinta = grade_in_puls(POZITIE[0]);

    TCCR0A = (1 << WGM01); OCR0A = 249; TCCR0B = (1 << CS01) | (1 << CS00); TIMSK0 = (1 << OCIE0A);
    EICRA = (1 << ISC00); EIMSK = (1 << INT0);
    ICR1 = 39999; OCR1A = servo_crt;
    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);
    TIMSK1 = (1 << TOIE1);
    TCCR2A = (1 << WGM21); OCR2A = 249; TCCR2B = (1 << CS22); TIMSK2 = (1 << OCIE2A);
    TWBR = 72; TWCR = (1 << TWEN);
    sei();

    uint8_t luate = ee_citeste(0), ratate = ee_citeste(1);
    if (luate == 0xFF) luate = 0;
    if (ratate == 0xFF) ratate = 0;

    afiseaza(0x38, 0, CIFRE[(luate / 10) % 10], CIFRE[luate % 10]);
    _delay_ms(1500);
    afiseaza(0x50, 0, CIFRE[(ratate / 10) % 10], CIFRE[ratate % 10]);
    _delay_ms(1500);

    uint8_t comp = 0, stare = 0, mana = 0, ultima_sec = 0, s;
    uint16_t ramas = INTERVAL_S;
    uint32_t t_sonar = timp(), t_rtc = 0, t_sec = timp(), t_stare = 0;
    afiseaza_timp(ramas);

    for (;;) {
        uint32_t acum = timp();

        if (acum - t_sonar >= 60) {
            t_sonar = acum;
            uint16_t d = distanta_cm();
            mana = (d >= 2 && d < PRAG_CM) ? (mana < CITIRI_MANA ? mana + 1 : CITIRI_MANA) : 0;
        }

        uint8_t sec_noua = 0;
        if (acum - t_rtc >= 100) {
            t_rtc = acum;
            if (rtc_secunde(&s) == 0) {
                if (s != ultima_sec) { ultima_sec = s; sec_noua = 1; t_sec = acum; }
            } else if (acum - t_sec >= 1000) {
                t_sec = acum; sec_noua = 1;
            }
        }

        switch (stare) {
        case 0:
            if (sec_noua && --ramas == 0) {
                alarma(1);
                afiseaza(0x5E, 0x3F, 0x6D, 0x79);
                mana = 0;
                t_stare = acum;
                stare = 1;
            } else if (sec_noua) {
                afiseaza_timp(ramas);
            }
            break;

        case 1:
            if (mana == CITIRI_MANA) {
                alarma(0);
                comp++;
                servo_la(POZITIE[comp]);
                stare = 2;
            } else if (acum - t_stare >= TIMEOUT_S * 1000UL) {
                alarma(0);
                ee_scrie(1, ++ratate);
                afiseaza(0x50, 0x77, 0x78, 0x77);
                t_stare = acum;
                stare = 3;
            }
            break;

        case 2:
            if (servo_ajuns()) {
                ee_scrie(0, ++luate);
                afiseaza(0x38, 0x3E, 0x77, 0x78);
                t_stare = acum;
                stare = 3;
            }
            break;

        case 3:
            if (acum - t_stare >= 2000) {
                if (comp >= NR_COMP) {
                    servo_la(POZITIE[0]);
                    afiseaza(0x3D, 0x3F, 0x38, 0);
                    t_stare = acum;
                    stare = 4;
                } else {
                    ramas = INTERVAL_S;
                    afiseaza_timp(ramas);
                    stare = 0;
                }
            }
            break;

        case 4:
            if (mana < CITIRI_MANA) t_stare = acum;
            else if (acum - t_stare >= 2000) {
                comp = 0;
                ramas = INTERVAL_S;
                afiseaza_timp(ramas);
                stare = 0;
            }
            break;
        }
    }
}