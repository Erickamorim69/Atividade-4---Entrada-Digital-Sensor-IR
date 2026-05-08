#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/devicetree.h>
#include <pwm_z42.h>

// ===================== LEDS =====================
#define LED0_NODE DT_ALIAS(led0) // verde
#define LED1_NODE DT_ALIAS(led1) // azul
#define LED2_NODE DT_ALIAS(led2) // vermelho

static const struct gpio_dt_spec led_g = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec led_b = GPIO_DT_SPEC_GET(LED1_NODE, gpios);
static const struct gpio_dt_spec led_r = GPIO_DT_SPEC_GET(LED2_NODE, gpios);

// ===================== PORTAS =====================
#define PORTA_NODE DT_NODELABEL(gpioa)
#define PORTB_NODE DT_NODELABEL(gpiob)
#define PORTD_NODE DT_NODELABEL(gpiod)

static const struct device *porta = DEVICE_DT_GET(PORTA_NODE);
static const struct device *portb = DEVICE_DT_GET(PORTB_NODE);
static const struct device *portd = DEVICE_DT_GET(PORTD_NODE);

// ===================== SENSORES =====================
#define SENSOR_DIR 7   // PTD7
#define SENSOR_ESQ 6   // PTD6

// ===================== PWM =====================
#define TPM_MODULE 1000

// ===================== RGB =====================
void set_rgb(int r, int g, int b)
{
    gpio_pin_set_dt(&led_r, r);
    gpio_pin_set_dt(&led_g, g);
    gpio_pin_set_dt(&led_b, b);
}
//
int main(void)
{
    // ===================== CHECK =====================
    if (!device_is_ready(porta) ||
        !device_is_ready(portb) ||
        !device_is_ready(portd)) {
        printk("Erro device\n");
        return 0;
    }

    if (!device_is_ready(led_r.port) ||
        !device_is_ready(led_g.port) ||
        !device_is_ready(led_b.port)) {
        printk("Erro LED\n");
        return 0;
    }

    // ===================== LED =====================
    gpio_pin_configure_dt(&led_r, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&led_g, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&led_b, GPIO_OUTPUT_INACTIVE);

    // ===================== SENSORES =====================
    gpio_pin_configure(portd, SENSOR_DIR, GPIO_INPUT | GPIO_PULL_UP);
    gpio_pin_configure(portd, SENSOR_ESQ, GPIO_INPUT | GPIO_PULL_UP);

    // ===================== PWM =====================
    pwm_tpm_Init(TPM1, TPM_PLLFLL, TPM_MODULE, TPM_CLK, PS_128, EDGE_PWM);

    pwm_tpm_Ch_Init(TPM1, 0, TPM_PWM_H, GPIOB, 0); // ENA (esquerda)
    pwm_tpm_Ch_Init(TPM1, 1, TPM_PWM_H, GPIOB, 1); // ENB (direita)

    // ===================== DIREÇÃO =====================
    gpio_pin_configure(portb, 2, GPIO_OUTPUT); // IN1
    gpio_pin_configure(porta, 4, GPIO_OUTPUT); // IN2 
    gpio_pin_configure(porta, 13, GPIO_OUTPUT);// IN3
    gpio_pin_configure(portd, 4, GPIO_OUTPUT); // IN4

    int vel_frented = 675;
    int vel_frentee = 775;
    int vel_curva  = 0;
    //preto 1 branco 0
    while (1)
    {
        int dir = gpio_pin_get(portd, SENSOR_DIR);
        int esq = gpio_pin_get(portd, SENSOR_ESQ);

        int velD = 0;
        int velE = 0;
        printk("SENSOR DIR: %d, SENSOR ESQ: %d\n", dir, esq);
        
        if (esq == 0 && dir == 0) //branco branco
        {
            // frente
            velE = vel_frentee;
            velD = vel_frented;
            set_rgb(0,1,0); // verde
        }
        else if (esq == 0 && dir == 1) //preto direita branco esquerda
        {
            // direita
            velE = vel_frentee;
            velD = vel_curva;
            set_rgb(0,0,1); // azul
        }
        else if (esq == 1 && dir == 0) //preto esquerda branco direita
        {
            // esquerda
            velE = vel_curva;
            velD = vel_frented;
            set_rgb(1,0,0); // vermelho
        }
        else
        {
            // preto + preto
            velE = vel_frentee;
            velD = vel_frented;
            set_rgb(1,0,1); // roxo
        }

        // ===================== MOTOR direita =====================
        gpio_pin_set(porta, 13, 1);
        gpio_pin_set(portd, 4, 0);
        pwm_tpm_CnV(TPM1, 0, velD);

        // ===================== MOTOR esquerda =====================
        gpio_pin_set(portb, 2, 1);
        gpio_pin_set(porta, 4, 0); // IN2 corrigido
        pwm_tpm_CnV(TPM1, 1, velE);
    }
}