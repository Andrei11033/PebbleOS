/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "hr_detail_card.h"

#include "detail_card.h"
#include "health_chart.h"

#include <stdio.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/units.h>

#include <applib/app_malloc.h>
#include <applib/fonts/codepoint.h>
#include <applib/platform.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/activity/health_util.h>
#include <shell/system_theme.h>

typedef struct HealthHrDetailCard {
  HealthData *health_data;
  int16_t num_headings;
  HealthDetailHeading headings[MAX_NUM_HEADINGS];

  int16_t num_zones;
  HealthDetailZone zones[MAX_NUM_ZONES];

  HealthChart chart;
  HealthChart spo2_chart;
  HealthDetailSection spo2_section;
} HealthHrDetailCardData;

#define DEFAULT_MAX_PROGRESS (10 * PBL_SEC_PER_MIN)
#define CHART_HEIGHT PBL_IF_RECT_ELSE((PBL_DISPLAY_HEIGHT * 4) / 9, (PBL_DISPLAY_HEIGHT * 2) / 5)

static void prv_draw_chart(GContext *ctx, const GRect *bounds, void *context) {
  HealthHrDetailCardData *card_data = context;
  health_chart_draw(ctx, bounds, &card_data->chart);
}

static void prv_draw_spo2_chart(GContext *ctx, const GRect *bounds, void *context) {
  HealthHrDetailCardData *card_data = context;
  health_chart_draw(ctx, bounds, &card_data->spo2_chart);
}

static void prv_set_range_value(char *buffer, const size_t buffer_size, const HealthChart *chart,
                                void *i18n_owner) {
  if (chart->latest_minute < 0) {
    strncpy(buffer, EN_DASH, buffer_size);
    return;
  }
  /// Range of heart rate readings, e.g. "52–104 BPM"
  snprintf(buffer, buffer_size, pbl_i18n_get("%d–%d BPM", i18n_owner), chart->min_value,
           chart->max_value);
}

static void prv_set_zone(HealthDetailZone *zone, int32_t minutes, int32_t *max_progress,
                         const size_t buffer_size, const char *zone_label, void *i18n_owner) {
  *zone = (HealthDetailZone){
    .label = app_zalloc_check(buffer_size),
    .progress = minutes * PBL_SEC_PER_MIN,
    .fill_color = PBL_IF_COLOR_ELSE(GColorSunsetOrange, GColorDarkGray),
  };

  int pos = snprintf(zone->label, buffer_size, "%s ", pbl_i18n_get(zone_label, i18n_owner));
  if (zone->progress) {
    health_util_format_hours_and_minutes(zone->label + pos, buffer_size - pos, zone->progress,
                                         i18n_owner);
  }

  if (zone->progress > *max_progress) {
    *max_progress = zone->progress;
  }
}

static void prv_set_heading_value(char *buffer, const size_t buffer_size, const int32_t zone_time_s,
                                  void *i18n_owner) {
  if (zone_time_s == 0) {
    strncpy(buffer, EN_DASH, buffer_size);
    return;
  }

  health_util_format_hours_and_minutes(buffer, buffer_size, zone_time_s, i18n_owner);
}

static void prv_set_spo2_section(HealthHrDetailCardData *card_data) {
  // Use the same day history and chart presentation as HR, with a 100 percent ceiling.
  uint8_t *minute_spo2 = app_malloc_check(ACTIVITY_MINUTE_HEART_RATE_MAX_MINUTES);
  const uint16_t num_minutes = health_data_spo2_get_today(card_data->health_data, minute_spo2);
  const HealthChartData today = {.minute_value = minute_spo2, .num_minutes = num_minutes};
  health_chart_init(&card_data->spo2_chart, &today, HEALTH_CHART_SPO2_MIN_AXIS_SPAN,
                    HEALTH_CHART_SPO2_AXIS_STEP, HEALTH_CHART_SPO2_MAX_AXIS_VALUE);
  app_free(minute_spo2);

  char *range_value = app_zalloc_check(16);
  if (card_data->spo2_chart.latest_minute < 0) {
    strncpy(range_value, EN_DASH, 16);
  } else {
    snprintf(range_value, 16, pbl_i18n_get("%u–%u%%", card_data),
             (unsigned)card_data->spo2_chart.min_value, (unsigned)card_data->spo2_chart.max_value);
  }

  card_data->spo2_section = (HealthDetailSection){
    .title = pbl_i18n_get("SpO2", card_data),
    .chart =
        {
          .height = CHART_HEIGHT,
          .bg_color = HEALTH_CHART_BG_COLOR,
          .draw = prv_draw_spo2_chart,
          .context = card_data,
        },
    .heading = {
      .primary_label = (char *)pbl_i18n_get("TODAY'S RANGE", card_data),
      .primary_value = range_value,
      .fill_color = HEALTH_CHART_BG_COLOR,
      .outline_color = GColorClear,
    },
  };
}

Window *health_hr_detail_card_create(HealthData *health_data, const HealthChartData *today) {
  HealthHrDetailCardData *card_data = app_zalloc_check(sizeof(HealthHrDetailCardData));
  card_data->health_data = health_data;

  bool heart_rate_enabled = true;
  bool spo2_enabled = false;
#ifdef CONFIG_HRM
  heart_rate_enabled = activity_prefs_heart_rate_is_enabled();
  spo2_enabled = activity_prefs_spo2_is_enabled();
#endif

  if (spo2_enabled) {
    prv_set_spo2_section(card_data);
  }

  int32_t max_progress = DEFAULT_MAX_PROGRESS;
  HealthDetailChart chart = {0};
  if (heart_rate_enabled) {
    const int32_t zone1_minutes = health_data_hr_get_zone1_minutes(health_data);
    const int32_t zone2_minutes = health_data_hr_get_zone2_minutes(health_data);
    const int32_t zone3_minutes = health_data_hr_get_zone3_minutes(health_data);
    const int32_t zone_time_minutes = zone1_minutes + zone2_minutes + zone3_minutes;
    const size_t buffer_size = 32;

    prv_set_zone(&card_data->zones[card_data->num_zones++], zone1_minutes, &max_progress,
                 buffer_size, pbl_i18n_noop("Fat Burn"), card_data);
    prv_set_zone(&card_data->zones[card_data->num_zones++], zone2_minutes, &max_progress,
                 buffer_size, pbl_i18n_noop("Endurance"), card_data);
    prv_set_zone(&card_data->zones[card_data->num_zones++], zone3_minutes, &max_progress,
                 buffer_size, pbl_i18n_noop("Performance"), card_data);

    health_chart_init(&card_data->chart, today, HEALTH_CHART_HR_MIN_AXIS_SPAN,
                      HEALTH_CHART_HR_AXIS_STEP, 0);

    HealthDetailHeading *range_heading = &card_data->headings[card_data->num_headings++];
    *range_heading = (HealthDetailHeading){
      /// Heading above a chart of today's heart rate and its lowest to highest reading
      .primary_label = (char *)pbl_i18n_get("TODAY'S RANGE", card_data),
      .primary_value = app_zalloc_check(buffer_size),
      // One block with the chart's box
      .fill_color = HEALTH_CHART_BG_COLOR,
      .outline_color = GColorClear,
    };
    prv_set_range_value(range_heading->primary_value, buffer_size, &card_data->chart, card_data);

    HealthDetailHeading *heading = &card_data->headings[card_data->num_headings++];

    *heading = (HealthDetailHeading){
      /// Heading above the time spent in each heart rate zone today
      .primary_label = (char *)pbl_i18n_get("TIME IN ZONES", card_data),
      .primary_value = app_zalloc_check(buffer_size),
      .fill_color = PBL_IF_COLOR_ELSE(GColorDarkCandyAppleRed, GColorWhite),
      .outline_color = PBL_IF_COLOR_ELSE(GColorClear, GColorBlack),
    };

    prv_set_heading_value(heading->primary_value, buffer_size,
                          (zone_time_minutes * PBL_SEC_PER_MIN), card_data);

    chart = (HealthDetailChart){
      .height = CHART_HEIGHT,
      .bg_color = HEALTH_CHART_BG_COLOR,
      .draw = prv_draw_chart,
      .context = card_data,
    };
  }

  const HealthDetailCardConfig config = {
    .num_headings = card_data->num_headings,
    .headings = card_data->headings,
    .weekly_max = max_progress,
    .bg_follows_theme = true,
    .num_zones = card_data->num_zones,
    .zones = card_data->zones,
    .chart = heart_rate_enabled ? &chart : nullptr,
    .section = spo2_enabled ? &card_data->spo2_section : nullptr,
    .data = card_data,
  };

  return (Window *)health_detail_card_create(&config);
}

void health_hr_detail_card_destroy(Window *window) {
  HealthDetailCard *card = (HealthDetailCard *)window;
  HealthHrDetailCardData *card_data = card->data;
  for (int i = 0; i < card_data->num_headings; i++) {
    app_free(card_data->headings[i].primary_value);
  }
  for (int i = 0; i < card_data->num_zones; i++) {
    app_free(card_data->zones[i].label);
  }
  app_free(card_data->spo2_section.heading.primary_value);
  app_free(card_data->spo2_section.heading.secondary_value);
  health_chart_deinit(&card_data->spo2_chart);
  health_chart_deinit(&card_data->chart);
  pbl_i18n_free_all(card_data);
  app_free(card_data);
  health_detail_card_destroy(card);
}
