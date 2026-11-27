/*
 * Question 5: Separate frame validation, anomaly scoring, and channel selection
 * with output parameters for status and selected index.
 * Policy is injected via function pointer so core computation stays untouched.
 * Enforces: An invalid frame must leave the previous selected index untouched.
 */

#include <stdio.h>
#include <stdbool.h>

#define NUM_CHANNELS 4

typedef struct {
    int frame_id;
    int readings[NUM_CHANNELS];
    bool checksum_ok;
} TelemetryFrame;

typedef enum {
    FRAME_OK = 0,
    FRAME_ERR_CHECKSUM,
    FRAME_ERR_RANGE
} FrameStatus;

/* Replaceable Policy Interface */
typedef bool (*ValidationPolicyFn)(const TelemetryFrame *frame, FrameStatus *status_out);

/* Policy V1: Standard sensor range [0, 100] */
bool policy_v1_validate(const TelemetryFrame *frame, FrameStatus *status_out) {
    if (!frame->checksum_ok) {
        *status_out = FRAME_ERR_CHECKSUM;
        return false;
    }
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (frame->readings[i] < 0 || frame->readings[i] > 100) {
            *status_out = FRAME_ERR_RANGE;
            return false;
        }
    }
    *status_out = FRAME_OK;
    return true;
}

/* Policy V2: Stricter sensor range [10, 90] */
bool policy_v2_validate(const TelemetryFrame *frame, FrameStatus *status_out) {
    if (!frame->checksum_ok) {
        *status_out = FRAME_ERR_CHECKSUM;
        return false;
    }
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (frame->readings[i] < 10 || frame->readings[i] > 90) {
            *status_out = FRAME_ERR_RANGE;
            return false;
        }
    }
    *status_out = FRAME_OK;
    return true;
}

/* Core Anomaly Scoring (pure local scope, no globals) */
void compute_anomaly_scores(const TelemetryFrame *frame, int scores[NUM_CHANNELS]) {
    const int BASELINE = 50;
    for (int i = 0; i < NUM_CHANNELS; i++) {
        int diff = frame->readings[i] - BASELINE;
        scores[i] = (diff < 0) ? -diff : diff;
    }
}

/* Core Channel Selection (pure local scope) */
int select_highest_anomaly_channel(const int scores[NUM_CHANNELS]) {
    int best_idx = 0;
    for (int i = 1; i < NUM_CHANNELS; i++) {
        if (scores[i] > scores[best_idx]) {
            best_idx = i;
        }
    }
    return best_idx;
}

/* Orchestrator: Leaves *selected_index untouched if frame is invalid */
void process_telemetry_frame(
    const TelemetryFrame *frame,
    ValidationPolicyFn validate_policy,
    FrameStatus *status_out,
    int *selected_index
) {
    if (!validate_policy(frame, status_out)) {
        /* Invalid frame: do NOT overwrite *selected_index */
        return;
    }

    int scores[NUM_CHANNELS];
    compute_anomaly_scores(frame, scores);
    *selected_index = select_highest_anomaly_channel(scores);
}

int main(void) {
    int selected_channel = -1; /* Initial state */
    FrameStatus status;

    TelemetryFrame f1 = {1, {45, 85, 52, 60}, true};   /* Valid under V1 & V2 -> selects ch 1 */
    TelemetryFrame f2 = {2, {45, 95, 52, 60}, true};   /* Valid under V1 (ch 1), Invalid under V2 */
    TelemetryFrame f3 = {3, {99, 50, 50, 50}, false};  /* Bad checksum -> Invalid under both */

    /* Run with Policy V1 */
    process_telemetry_frame(&f1, policy_v1_validate, &status, &selected_channel);
    printf("Frame 1 (Policy V1): Status=%d, Selected Index=%d\n", status, selected_channel);

    /* Switch to Policy V2 on same caller */
    process_telemetry_frame(&f2, policy_v2_validate, &status, &selected_channel);
    printf("Frame 2 (Policy V2 - Range Fail): Status=%d, Selected Index=%d (Preserved)\n", status, selected_channel);

    process_telemetry_frame(&f3, policy_v2_validate, &status, &selected_channel);
    printf("Frame 3 (Policy V2 - Checksum Fail): Status=%d, Selected Index=%d (Preserved)\n", status, selected_channel);

    return 0;
}
