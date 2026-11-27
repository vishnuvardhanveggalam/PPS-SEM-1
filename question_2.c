/*
 * Question 2: Telemetry classification with version-aware policy switch at index k.
 * Critical: temp >= 80 or voltage < 3.0 or watchdog == 1
 * Amber: temp >= 70 or voltage < 3.3
 * Missing voltage: -1.0f
 * Policy change at record index k: Missing voltage reading must not be called nominal.
 * Stops acquisition loop after repeated critical frames.
 */

#include <stdio.h>
#include <stdbool.h>

typedef enum {
    STATUS_NOMINAL = 0,
    STATUS_AMBER,
    STATUS_CRITICAL,
    STATUS_REJECTED_MISSING_VOLT
} FrameStatus;

typedef struct {
    double temp;
    double voltage;
    int watchdog;
} TelemetryFrame;

typedef struct {
    int record_index;
    int policy_version;
    FrameStatus status;
} AuditLog;

/* Version-aware classifier */
FrameStatus classify_frame(TelemetryFrame f, int index, int policy_switch_k) {
    bool is_missing_voltage = (f.voltage < 0.0); /* -1 denotes missing */

    /* Check critical conditions first (applies across both policies) */
    if (f.temp >= 80.0 || f.watchdog == 1 || (!is_missing_voltage && f.voltage < 3.0)) {
        return STATUS_CRITICAL;
    }

    /* At record index k, enforce: A missing voltage reading must not be called nominal */
    if (index >= policy_switch_k && is_missing_voltage) {
        return STATUS_REJECTED_MISSING_VOLT;
    }

    /* Check amber conditions */
    if (f.temp >= 70.0 || (!is_missing_voltage && f.voltage < 3.3)) {
        return STATUS_AMBER;
    }

    return STATUS_NOMINAL;
}

int main(void) {
    TelemetryFrame stream[] = {
        {65.0, 3.5, 0},   /* idx 0: Nominal */
        {68.0, -1.0, 0},  /* idx 1: Missing voltage BEFORE k=2 -> Nominal under old policy */
        {68.0, -1.0, 0},  /* idx 2: Missing voltage AT k=2 -> Rejected/Non-nominal under new policy */
        {82.0, 3.4, 0},   /* idx 3: Critical 1 */
        {75.0, 2.8, 1},   /* idx 4: Critical 2 -> Loop halts */
        {60.0, 3.6, 0}    /* idx 5: Unprocessed due to halt */
    };

    int n = sizeof(stream) / sizeof(stream[0]);
    int policy_switch_k = 2;
    int critical_limit = 2;
    int consecutive_critical = 0;

    AuditLog logs[10];
    int processed_count = 0;
    int rejected_count = 0;

    for (int i = 0; i < n; i++) {
        FrameStatus st = classify_frame(stream[i], i, policy_switch_k);
        logs[processed_count].record_index = i;
        logs[processed_count].policy_version = (i >= policy_switch_k) ? 2 : 1;
        logs[processed_count].status = st;
        processed_count++;

        if (st == STATUS_REJECTED_MISSING_VOLT) {
            rejected_count++;
            consecutive_critical = 0;
        } else if (st == STATUS_CRITICAL) {
            consecutive_critical++;
            if (consecutive_critical >= critical_limit) {
                printf("Halting acquisition loop at record %d due to repeated critical frames.\n", i);
                break;
            }
        } else {
            consecutive_critical = 0;
        }
    }

    printf("\nPer-Record Audit Trail (Total Processed: %d, Rejected: %d):\n", processed_count, rejected_count);
    for (int i = 0; i < processed_count; i++) {
        printf("Record %d [Policy v%d]: Status = %d\n",
               logs[i].record_index, logs[i].policy_version, logs[i].status);
    }

    return 0;
}
