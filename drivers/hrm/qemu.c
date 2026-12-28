/* SPDX-FileCopyrightText: 2025 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/drivers/hrm/qemu.h>

#if defined(CONFIG_DEMO_APP_SPO2_TEST) || defined(CONFIG_DEMO_APP_HRM_DEMO)
#include <pbl/kernel/time.h>
#include <pbl/kernel/work.h>

#include <pebble/services/hrm/hrm_manager.h>

static void prv_spo2_work_handler(struct pbl_work *work);
static PBL_DELAYED_WORK_DEFINE(s_spo2_work, prv_spo2_work_handler);
#endif

void hrm_init(HRMDevice *dev) {
}

bool hrm_enable(HRMDevice *dev, HRMFeature features, bool low_latency) {
  dev->state->enabled = true;

#if defined(CONFIG_DEMO_APP_SPO2_TEST) || defined(CONFIG_DEMO_APP_HRM_DEMO)
  if (features & (HRMFeature_BPM | HRMFeature_SpO2)) {
    pbl_delayed_work_reschedule(&pbl_sys_workq, &s_spo2_work, PBL_MSEC(1000));
  }
#endif

  return true;
}

void hrm_disable(HRMDevice *dev) {
  dev->state->enabled = false;

#if defined(CONFIG_DEMO_APP_SPO2_TEST) || defined(CONFIG_DEMO_APP_HRM_DEMO)
  pbl_delayed_work_cancel(&s_spo2_work);
#endif
}

bool hrm_is_enabled(HRMDevice *dev) {
  return dev->state->enabled;
}

void hrm_set_activity_scene(HRMDevice *dev, HRMActivityScene scene) {
  (void)dev;
  (void)scene;
}

#if defined(CONFIG_DEMO_APP_SPO2_TEST) || defined(CONFIG_DEMO_APP_HRM_DEMO)
static void prv_spo2_work_handler(struct pbl_work *work) {
  (void)work;

  // Cycle repeatable readings so the demo can exercise the history chart.
  static const uint8_t samples[] = {97, 98, 99, 98, 97, 96};
  static uint8_t sample_index = 0;

  const HRMData data = {
    .features = HRMFeature_BPM | HRMFeature_SpO2,
    .hrm_bpm = (uint8_t)(72 + sample_index),
    .hrm_confidence = 100,
    .spo2_percent = samples[sample_index],
    .spo2_confidence = 100,
    .spo2_valid_level = 1,
  };

  sample_index++;
  if (sample_index >= sizeof(samples)) {
    sample_index = 0;
  }

  pbl_delayed_work_reschedule(&pbl_sys_workq, &s_spo2_work, PBL_MSEC(1000));
  hrm_manager_new_data_cb(&data);
}
#endif
