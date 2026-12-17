/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;

/* USER CODE BEGIN PV */
#define SSD1306_ADDR        (0x3C << 1)
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
static uint8_t oled_buf[OLED_WIDTH * OLED_HEIGHT / 8];

// Grid permainan: 1 sel = 4x4 piksel (32 kolom x 16 baris)
#define CELL_SIZE           4
#define GRID_W              (OLED_WIDTH / CELL_SIZE)    // 32
#define GRID_H              (OLED_HEIGHT / CELL_SIZE)   // 16
#define TOP_BAR_ROWS        3                           // 12 piksel atas untuk skor
#define MAX_SNAKE_LEN       256

typedef enum {
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Dir_t;

typedef struct {
    int8_t x;
    int8_t y;
} Coord_t;

static Coord_t snake[MAX_SNAKE_LEN];
static uint16_t snake_len = 3;
static Dir_t dir = DIR_RIGHT;
static Dir_t next_dir = DIR_RIGHT;
static Coord_t food;
static uint16_t score = 0;
static bool is_started = false;
static bool is_gameover = false;
static uint16_t best_score = 0;

// Font 5x7 minimalis
static const uint8_t font5x7[][5] = {
    {0x3E,0x51,0x49,0x45,0x3E}, // 0 (0)
    {0x00,0x42,0x7F,0x40,0x00}, // 1 (1)
    {0x42,0x61,0x51,0x49,0x46}, // 2 (2)
    {0x21,0x41,0x45,0x4B,0x31}, // 3 (3)
    {0x18,0x14,0x12,0x7F,0x10}, // 4 (4)
    {0x27,0x45,0x45,0x45,0x39}, // 5 (5)
    {0x3C,0x4A,0x49,0x49,0x30}, // 6 (6)
    {0x01,0x71,0x09,0x05,0x03}, // 7 (7)
    {0x36,0x49,0x49,0x49,0x36}, // 8 (8)
    {0x06,0x49,0x49,0x29,0x1E}, // 9 (9)
    {0x7E,0x11,0x11,0x11,0x7E}, // A (10)
    {0x7F,0x49,0x49,0x49,0x36}, // B (11)
    {0x3E,0x41,0x41,0x41,0x22}, // C (12)
    {0x7F,0x41,0x41,0x22,0x1C}, // D (13)
    {0x7F,0x49,0x49,0x49,0x41}, // E (14)
    {0x7F,0x09,0x09,0x09,0x01}, // F (15)
    {0x3E,0x41,0x49,0x49,0x7A}, // G (16)
    {0x7F,0x08,0x08,0x08,0x7F}, // H (17)
    {0x00,0x41,0x7F,0x41,0x00}, // I (18)
    {0x20,0x40,0x41,0x3F,0x01}, // J (19)
    {0x7F,0x08,0x14,0x22,0x41}, // K (20)
    {0x7F,0x40,0x40,0x40,0x40}, // L (21)
    {0x7F,0x02,0x0C,0x02,0x7F}, // M (22)
    {0x7F,0x04,0x08,0x10,0x7F}, // N (23)
    {0x3E,0x41,0x41,0x41,0x3E}, // O (24)
    {0x7F,0x09,0x09,0x09,0x06}, // P (25)
    {0x3E,0x41,0x51,0x21,0x5E}, // Q (26)
    {0x7F,0x09,0x19,0x29,0x46}, // R (27)
    {0x46,0x49,0x49,0x49,0x31}, // S (28)
    {0x01,0x01,0x7F,0x01,0x01}, // T (29)
    {0x3F,0x40,0x40,0x40,0x3F}, // U (30)
    {0x1F,0x20,0x40,0x20,0x1F}, // V (31)
    {0x3F,0x40,0x38,0x40,0x3F}, // W (32)
    {0x63,0x14,0x08,0x14,0x63}, // X (33)
    {0x07,0x08,0x70,0x08,0x07}, // Y (34)
    {0x61,0x51,0x49,0x45,0x43}, // Z (35)
    {0x00,0x36,0x36,0x00,0x00}, // : (36)
    {0x00,0x00,0x00,0x00,0x00}  // Spasi (37)
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// --- Driver OLED SSD1306 ---
static void OLED_Cmd(uint8_t c) {
    uint8_t d[2] = {0x00, c};
    HAL_I2C_Master_Transmit(&hi2c1, SSD1306_ADDR, d, 2, 10);
}

static void OLED_Init(void) {
    HAL_Delay(100);
    const uint8_t cmds[] = {
        0xAE, 0x20, 0x00, 0xB0, 0xC8, 0x00, 0x10, 0x40,
        0x81, 0xCF, 0xA1, 0xA6, 0xA8, 0x3F, 0xA4, 0xD3,
        0x00, 0xD5, 0x80, 0xD9, 0xF1, 0xDA, 0x12, 0xDB,
        0x40, 0x8D, 0x14, 0xAF
    };
    for (uint8_t i = 0; i < sizeof(cmds); i++) OLED_Cmd(cmds[i]);
    memset(oled_buf, 0, sizeof(oled_buf));
}

static void OLED_Flush(void) {
    for (uint8_t page = 0; page < 8; page++) {
        OLED_Cmd(0xB0 + page);
        OLED_Cmd(0x00);
        OLED_Cmd(0x10);
        uint8_t pkt[OLED_WIDTH + 1];
        pkt[0] = 0x40;
        memcpy(&pkt[1], &oled_buf[page * OLED_WIDTH], OLED_WIDTH);
        HAL_I2C_Master_Transmit(&hi2c1, SSD1306_ADDR, pkt, OLED_WIDTH + 1, 20);
    }
}

static void OLED_Pixel(uint8_t x, uint8_t y, bool on) {
    if (x >= OLED_WIDTH || y >= OLED_HEIGHT) return;
    if (on) oled_buf[x + (y / 8) * OLED_WIDTH] |= (1 << (y % 8));
    else    oled_buf[x + (y / 8) * OLED_WIDTH] &= ~(1 << (y % 8));
}

static void OLED_Rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for (uint8_t i = x; i < x + w; i++)
        for (uint8_t j = y; j < y + h; j++)
            OLED_Pixel(i, j, true);
}

static int FontIdx(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'z') return 10 + (c - 'a');
    if (c == ':') return 36;
    return 37; // Spasi
}

static void OLED_Text(uint8_t x, uint8_t y, const char *s) {
    while (*s) {
        int idx = FontIdx(*s++);
        for (uint8_t col = 0; col < 5; col++) {
            uint8_t b = font5x7[idx][col];
            for (uint8_t row = 0; row < 7; row++) {
                if (b & (1 << row)) OLED_Pixel(x + col, y + row, true);
            }
        }
        x += 6;
    }
}

// --- Fungsi Buzzer PWM (PA8 / TIM1_CH1) ---
static void Buzzer_Beep(uint32_t freq_hz, uint32_t ms) {
    if (freq_hz == 0) return;
    uint32_t period = (1000000 / freq_hz) - 1;
    __HAL_TIM_SET_AUTORELOAD(&htim1, period);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, period / 2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_Delay(ms);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
}

// Nada kalau kalah (frekuensi Hz, durasi ms)
static void Buzzer_GameOver(void) {
    Buzzer_Beep(1500, 150);
    HAL_Delay(50);
    Buzzer_Beep(1200, 150);
    HAL_Delay(50);
    Buzzer_Beep(1000, 300);
}

// --- Pembacaan Analog Joystick KY-023 (PA0 & PA1) ---
static uint32_t Read_ADC(uint32_t ch) {
    ADC_ChannelConfTypeDef s = {0};
    s.Channel = ch;
    s.Rank = 1;
    s.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &s);
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint32_t v = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return v;
}

static void Read_Joystick(void) {
    // Ambil rata-rata 4x pembacaan agar noise/drift hilang
    uint32_t x = 0, y = 0;
    for (int i = 0; i < 4; i++) {
        x += Read_ADC(ADC_CHANNEL_0); // PA0 (VRX)
        y += Read_ADC(ADC_CHANNEL_1); // PA1 (VRY)
    }
    x /= 4;
    y /= 4;

    // Deadzone seimbang (atur klo analog masih nge-drift)
    if (x < 900 && dir != DIR_RIGHT)       next_dir = DIR_LEFT;
    else if (x > 3200 && dir != DIR_LEFT)  next_dir = DIR_RIGHT;
    else if (y < 780 && dir != DIR_DOWN)   next_dir = DIR_UP;
    else if (y > 3100 && dir != DIR_UP)    next_dir = DIR_DOWN;
}

// --- Logika Snake Game ---
static void Spawn_Food(void) {
    bool ok = false;
    while (!ok) {
        ok = true;
        food.x = rand() % GRID_W;
        food.y = TOP_BAR_ROWS + (rand() % (GRID_H - TOP_BAR_ROWS));
        for (uint16_t i = 0; i < snake_len; i++) {
            if (snake[i].x == food.x && snake[i].y == food.y) {
                ok = false;
                break;
            }
        }
    }
}

static void Reset_Game(void) {
    snake_len = 3;
    dir = DIR_RIGHT;
    next_dir = DIR_RIGHT;
    score = 0;
    is_gameover = false;

    int8_t sx = GRID_W / 2;
    int8_t sy = (GRID_H + TOP_BAR_ROWS) / 2;
    for (uint16_t i = 0; i < snake_len; i++) {
        snake[i].x = sx - i;
        snake[i].y = sy;
    }

    srand(HAL_GetTick() + Read_ADC(ADC_CHANNEL_0));
    Spawn_Food();
    Buzzer_Beep(900, 50);
    Buzzer_Beep(1350, 70);
}

static void Update_Game(void) {
    if (is_gameover) return;
    dir = next_dir;

    Coord_t head = snake[0];
    if (dir == DIR_UP)         head.y--;
    else if (dir == DIR_DOWN)  head.y++;
    else if (dir == DIR_LEFT)  head.x--;
    else if (dir == DIR_RIGHT) head.x++;

    // Cek tabrakan dinding
        if (head.x < 0 || head.x >= GRID_W || head.y < TOP_BAR_ROWS || head.y >= GRID_H) {
            is_gameover = true;
            Buzzer_GameOver();
            return;
        }

        // Cek tabrakan tubuh sendiri
        for (uint16_t i = 0; i < snake_len; i++) {
            if (snake[i].x == head.x && snake[i].y == head.y) {
                is_gameover = true;
                Buzzer_GameOver();
                return;
            }
        }

    // Geser badan ular
    for (uint16_t i = snake_len; i > 0; i--) snake[i] = snake[i - 1];
    snake[0] = head;

    // Makan apel
    if (head.x == food.x && head.y == food.y) {
        if (snake_len < MAX_SNAKE_LEN - 1) snake_len++;
        score += 1;
        if (score > best_score) best_score = score;
        Buzzer_Beep(1500, 45);
        Spawn_Food();
    }
}

static void Draw_Game(void) {
    memset(oled_buf, 0, sizeof(oled_buf));

    if (!is_started) {
        uint32_t t = HAL_GetTick();

        // 1. Judul tetap di tengah (sedikit dinaikkan agar proporsional tanpa bar skor)
        OLED_Text(34, 14, "SNAKE GAME");

        // 2. Teks berkedip setiap 500 ms
        if ((t / 500) % 2 == 0) {
            OLED_Text(22, 30, "PRESS JOYSTICK");
            OLED_Text(37, 42, "TO START");
        }

        // 3. Animasi ular kecil berjalan horizontal di bagian bawah (y = 56)
        int anim_x = (t / 40) % (OLED_WIDTH + 20) - 20;
        for (int i = 0; i < 5; i++) {
            int seg_x = anim_x - (i * 4);
            if (seg_x >= 0 && seg_x < OLED_WIDTH - 3) {
                OLED_Rect(seg_x, 56, 3, 3);
            }
        }

        OLED_Flush();
        return;
    }

    // Baris skor & garis pembatas HANYA digambar saat game sudah dimulai / Game Over
        char buf[20];
        sprintf(buf, "SCORE: %u", score);
        OLED_Text(2, 2, buf);
        sprintf(buf, "HI:%u", best_score);
        OLED_Text(84, 2, buf);
        for (uint8_t x = 0; x < OLED_WIDTH; x++) OLED_Pixel(x, 11, true);

    if (is_gameover) {
        OLED_Text(37, 18, "GAME OVER");
        OLED_Text(22, 34, "PRESS JOYSTICK");
        OLED_Text(37, 46, "TO RESET");
        OLED_Flush();
        return;
    }

    // Apel
    OLED_Rect(food.x * CELL_SIZE + 1, food.y * CELL_SIZE + 1, 3, 3);

    // Ular
    for (uint16_t i = 0; i < snake_len; i++) {
        uint8_t sz = (i == 0) ? CELL_SIZE : (CELL_SIZE - 1);
        OLED_Rect(snake[i].x * CELL_SIZE, snake[i].y * CELL_SIZE, sz, sz);
    }

    OLED_Flush();
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
  OLED_Init();
  uint32_t last_step = HAL_GetTick();
  if (HAL_I2C_IsDeviceReady(&hi2c1, (0x3C << 1), 3, 100) == HAL_OK) {
      HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // LED C13 NYALA TERUS = terdeteksi di 0x3C
      HAL_Delay(3000);
  } else if (HAL_I2C_IsDeviceReady(&hi2c1, (0x3D << 1), 3, 100) == HAL_OK) {
      for (int i = 0; i < 10; i++) { // LED C13 KEDIP CEPAT = terdeteksi di 0x3D
          HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
          HAL_Delay(100);
      }
  } else {
      for (int i = 0; i < 4; i++) { // LED C13 KEDIP LAMBAT = OLED tidak merespons sama sekali
          HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
          HAL_Delay(600);
      }
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
    {
 /* USER CODE END WHILE */

 /* USER CODE BEGIN 3 */
 // Tombol SW Joystick (PA2, Active Low karena Pull-Up)
      if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET) {
          HAL_Delay(25);
          if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET) {
              if (!is_started || is_gameover) {
                  is_started = true;
                  HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
                  Reset_Game();

              }
              while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET);
          }
      }

      if (is_started && !is_gameover) {
              Read_Joystick();
              uint32_t speed = (score < 120) ? (150 - score) : 30;
              if (HAL_GetTick() - last_step >= speed) {
                  last_step = HAL_GetTick();
                  Update_Game();
                  Draw_Game();
              }
      } else {
                Draw_Game();
                HAL_Delay(40);
            }
    }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 84;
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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 83;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin : PA2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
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
