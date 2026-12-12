#ifndef ROTATORIA_CLOCK_H
#define ROTATORIA_CLOCK_H

// Segundos de um relógio que só anda para frente, mesmo se a hora do sistema mudar
double clock_now_s(void);

void sleep_ms(int ms);

#endif
