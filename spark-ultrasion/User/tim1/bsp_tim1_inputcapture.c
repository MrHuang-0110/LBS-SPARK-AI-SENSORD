#include "tim1/bsp_tim1_inputcapture.h"

/* 全局定时器句柄（在此文件中定义） */
TIM_HandleTypeDef    TimHandle;
TIM_IC_InitTypeDef   sICConfig;

/* 由 header 声明的全局变量，这里定义一次 */
volatile uint32_t ic_rising = 0;
volatile uint32_t ic_falling0 = 0;
volatile uint8_t is_first = 1;
volatile uint32_t pulse_width_us = 0;

volatile uint8_t echo_done = 0;
volatile uint32_t echo_start_tick = 0;


/* ======= 辅助：安全切换通道极性（不使用 CCxNP 宏） ======= */
/* 将 TIM_CH1 设置为上升沿捕获 */
static void set_ch1_rising(TIM_HandleTypeDef *htim)
{
    /* 先关闭 CH1（清 CC1E）以安全修改 */
#ifdef TIM_CCER_CC1E
    htim->Instance->CCER &= ~TIM_CCER_CC1E;
#else
    htim->Instance->CCER &= ~(1U << 0); // CC1E 假定为位0（通常如此）
#endif

    /* 清除 CC1P（极性位），设为上升沿 */
#ifdef TIM_CCER_CC1P
    htim->Instance->CCER &= ~TIM_CCER_CC1P;
#else
    htim->Instance->CCER &= ~(1U << 1); // CC1P 通常为位1（如果宏不存在则尝试）
#endif

    /* 若存在 CC1NP 位，也清除（用条件编译保护） */
#ifdef TIM_CCER_CC1NP
    htim->Instance->CCER &= ~TIM_CCER_CC1NP;
#endif

    /* 重新使能 CH1 */
#ifdef TIM_CCER_CC1E
    htim->Instance->CCER |= TIM_CCER_CC1E;
#else
    htim->Instance->CCER |= (1U << 0);
#endif
}

/* 将 TIM_CH1 设置为下降沿捕获 */
static void set_ch1_falling(TIM_HandleTypeDef *htim)
{
    /* 先关闭 CH1 */
#ifdef TIM_CCER_CC1E
    htim->Instance->CCER &= ~TIM_CCER_CC1E;
#else
    htim->Instance->CCER &= ~(1U << 0);
#endif

    /* 设置 CC1P = 1（下降沿） */
#ifdef TIM_CCER_CC1P
    htim->Instance->CCER |= TIM_CCER_CC1P;
#else
    htim->Instance->CCER |= (1U << 1);
#endif

#ifdef TIM_CCER_CC1NP
    htim->Instance->CCER &= ~TIM_CCER_CC1NP; /* 如果有 NP，清它 */
#endif

    /* 重新使能 CH1 */
#ifdef TIM_CCER_CC1E
    htim->Instance->CCER |= TIM_CCER_CC1E;
#else
    htim->Instance->CCER |= (1U << 0);
#endif
}

/* ========== 初始化函数 ========== */
void Advanced_Timer1_InpuCapture_Init(void)
{
    /* TIM1 base init */
    TimHandle.Instance = TIM1;

    /* 设成 1 MHz 计数 => 1 tick = 1 us
       你的 PCLK/定时器时钟是 24MHz（你之前说的），因此 PSC=24-1 */
    TimHandle.Init.Prescaler         = 24 - 1;   // 24MHz / 24 = 1 MHz
    TimHandle.Init.Period            = 65535;    // 最大测量范围 ~65ms
    TimHandle.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    TimHandle.Init.CounterMode       = TIM_COUNTERMODE_UP;
    TimHandle.Init.RepetitionCounter = 0;
    TimHandle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    HAL_TIM_Base_Init(&TimHandle);
    HAL_TIM_Base_Start(&TimHandle); /* 启动基本计数（用于读 CNT if needed） */

    /* 输入捕获配置：初始为上升沿捕获 */
    sICConfig.ICPolarity  = TIM_ICPOLARITY_RISING;      /* HAL 层参数，仅用于配置 */
    sICConfig.ICSelection = TIM_ICSELECTION_DIRECTTI;
    sICConfig.ICPrescaler = TIM_ICPSC_DIV1;
    sICConfig.ICFilter    = 0;
    HAL_TIM_IC_ConfigChannel(&TimHandle, &sICConfig, TIM_CHANNEL_1);

    /* 启动输入捕获中断（HAL 内部会开启 CCRx 中断） */
    HAL_TIM_IC_Start_IT(&TimHandle, TIM_CHANNEL_1);

    /* 为保险起见，强制设置 CCER 为上升沿（直接寄存器操作） */
    set_ch1_rising(&TimHandle);
}

/* ========== MSP 初始化（GPIO + 中断） ========== */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef   GPIO_InitStruct;

    /* 仅在初始化 TIM1 时配置一次 */
    if (htim->Instance == TIM1)
    {
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_TIM1_CLK_ENABLE();

        /* PA0 -> TIM1_CH1 (注意 AF 设置与芯片手册一致) */
        GPIO_InitStruct.Pin = GPIO_PIN_0;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF2_TIM1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        /* 中断优先级与使能（你原来的设定） */
        HAL_NVIC_SetPriority(TIM1_CC_IRQn, 3, 0);
        HAL_NVIC_EnableIRQ(TIM1_CC_IRQn);
    }
}

/* ========== 输入捕获回调（上升->切下降，下降计算脉宽） ========== */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM1) return; /* 仅 TIM1 */

    /* HAL 提供的 channel 判断： */
    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        uint32_t cap = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

        if (is_first)
        {
            /* 捕获到上升沿时间 */
            ic_rising = cap;
            is_first = 0;
            echo_done = 0; /* 开始等待回波 */

            /* 切换到下降沿捕获（直接操作 CCER） */
            set_ch1_falling(htim);
        }
        else
        {
            /* 捕获到下降沿，计算脉宽（us） */
            ic_falling0 = cap;
            is_first = 1;

            /* 切换回上升沿，准备下一次测量 */
            set_ch1_rising(htim);

            /* 计算差值并处理溢出 */
            if (ic_falling0 >= ic_rising)
                pulse_width_us = ic_falling0 - ic_rising;
            else
                pulse_width_us = (uint32_t)(65536UL - ic_rising + ic_falling0);

            echo_done = 1; /* 标志捕获成功 */
        }
    }
}

///* 若你需要 IRQ Handler（通常 HAL 提供 weak handler），确保在 startup 中有 TIM1_CC_IRQHandler */
//void TIM1_CC_IRQHandler(void)
//{
//    HAL_TIM_IRQHandler(&TimHandle);
//}
