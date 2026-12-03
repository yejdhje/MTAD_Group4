#include "motor_output.h"

static const uint32_t channels[] = {
  TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
};
enum { GROUP_SIZE = sizeof(channels) / sizeof(channels[0]) };
_Static_assert(HAPTICS_MOTOR_COUNT == 2 * GROUP_SIZE, "Unexpected motor count");

static TIM_HandleTypeDef *timers[2];
static uint16_t lastDuty[HAPTICS_MOTOR_COUNT];

void MotorOutput_ConfigureTimer(TIM_HandleTypeDef *timer)
{
  TIM_OC_InitTypeDef pwm = {
    .OCMode = TIM_OCMODE_PWM1,
    .Pulse = 0,
    .OCPolarity = TIM_OCPOLARITY_HIGH,
    .OCFastMode = TIM_OCFAST_DISABLE
  };

  for (uint8_t i = 0; i < GROUP_SIZE; ++i)
  {
    if (HAL_TIM_PWM_ConfigChannel(timer, &pwm, channels[i]) != HAL_OK)
    {
      Error_Handler();
    }
  }
}

void MotorOutput_Start(TIM_HandleTypeDef *backTimer, TIM_HandleTypeDef *armTimer)
{
  timers[0] = backTimer;
  timers[1] = armTimer;
  for (uint8_t motor = 0; motor < HAPTICS_MOTOR_COUNT; ++motor)
  {
    if (HAL_TIM_PWM_Start(timers[motor / GROUP_SIZE], channels[motor % GROUP_SIZE]) != HAL_OK)
    {
      Error_Handler();
    }
  }
}

void MotorOutput_Apply(const uint16_t duty[HAPTICS_MOTOR_COUNT])
{
  uint16_t active = 0;
  for (uint8_t motor = 0; motor < HAPTICS_MOTOR_COUNT; ++motor)
  {
    active |= duty[motor];
    if (duty[motor] != lastDuty[motor])
    {
      TIM_HandleTypeDef *timer = timers[motor / GROUP_SIZE];
      uint32_t channel = channels[motor % GROUP_SIZE];
      __HAL_TIM_SET_COMPARE(timer, channel, duty[motor]);
      lastDuty[motor] = duty[motor];
    }
  }
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, active ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
