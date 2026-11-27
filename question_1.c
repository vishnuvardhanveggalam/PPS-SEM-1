/*
 * Question 1: Select prime-numbered acquisition cycles between two inclusive limits
 * without exceeding a strict on-board test budget (max 1000 candidate divisor tests).
 * Excludes a reserved/forbidden prime identifier without altering primality logic.
 * Enforces: A candidate beyond the upper limit is unacceptable.
 */

#include <stdio.h>
#include <stdbool.h>
#include <limits.h>

typedef struct {
    int chosen_prime;
    int tests_used;
    int candidates_checked;
    int excluded_hits;
    bool budget_exhausted;
    bool found;
} AuditResult;

/* Pure primality test that counts candidate divisor tests against the budget */
bool is_prime_budgeted(int n, int *tests_used, int max_tests, bool *budget_exhausted) {
    if (n <= 1) return false;
    if (n == 2 || n == 3) return true;

    if (*tests_used >= max_tests) {
        *budget_exhausted = true;
        return false;
    }
    (*tests_used)++;
    if (n % 2 == 0) return false;

    for (int d = 3; d <= n / d; d += 2) {
        if (*tests_used >= max_tests) {
            *budget_exhausted = true;
            return false;
        }
        (*tests_used)++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

AuditResult select_acquisition_cycle(int lo, int hi, int forbidden_id) {
    AuditResult res = { -1, 0, 0, 0, false, false };
    const int MAX_DIVISOR_TESTS = 1000;

    if (lo > hi) {
        return res;
    }

    int start = (lo < 2) ? 2 : lo;

    for (int candidate = start; candidate <= hi; candidate++) {
        /* Strictly enforce upper bound */
        if (candidate > hi) {
            break;
        }

        res.candidates_checked++;
        bool prime = is_prime_budgeted(candidate, &res.tests_used, MAX_DIVISOR_TESTS, &res.budget_exhausted);

        if (res.budget_exhausted) {
            break;
        }

        if (prime) {
            if (candidate == forbidden_id) {
                /* Excluded without changing mathematical primality */
                res.excluded_hits++;
            } else {
                res.chosen_prime = candidate;
                res.found = true;
                break;
            }
        }

        if (candidate == INT_MAX) break; /* Prevent signed overflow */
    }

    return res;
}

int main(void) {
    int lo = 10, hi = 30, forbidden = 11;
    AuditResult audit = select_acquisition_cycle(lo, hi, forbidden);

    if (audit.found) {
        printf("Selected Prime Cycle: %d\n", audit.chosen_prime);
    } else {
        printf("No admissible prime found within [%d, %d].\n", lo, hi);
    }
    printf("Provenance -> Divisor Tests Used: %d, Candidates Checked: %d, Forbidden Primes Skipped: %d, Budget Exhausted: %s\n",
           audit.tests_used, audit.candidates_checked, audit.excluded_hits,
           audit.budget_exhausted ? "YES" : "NO");

    return 0;
}
