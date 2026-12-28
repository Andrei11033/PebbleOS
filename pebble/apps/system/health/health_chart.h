/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <pbl/util/units.h>

#include <applib/graphics/gtypes.h>

//! Background the chart is drawn over
#define HEALTH_CHART_BG_COLOR PBL_IF_COLOR_ELSE(GColorMelon, GColorWhite)

//! Hour labels along the x axis, spaced evenly from midnight
#define HEALTH_CHART_NUM_HOUR_LABELS 4

//! Readings further apart than this split a bucket into separate clusters
#define HEALTH_CHART_CLUSTER_GAP 10

#define HEALTH_CHART_HR_MIN_AXIS_SPAN    30
#define HEALTH_CHART_HR_AXIS_STEP        10
#define HEALTH_CHART_SPO2_MIN_AXIS_SPAN  10
#define HEALTH_CHART_SPO2_AXIS_STEP      5
#define HEALTH_CHART_SPO2_MAX_AXIS_VALUE 100

//! A group of nearby readings within a time bucket; a single value when min equals max
typedef struct {
  uint8_t min_value;
  uint8_t max_value;
} HealthChartCluster;

typedef struct {
  //! Metric value for each minute since local midnight, 0 when there is no reading
  const uint8_t *minute_value;
  //! Number of entries in minute_value
  uint16_t num_minutes;
} HealthChartData;

//! Sorts readings in place and groups them into clusters split at gaps larger than
//! HEALTH_CHART_CLUSTER_GAP.
//! @return Number of clusters written, at most max_clusters
size_t health_chart_cluster(uint8_t *values, size_t num_values, HealthChartCluster *clusters,
                            size_t max_clusters);

//! A day's readings grouped for drawing, built once by health_chart_init
typedef struct {
  //! Every hour's clusters in hour order, null when there are no readings
  HealthChartCluster *clusters;
  //! Index in clusters of each hour's first cluster, then the total number of clusters
  uint16_t hour_start[PBL_HOUR_PER_DAY + 1];
  //! Minute of the latest reading, -1 if there are none
  int16_t latest_minute;
  uint8_t latest_value;
  uint8_t min_value;
  uint8_t max_value;
  uint8_t min_axis_span;
  uint8_t axis_step;
  //! Optional maximum value shown on the vertical axis; zero means no limit
  uint8_t max_axis_value;
  //! Formatted with AM/PM until the first draw finds they don't fit
  char hour_labels[HEALTH_CHART_NUM_HOUR_LABELS][16];
  bool labels_checked;
} HealthChart;

//! Groups the day's readings into hourly clusters. The data isn't needed after this returns.
void health_chart_init(HealthChart *chart, const HealthChartData *data, uint8_t min_axis_span,
                       uint8_t axis_step, uint8_t max_axis_value);

//! Frees what health_chart_init allocated
void health_chart_deinit(HealthChart *chart);

//! Draws a 24 hour range chart of the day's metric, one bar per hour, in the given bounds
void health_chart_draw(GContext *ctx, const GRect *bounds, HealthChart *chart);
