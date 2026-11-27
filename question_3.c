/*
 * Question 3: Store sensor-by-time telemetry (max 8 channels, 8 samples/channel)
 * and parallel channel IDs. Rank channels by valid anomaly counts.
 * Sentinel values: -1 denotes missing sample, -2 denotes unreported sample.
 * Returns up to top 3 eligible ranks with documented tie-breaking rule (lower channel ID wins),
 * without mutating or corrupting the original telemetry dataset.
 */

#include <stdio.h>
#include <stdbool.h>

#define MAX_CHANNELS 8
#define MAX_SAMPLES  8
#define MISSING_SAMPLE    -1
#define UNREPORTED_SAMPLE -2
#define ANOMALY_THRESHOLD 75

typedef struct {
    int channel_id;
    int anomaly_count;
    int valid_samples;
} RankEntry;

/* Non-destructive top-3 selection using index indirection */
int rank_top_three_channels(
    const int telemetry[MAX_CHANNELS][MAX_SAMPLES],
    const int channel_ids[MAX_CHANNELS],
    int num_channels,
    int num_samples,
    RankEntry top3[3]
) {
    if (num_channels > MAX_CHANNELS) num_channels = MAX_CHANNELS;
    if (num_samples > MAX_SAMPLES) num_samples = MAX_SAMPLES;

    int counts[MAX_CHANNELS] = {0};
    int valid[MAX_CHANNELS] = {0};
    bool selected[MAX_CHANNELS] = {false};

    /* Compute valid anomaly counts without modifying telemetry[][] */
    for (int c = 0; c < num_channels; c++) {
        for (int s = 0; s < num_samples; s++) {
            int val = telemetry[c][s];
            if (val == MISSING_SAMPLE || val == UNREPORTED_SAMPLE) {
                continue; /* Ignore sentinels */
            }
            valid[c]++;
            if (val >= ANOMALY_THRESHOLD) {
                counts[c]++;
            }
        }
    }

    int ranks_found = 0;
    for (int rank = 0; rank < 3; rank++) {
        int best_idx = -1;

        for (int c = 0; c < num_channels; c++) {
            /* Exclude already selected or channels with 0 valid samples */
            if (selected[c] || valid[c] == 0) {
                continue;
            }

            if (best_idx == -1) {
                best_idx = c;
            } else {
                /* Primary key: higher anomaly count; Tie-breaker: smaller channel_id */
                if (counts[c] > counts[best_idx] ||
                   (counts[c] == counts[best_idx] && channel_ids[c] < channel_ids[best_idx])) {
                    best_idx = c;
                }
            }
        }

        if (best_idx == -1) {
            break; /* No more eligible channels */
        }

        selected[best_idx] = true;
        top3[ranks_found].channel_id = channel_ids[best_idx];
        top3[ranks_found].anomaly_count = counts[best_idx];
        top3[ranks_found].valid_samples = valid[best_idx];
        ranks_found++;
    }

    return ranks_found;
}

int main(void) {
    int channel_ids[MAX_CHANNELS] = {104, 101, 108, 102};
    int telemetry[MAX_CHANNELS][MAX_SAMPLES] = {
        {80, 82, -1, 60, -2, 76, 50, 40},  /* CH 104: 3 anomalies, 6 valid */
        {90, 85, 88, 70, 65, 60, 55, 50},  /* CH 101: 3 anomalies, 8 valid (wins tie vs 104) */
        {-1, -2, -1, -2, -1, -2, -1, -2},  /* CH 108: 0 valid -> ineligible */
        {95, 92, 91, 89, 77, 60, 50, 40}   /* CH 102: 5 anomalies, 8 valid */
    };

    RankEntry top3[3];
    int count = rank_top_three_channels(telemetry, channel_ids, 4, 8, top3);

    printf("Top %d Channels (Tie Rule: Higher Anomaly Count, then Lower Channel ID):\n", count);
    for (int i = 0; i < count; i++) {
        printf("Rank %d -> Channel ID: %d | Anomalies: %d | Valid Samples: %d\n",
               i + 1, top3[i].channel_id, top3[i].anomaly_count, top3[i].valid_samples);
    }

    return 0;
}
