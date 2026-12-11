/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : STM32G070KBT6 + micro-ROS + L298D Motor Control
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "main.h"
#include "cmsis_os.h"

#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <rmw_microros/rmw_microros.h>

#include <std_msgs/msg/int32.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


/* Private variables ---------------------------------------------------------*/

UART_HandleTypeDef huart1;

osThreadId_t defaultTaskHandle;
osThreadId_t microROSTaskHandle;

const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal
};

const osThreadAttr_t microROSTask_attributes = {
  .name = "microROSTask",
  .stack_size = 1028 * 4,
  .priority = (osPriority_t) osPriorityNormal
};


/* USER CODE BEGIN PV */

/* micro-ROS objects */
rcl_node_t node;
rcl_publisher_t publisher;
rcl_subscription_t subscriber;
rclc_executor_t executor;

/* ROS messages */
std_msgs__msg__Int32 counter_msg;
std_msgs__msg__Int32 motor_msg;


/* USER CODE END PV */


/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void);

static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);

void StartDefaultTask(void *argument);
void StartTask02(void *argument);


/* USER CODE BEGIN PFP */

/* ============================================================
 * micro-ROS allocator functions
 * These are implemented in:
 * Core/Src/microros_allocators.c
 * ============================================================ */

void *microros_allocate(size_t size, void *state);
void microros_deallocate(void *pointer, void *state);
void *microros_reallocate(void *pointer, size_t size, void *state);
void *microros_zero_allocate(
    size_t number_of_elements,
    size_t size_of_element,
    void *state);


/* ============================================================
 * micro-ROS custom UART transport functions
 * These are implemented in:
 * Core/Src/it_transport.c
 * ============================================================ */

bool cubemx_transport_open(struct uxrCustomTransport *transport);

bool cubemx_transport_close(struct uxrCustomTransport *transport);

size_t cubemx_transport_write(
    struct uxrCustomTransport *transport,
    const uint8_t *buf,
    size_t len,
    uint8_t *err);

size_t cubemx_transport_read(
    struct uxrCustomTransport *transport,
    uint8_t *buf,
    size_t len,
    int timeout,
    uint8_t *err);


/* ============================================================
 * Motor functions
 * ============================================================ */

void motor_stop(void);
void motor_forward(void);
void motor_reverse(void);
void motor_left(void);
void motor_right(void);

void motor_callback(const void *msgin);


/* USER CODE END PFP */


/* USER CODE BEGIN 0 */


/* ============================================================
 * L298D MOTOR CONTROL
 *
 * Motor A:
 * IN1 = PB2
 * IN2 = PB3
 *
 * Motor B:
 * IN3 = PB4
 * IN4 = PB5
 *
 * ENA = L298D jumper
 * ENB = L298D jumper
 *
 * For this first test, we are NOT using PWM.
 * Both ENA and ENB should remain enabled with their jumpers.
 * ============================================================ */


/* ============================================================
 * STOP
 *
 * Both motors stopped
 * ============================================================ */

void motor_stop(void)
{
    /* Motor A */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);

    /* Motor B */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
}


/* ============================================================
 * FORWARD
 *
 * Motor A: IN1=1 IN2=0
 * Motor B: IN3=1 IN4=0
 * ============================================================ */

void motor_forward(void)
{
    /* Motor A */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);

    /* Motor B */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
}


/* ============================================================
 * REVERSE
 *
 * Motor A: IN1=0 IN2=1
 * Motor B: IN3=0 IN4=1
 * ============================================================ */

void motor_reverse(void)
{
    /* Motor A */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);

    /* Motor B */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
}


/* ============================================================
 * LEFT
 *
 * Motor A: reverse
 * Motor B: forward
 * ============================================================ */

void motor_left(void)
{
    /* Motor A reverse */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);

    /* Motor B forward */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
}


/* ============================================================
 * RIGHT
 *
 * Motor A: forward
 * Motor B: reverse
 * ============================================================ */

void motor_right(void)
{
    /* Motor A forward */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);

    /* Motor B reverse */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
}


/* ============================================================
 * ROS 2 MOTOR COMMAND CALLBACK
 *
 * /motor_command
 *
 * 0 = STOP
 * 1 = FORWARD
 * 2 = REVERSE
 * 3 = LEFT
 * 4 = RIGHT
 * ============================================================ */

void motor_callback(const void *msgin)
{
    const std_msgs__msg__Int32 *msg =
        (const std_msgs__msg__Int32 *)msgin;

    if (msg == NULL)
    {
        return;
    }

    switch (msg->data)
    {
        case 0:
            motor_stop();
            break;

        case 1:
            motor_forward();
            break;

        case 2:
            motor_reverse();
            break;

        case 3:
            motor_left();
            break;

        case 4:
            motor_right();
            break;

        default:
            /* Safety: unknown command = STOP */
            motor_stop();
            break;
    }
}


/* USER CODE END 0 */


/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    /* Reset of all peripherals, Initializes the Flash interface
       and the Systick. */
    HAL_Init();

    /* Configure the system clock */
    SystemClock_Config();

    /* Initialize GPIO */
    MX_GPIO_Init();

    /* Initialize USART1 */
    MX_USART1_UART_Init();

    /* USER CODE BEGIN 2 */

    /* Safety: motors OFF at startup */
    motor_stop();

    /* USER CODE END 2 */


    /* Init scheduler */
    osKernelInitialize();


    /* Create default task */
    defaultTaskHandle =
        osThreadNew(
            StartDefaultTask,
            NULL,
            &defaultTask_attributes
        );


    /* Create micro-ROS task */
    microROSTaskHandle =
        osThreadNew(
            StartTask02,
            NULL,
            &microROSTask_attributes
        );


    /* Start scheduler */
    osKernelStart();


    /* We should never get here */
    while (1)
    {
    }
}


/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};


    /* Configure the main internal regulator output voltage */
    HAL_PWREx_ControlVoltageScaling(
        PWR_REGULATOR_VOLTAGE_SCALE1
    );


    /* Initializes the RCC Oscillators */
    RCC_OscInitStruct.OscillatorType =
        RCC_OSCILLATORTYPE_HSI;

    RCC_OscInitStruct.HSIState =
        RCC_HSI_ON;

    RCC_OscInitStruct.HSIDiv =
        RCC_HSI_DIV1;

    RCC_OscInitStruct.HSICalibrationValue =
        RCC_HSICALIBRATION_DEFAULT;


    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }


    /* Initializes the CPU, AHB and APB buses clocks */
    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1;


    RCC_ClkInitStruct.SYSCLKSource =
        RCC_SYSCLKSOURCE_HSI;

    RCC_ClkInitStruct.AHBCLKDivider =
        RCC_SYSCLK_DIV1;

    RCC_ClkInitStruct.APB1CLKDivider =
        RCC_HCLK_DIV1;


    if (HAL_RCC_ClockConfig(
            &RCC_ClkInitStruct,
            FLASH_LATENCY_0) != HAL_OK)
    {
        Error_Handler();
    }
}


/**
  * @brief USART1 Initialization Function
  */
static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;

    huart1.Init.BaudRate = 115200;

    huart1.Init.WordLength =
        UART_WORDLENGTH_8B;

    huart1.Init.StopBits =
        UART_STOPBITS_1;

    huart1.Init.Parity =
        UART_PARITY_NONE;

    huart1.Init.Mode =
        UART_MODE_TX_RX;

    huart1.Init.HwFlowCtl =
        UART_HWCONTROL_NONE;

    huart1.Init.OverSampling =
        UART_OVERSAMPLING_16;

    huart1.Init.OneBitSampling =
        UART_ONE_BIT_SAMPLE_DISABLE;

    huart1.Init.ClockPrescaler =
        UART_PRESCALER_DIV1;

    huart1.AdvancedInit.AdvFeatureInit =
        UART_ADVFEATURE_NO_INIT;


    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }


    if (HAL_UARTEx_SetTxFifoThreshold(
            &huart1,
            UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
    {
        Error_Handler();
    }


    if (HAL_UARTEx_SetRxFifoThreshold(
            &huart1,
            UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
    {
        Error_Handler();
    }


    if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
}


/**
  * @brief GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};


    /* Enable GPIO clocks */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();


    /* ============================================================
     * Initial state
     *
     * LED OFF
     * Motor A STOP
     * Motor B STOP
     * ============================================================ */

    HAL_GPIO_WritePin(
        GPIOB,
        GPIO_PIN_1 |
        GPIO_PIN_2 |
        GPIO_PIN_3 |
        GPIO_PIN_4 |
        GPIO_PIN_5,
        GPIO_PIN_RESET
    );


    /* ============================================================
     * PB1 = LED
     * PB2 = L298D IN1
     * PB3 = L298D IN2
     * PB4 = L298D IN3
     * PB5 = L298D IN4
     * ============================================================ */

    GPIO_InitStruct.Pin =
        GPIO_PIN_1 |
        GPIO_PIN_2 |
        GPIO_PIN_3 |
        GPIO_PIN_4 |
        GPIO_PIN_5;


    GPIO_InitStruct.Mode =
        GPIO_MODE_OUTPUT_PP;

    GPIO_InitStruct.Pull =
        GPIO_NOPULL;

    GPIO_InitStruct.Speed =
        GPIO_SPEED_FREQ_LOW;


    HAL_GPIO_Init(
        GPIOB,
        &GPIO_InitStruct
    );
}


/**
  * @brief  Function implementing the defaultTask thread.
  */
void StartDefaultTask(void *argument)
{
    (void)argument;

    for (;;)
    {
        osDelay(1);
    }
}


/**
  * @brief Function implementing the microROS task.
  */
void StartTask02(void *argument)
{
    (void)argument;


    /* ============================================================
     * Set custom UART transport
     * ============================================================ */

    rmw_uros_set_custom_transport(
        true,
        (void *)&huart1,

        cubemx_transport_open,
        cubemx_transport_close,
        cubemx_transport_write,
        cubemx_transport_read
    );


    /* ============================================================
     * Configure micro-ROS allocator
     * ============================================================ */

    rcl_allocator_t freeRTOS_allocator =
        rcutils_get_zero_initialized_allocator();


    freeRTOS_allocator.allocate =
        microros_allocate;

    freeRTOS_allocator.deallocate =
        microros_deallocate;

    freeRTOS_allocator.reallocate =
        microros_reallocate;

    freeRTOS_allocator.zero_allocate =
        microros_zero_allocate;


    if (!rcutils_set_default_allocator(
            &freeRTOS_allocator))
    {
        Error_Handler();
    }


    /* ============================================================
     * Initialize micro-ROS support
     * ============================================================ */

    rclc_support_t support;

    rcl_ret_t ret;


    ret = rclc_support_init(
        &support,
        0,
        NULL,
        &freeRTOS_allocator
    );


    if (ret != RCL_RET_OK)
    {
        Error_Handler();
    }


    /* ============================================================
     * Create node
     * ============================================================ */

    ret = rclc_node_init_default(
        &node,
        "stm32_motor_node",
        "",
        &support
    );


    if (ret != RCL_RET_OK)
    {
        Error_Handler();
    }


    /* ============================================================
     * Create publisher
     *
     * STM32 -> ROS 2
     *
     * Topic:
     * /stm32_counter
     * ============================================================ */

    ret = rclc_publisher_init_default(
        &publisher,
        &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(
            std_msgs,
            msg,
            Int32
        ),
        "stm32_counter"
    );


    if (ret != RCL_RET_OK)
    {
        Error_Handler();
    }


    /* ============================================================
     * Create motor subscriber
     *
     * ROS 2 -> STM32
     *
     * Topic:
     * /motor_command
     * ============================================================ */

    ret = rclc_subscription_init_default(
        &subscriber,
        &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(
            std_msgs,
            msg,
            Int32
        ),
        "motor_command"
    );


    if (ret != RCL_RET_OK)
    {
        Error_Handler();
    }


    /* ============================================================
     * Initialize executor
     *
     * One subscription
     * ============================================================ */

    ret = rclc_executor_init(
        &executor,
        &support.context,
        1,
        &freeRTOS_allocator
    );


    if (ret != RCL_RET_OK)
    {
        Error_Handler();
    }


    /* ============================================================
     * Add motor subscription to executor
     * ============================================================ */

    ret = rclc_executor_add_subscription(
        &executor,
        &subscriber,
        &motor_msg,
        &motor_callback,
        ON_NEW_DATA
    );


    if (ret != RCL_RET_OK)
    {
        Error_Handler();
    }


    /* ============================================================
     * Initialize counter
     * ============================================================ */

    counter_msg.data = 0;


    /* ============================================================
     * Safety:
     * Motors OFF when micro-ROS starts
     * ============================================================ */

    motor_stop();


    /* ============================================================
     * Main micro-ROS loop
     * ============================================================ */

    for (;;)
    {
        /*
         * Check for incoming ROS 2 motor commands.
         */
        rclc_executor_spin_some(
            &executor,
            RCL_MS_TO_NS(10)
        );


        /*
         * Publish counter.
         */
        counter_msg.data++;


        ret = rcl_publish(
            &publisher,
            &counter_msg,
            NULL
        );


        /*
         * We don't stop motors if publishing fails.
         * Motor commands are handled independently.
         */

        (void)ret;


        /*
         * Counter publishing interval.
         */
        osDelay(1000);
    }
}


/**
  * @brief Error Handler
  */
void Error_Handler(void)
{
    __disable_irq();


    /* Safety: stop motors */
    motor_stop();


    while (1)
    {
    }
}


#ifdef USE_FULL_ASSERT

/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  */
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}

#endif
