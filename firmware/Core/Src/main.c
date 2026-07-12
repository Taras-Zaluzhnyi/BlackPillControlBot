
#include "main.h"
#include "stm32f4xx.h"
#include <string.h>

#define MAX_CMD_LEN 20
#define LED_PIN 13

volatile char rx_buffer[MAX_CMD_LEN];  /// Array to store command
volatile uint8_t rx_index = 0;
volatile uint8_t command_ready = 0;    /// Flag = 1 - command assembled

/// System private function prototypes
void SystemClock_Config(void);
static void MX_GPIO_Init(void);

/// User private function prototypes
void LED_Init(uint8_t pin);
void UART1_Init(void);
void UART1_SendChar(char c);
void UART1_SendString(const char* str);

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  /* Configure the system clock */
  SystemClock_Config();
  /* Initialize all configured peripherals */
  MX_GPIO_Init();

  UART1_Init();
  LED_Init(LED_PIN);
  /* Infinite loop */
  while (1)
  {
	  if(command_ready == 1) {
	  		  if (strcasecmp((const char*)rx_buffer, "LED_OFF") == 0) {
	  			/* BSRR bits [15:0] set pin HIGH → LED off (active-low PC13) */
	  			  GPIOC->BSRR = (1U << LED_PIN);
	  			  UART1_SendString("OK\r\n");
	  		  }else if (strcasecmp((const char*)rx_buffer, "LED_ON") == 0) {
	  			  GPIOC->BSRR = (1U << (LED_PIN + 16));
	  			  UART1_SendString("OK\r\n");
	  		  }else if (strcasecmp((const char*)rx_buffer, "STATUS") == 0) {
	  			  /* PC13: active-low, IDR=1 → LED off */
	  			  if (GPIOC->IDR & (1 << LED_PIN)) {
	  				  UART1_SendString("LED IS OFF\r\n");
	  			  }else {
	  				  UART1_SendString("LED IS ON\r\n");
	  			  }
	  		  }else {
	  			  UART1_SendString("Wrong command! Please write LED_ON/LED_OFF or STATUS\r\n");
	  		  }
	  		  rx_index = 0;
	  		  command_ready = 0;
	  	  }
  }
}

/**
  * @brief System Clock Configuration
  * @param None
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
}

/**
  * @brief Build-in LED initialization
  * @param LED pin number
  * @retval None
  */
void LED_Init(uint8_t pin) {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    GPIOC->MODER &= ~(3U << (pin * 2));
    GPIOC->MODER |=  (1U << (pin * 2));
    GPIOC->OTYPER &= ~(1U << pin);
    GPIOC->OSPEEDR &= ~(3U << (pin * 2));
    GPIOC->PUPDR &= ~(3U << (pin * 2));
}

/**
  * @brief UART1 initialization and enable NVIC
  *        (PA9 = TX, PA10 = RX, Baud Rate = 9600)
  * @param None
  * @retval None
  */
void UART1_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    /// Configuration for PA9 -> TX
    GPIOA->MODER &= ~(3U << 18);
    GPIOA->MODER |=  (2U << 18);
    GPIOA->AFR[1] &= ~(0xF << 4);
    GPIOA->AFR[1] |=  (0x7 << 4);

    /// Configuration for PA10 -> RX
    GPIOA->MODER &= ~(3U << 20);
    GPIOA->MODER |=  (2U << 20);
    GPIOA->AFR[1] &= ~(0xF << 8);
    GPIOA->AFR[1] |=  (0x7 << 8);

    /* BRR = PCLK2 / baudrate = 84 000 000 / 9600 = 8750 = 0x222E
       USART1 is on APB2 bus, running at 84 MHz (HCLK / 1) */
    USART1->BRR = 0x222E;

    /* Set UE, TE, RE in one write to avoid partial config state,
       then separately enable RXNE interrupt to keep intent clear */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    USART1->CR1 |= USART_CR1_RXNEIE;

    NVIC_EnableIRQ(USART1_IRQn);
}

/**
  * @brief Blocking send — polls TXE flag until TX register is empty, then writes byte to DR
  * @param c: character for sending
  * @retval None
  */
void UART1_SendChar(char c) {
	/* Wait for TXE (Transmit Data Register Empty) before writing next byte */
    while (!(USART1->SR & USART_SR_TXE)) { }

    USART1->DR = c;
}

/**
  * @brief Additional function for sending string
  * @param str: string for sending
  * @retval None
  */
void UART1_SendString(const char* str) {
    while (*str) {
        UART1_SendChar(*str++);
    }
}

/**
  * @brief USART1 receive interrupt handler. Called by NVIC on RXNE event.
  */
void USART1_IRQHandler(void) {

	/* USART1 IRQ is shared between multiple events (TXE, TC, RXNE, errors).
	   Check RXNE explicitly to handle only the "byte received" event */
    if ((USART1->SR & USART_SR_RXNE) != 0) {

    	/// Reading DR clears RXNE flag automatically
    	char c = USART1->DR;

    	if (c == '\r') {
    		rx_buffer[rx_index] = '\0';
    		command_ready = 1;
    	}
    	else {
    		rx_buffer[rx_index] = c;
    		++rx_index;

    		/* Cap at MAX_CMD_LEN-1 to always reserve the last byte for '\0' terminator */
    		if (rx_index >= (MAX_CMD_LEN - 1)){
    			rx_buffer[rx_index] = '\0';
    			command_ready = 1;
    		}
    	}
    }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
