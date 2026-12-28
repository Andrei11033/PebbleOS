/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <apps/system/health/health_chart.h>
#include <clar.h>

// Clustering
//////////////////////

void test_health_chart__cluster_empty(void) {
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(nullptr, 0, clusters, 4), 0);
}

void test_health_chart__cluster_single(void) {
  uint8_t values[] = {72};
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(values, 1, clusters, 4), 1);
  cl_assert_equal_i(clusters[0].min_value, 72);
  cl_assert_equal_i(clusters[0].max_value, 72);
}

void test_health_chart__cluster_tight(void) {
  uint8_t values[] = {66, 61, 63};
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(values, 3, clusters, 4), 1);
  cl_assert_equal_i(clusters[0].min_value, 61);
  cl_assert_equal_i(clusters[0].max_value, 66);
}

void test_health_chart__cluster_outlier(void) {
  uint8_t values[] = {64, 95, 62};
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(values, 3, clusters, 4), 2);
  cl_assert_equal_i(clusters[0].min_value, 62);
  cl_assert_equal_i(clusters[0].max_value, 64);
  cl_assert_equal_i(clusters[1].min_value, 95);
  cl_assert_equal_i(clusters[1].max_value, 95);
}

void test_health_chart__cluster_gap_at_threshold(void) {
  uint8_t values[] = {60, 60 + HEALTH_CHART_CLUSTER_GAP};
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(values, 2, clusters, 4), 1);
}

void test_health_chart__cluster_two_ranges(void) {
  uint8_t values[] = {104, 70, 106, 74, 72};
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(values, 5, clusters, 4), 2);
  cl_assert_equal_i(clusters[0].min_value, 70);
  cl_assert_equal_i(clusters[0].max_value, 74);
  cl_assert_equal_i(clusters[1].min_value, 104);
  cl_assert_equal_i(clusters[1].max_value, 106);
}

void test_health_chart__cluster_dense_ramp(void) {
  // A workout ramp is one range however wide, as long as readings are close together
  uint8_t values[30];
  for (int i = 0; i < 30; i++) {
    values[i] = 150 - (i * 2);
  }
  HealthChartCluster clusters[4];
  cl_assert_equal_i(health_chart_cluster(values, 30, clusters, 4), 1);
  cl_assert_equal_i(clusters[0].min_value, 92);
  cl_assert_equal_i(clusters[0].max_value, 150);
}

void test_health_chart__cluster_max_clusters(void) {
  uint8_t values[] = {50, 70, 90, 110};
  HealthChartCluster clusters[2];
  cl_assert_equal_i(health_chart_cluster(values, 4, clusters, 2), 2);
  cl_assert_equal_i(clusters[1].min_value, 70);
}
