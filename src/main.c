#include "stm32l476xx.h" 

int main(void) 
{ /* Initialisation minimale */ 

    SystemInit(); 
    
    while (1) { __NOP(); } 
    return 0; 
}