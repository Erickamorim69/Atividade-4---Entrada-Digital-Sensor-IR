#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <pwm_z42.h>


#define PORTB_NODE DT_NODELABEL(gpiob)
#define TPM_MODULE 1000
#define INPUT_PORT  "gpio@400ff0c0"   // Porta d = GPIO_3 no seu .dts
#define INPUT_PIN7   7         // PTD7
#define INPUT_PIN6   6         // PTD6


int main(void){
    const struct device *portb = DEVICE_DT_GET(PORTB_NODE);
    const struct device *porta = DEVICE_DT_GET(DT_NODELABEL(gpioa));
    const struct device *portd = DEVICE_DT_GET(DT_NODELABEL(gpiod));
    if (!device_is_ready(portb)) {
        return 0;
    }


    const struct device *input_dev;
    int ret7, ret6, val7, val6;


    input_dev = device_get_binding(INPUT_PORT);
    if (!input_dev) {
        printk("Erro ao acessar porta %s\n", INPUT_PORT);
        return 0;
    }


    ret7 = gpio_pin_configure(input_dev, INPUT_PIN7, GPIO_INPUT);
    if (ret7 != 0) {
        printk("Erro ao configurar pino %d\n", INPUT_PIN7);
        return 0;
    }
    ret6 = gpio_pin_configure(input_dev, INPUT_PIN6, GPIO_INPUT);
    if (ret6 != 0) {
        printk("Erro ao configurar pino %d\n", INPUT_PIN7);
        return 0;
    }




    pwm_tpm_Init(TPM1, TPM_PLLFLL, TPM_MODULE, TPM_CLK, PS_128, EDGE_PWM);
    pwm_tpm_Ch_Init(TPM1, 1, TPM_PWM_H, GPIOB, 1);  // ENB (PTB1)
    pwm_tpm_Ch_Init(TPM1, 0, TPM_PWM_H, GPIOE, 20); //ENA (PTE20)


    gpio_pin_configure(portb, 2, GPIO_OUTPUT); // IN1 (PTB2)
    gpio_pin_configure(portb, 3, GPIO_OUTPUT); // IN2 (PTB3)
    gpio_pin_configure(porta, 12, GPIO_OUTPUT);// IN3 (PTA12)
    gpio_pin_configure(portd, 4, GPIO_OUTPUT); // IN4 (PTD4)


    int vel1=0; //direita
    int vel2=0; //esquerda
    int maxe=1000;
    int mine=300;
    int maxd=1000;
    int mind=200;


    while (1){        
        val7 = gpio_pin_get(input_dev, INPUT_PIN7); //roda direita
        val6 = gpio_pin_get(input_dev, INPUT_PIN6); //roda esquerda
        printk("Valor do PTD7: %d   valor do PTD6: %d\n", val7, val6);
       

        if (val7==0 && val6==0){ //branco direita / branco esquerda
            vel2=mind;
            vel1=mine;
        }
        else if (val7==0 && val6==1){ //branco direita / preto esquerda
            vel2=mind;
            vel1=maxe;
        }
        else if (val7==1 && val6==0){ //preto direita / branco esquerda
            vel2=maxd;
            vel1=mine;
        }
        else if (val7==1 && val6==1){ //preto direita / preto esquerda
            vel2=maxd;
            vel1=maxe;
        }
       
        gpio_pin_set(porta, 12, 1); //trás
        gpio_pin_set(portd, 4, 0); //frente
        pwm_tpm_CnV(TPM1, 0, vel2); //esquerda


        gpio_pin_set(portb, 2, 1); //trás
        gpio_pin_set(portb, 3, 0); //frente
        pwm_tpm_CnV(TPM1, 1, vel1); //direita
    }
    return 0;
}



