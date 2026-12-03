#include "haptics.h"

#include <stdbool.h>
#include <string.h>

enum {
  GROUP_SIZE = HAPTICS_MOTOR_COUNT / 2,
  TAP_MS = 250,
  SCAN_STEP_MS = TAP_MS + 150,
  SCAN_GROUP_MS = (GROUP_SIZE - 1) * SCAN_STEP_MS + TAP_MS,
  ARM_SCAN_START_MS = SCAN_GROUP_MS + 450,
  CRAWL_STEP_MS = 100,
  CRAWL_PULSE_MS = 140,
  CRAWL_MS = (GROUP_SIZE - 1) * CRAWL_STEP_MS + CRAWL_PULSE_MS,
  GRAZE_MS = 130
};

typedef enum { IDLE, TAP, CRAWL, GRAZE } Effect;

typedef struct {
  Effect effect;
  uint8_t channel;
  uint32_t started;
} Playback;

static Playback back;
static Playback arm;
static bool scanning;
static uint32_t scanStarted;

static void StopEffects(void)
{
  scanning = false;
  back.effect = IDLE;
  arm.effect = IDLE;
}

void Haptics_Command(uint8_t command, uint32_t now)
{
  if (command >= '1' && command <= '8')
  {
    const uint8_t motor = command - '1';
    Playback *group = motor < GROUP_SIZE ? &back : &arm;
    scanning = false;
    *group = (Playback){TAP, motor % GROUP_SIZE, now};
  }
  else if (command == 'C')
  {
    scanning = false;
    arm = (Playback){CRAWL, 0, now};
  }
  else if (command >= 'a' && command <= 'd')
  {
    scanning = false;
    arm = (Playback){GRAZE, command - 'a', now};
  }
  else if (command == 'T')
  {
    StopEffects();
    scanning = true;
    scanStarted = now;
  }
  else if (command == 'X')
  {
    StopEffects();
  }
}

static uint16_t TapDuty(uint32_t elapsed)
{
  if (elapsed >= TAP_MS)
  {
    return 0;
  }
  return elapsed < 50 ? HAPTICS_PWM_COUNTS : 750;
}

static void RenderScan(uint32_t elapsed, uint16_t *duty)
{
  const uint32_t channel = elapsed / SCAN_STEP_MS;
  duty[channel] = TapDuty(elapsed % SCAN_STEP_MS);
}

static void RenderGroup(Playback *group, uint32_t now, uint16_t *duty)
{
  const uint32_t elapsed = now - group->started;
  switch (group->effect)
  {
    case TAP:
      duty[group->channel] = TapDuty(elapsed);
      if (elapsed >= TAP_MS)
      {
        group->effect = IDLE;
      }
      break;

    case CRAWL:
      if (elapsed >= CRAWL_MS)
      {
        group->effect = IDLE;
        break;
      }
      for (uint8_t i = 0; i < GROUP_SIZE; ++i)
      {
        const uint32_t age = elapsed - i * CRAWL_STEP_MS;
        if (age < 40)
        {
          duty[i] = HAPTICS_PWM_COUNTS;
        }
        else if (age < 100)
        {
          duty[i] = 700;
        }
        else if (age < CRAWL_PULSE_MS)
        {
          duty[i] = 700 * (CRAWL_PULSE_MS - age) / 40;
        }
      }
      break;

    case GRAZE:
      if (elapsed >= GRAZE_MS)
      {
        group->effect = IDLE;
      }
      else
      {
        duty[group->channel] = elapsed < 35 ? HAPTICS_PWM_COUNTS : 500;
      }
      break;

    case IDLE:
      break;
  }
}

void Haptics_Render(uint32_t now, uint16_t duty[HAPTICS_MOTOR_COUNT])
{
  memset(duty, 0, HAPTICS_MOTOR_COUNT * sizeof(duty[0]));
  if (scanning)
  {
    const uint32_t elapsed = now - scanStarted;
    if (elapsed < SCAN_GROUP_MS)
    {
      RenderScan(elapsed, duty);
    }
    else if (elapsed >= ARM_SCAN_START_MS && elapsed - ARM_SCAN_START_MS < SCAN_GROUP_MS)
    {
      RenderScan(elapsed - ARM_SCAN_START_MS, duty + GROUP_SIZE);
    }
    else if (elapsed >= ARM_SCAN_START_MS + SCAN_GROUP_MS)
    {
      scanning = false;
    }
    return;
  }

  RenderGroup(&back, now, duty);
  RenderGroup(&arm, now, duty + GROUP_SIZE);
}
