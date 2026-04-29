/*
 * ============================================================================
 * COIN CHANGE PROBLEM SOLVER — Dynamic Programming in C
 * ============================================================================
 * Algorithms Implemented:
 *   1. Minimum Coins  — Bottom-up DP, O(n*amount) time, O(amount) space
 *   2. Total Ways     — Bottom-up DP, O(n*amount) time, O(amount) space
 *   3. Greedy         — Greedy heuristic (not always optimal), O(n log n) time
 *
 * Input  (stdin): JSON string  {"coins":[1,5,10],"amount":27,"mode":"min"}
 * Output (stdout): JSON string with results, DP table, chosen coins, timing
 * ============================================================================
 */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define __USE_MINGW_ANSI_STDIO 1 /* make MinGW printf understand %lld */
#include <windows.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#ifdef _WIN32
#include <io.h>
#define IS_TTY() (_isatty(_fileno(stdin)))
#else
#include <unistd.h>
#define IS_TTY() (isatty(fileno(stdin)))
#endif

/* ── Portable high-resolution timer ─────────────────────────────────────── */
/* Returns current time in milliseconds as a double.                         */
static double get_time_ms(void)
{
#ifdef _WIN32
    FILETIME ft;
    ULARGE_INTEGER ui;
    GetSystemTimeAsFileTime(&ft);
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    /* FILETIME ticks are 100-ns intervals since 1601-01-01 */
    return (double)(ui.QuadPart) / 10000.0;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
#endif
}

#define MAX_AMOUNT 100000
#define MAX_COINS 200
#define INF (INT_MAX / 2)

/* ─── Helpers ──────────────────────────────────────────────────────────────── */

/* Simple JSON string extractor (no external lib needed) */
static int parse_int_array(const char *json, const char *key,
                           int *out, int maxn)
{
    char search[64];
    snprintf(search, sizeof search, "\"%s\"", key);
    const char *p = strstr(json, search);
    if (!p)
        return 0;
    p = strchr(p, '[');
    if (!p)
        return 0;
    p++;
    int count = 0;
    while (*p && *p != ']' && count < maxn)
    {
        while (*p == ' ' || *p == ',')
            p++;
        if (*p == ']')
            break;
        if (*p >= '0' && *p <= '9')
        {
            out[count++] = atoi(p);
            while (*p >= '0' && *p <= '9')
                p++;
        }
        else
        {
            p++;
        }
    }
    return count;
}

static int parse_int_value(const char *json, const char *key)
{
    char search[64];
    snprintf(search, sizeof search, "\"%s\"", key);
    const char *p = strstr(json, search);
    if (!p)
        return -1;
    p = strchr(p, ':');
    if (!p)
        return -1;
    p++;
    while (*p == ' ')
        p++;
    return atoi(p);
}

static void parse_string_value(const char *json, const char *key,
                               char *out, int maxlen)
{
    char search[64];
    snprintf(search, sizeof search, "\"%s\"", key);
    const char *p = strstr(json, search);
    if (!p)
    {
        out[0] = 0;
        return;
    }
    p = strchr(p, ':');
    if (!p)
    {
        out[0] = 0;
        return;
    }
    p++;
    while (*p == ' ' || *p == '"')
        p++;
    int i = 0;
    while (*p && *p != '"' && i < maxlen - 1)
        out[i++] = *p++;
    out[i] = 0;
}

/* ─── Greedy (for comparison) ───────────────────────────────────────────────── */

static int greedy_min_coins(int *coins, int n, int amount,
                            int *chosen, int *chosen_count)
{
    /* Validate input */
    if (n <= 0 || amount <= 0)
        return -1;

    /* Sort descending */
    int sorted[MAX_COINS];
    memcpy(sorted, coins, n * sizeof(int));
    for (int i = 0; i < n - 1; i++)
        for (int j = i + 1; j < n; j++)
            if (sorted[j] > sorted[i])
            {
                int t = sorted[i];`
                sorted[i] = sorted[j];
                sorted[j] = t;
            }

    int rem = amount, cnt = 0;
    *chosen_count = 0;
    for (int i = 0; i < n && rem > 0; i++)
    {
        while (rem >= sorted[i] && *chosen_count < MAX_COINS * 1000 - 1)
        {
            chosen[(*chosen_count)++] = sorted[i];
            rem -= sorted[i];
            cnt++;
        }
    }
    return (rem == 0) ? cnt : -1;
}

/* ─── DP: Minimum Coins ─────────────────────────────────────────────────────── */
/*
 * Time  Complexity: O(n * amount)
 * Space Complexity: O(amount) for dp[] + O(amount) for parent[]
 *
 * dp[j] = minimum coins to make amount j
 * Transition: dp[j] = min(dp[j], dp[j - coins[i]] + 1)  for all coin i
 */

static int dp_min_coins(int *coins, int n, int amount,
                        int *chosen, int *chosen_count,
                        int **dp_table_out, int *dp_table_len)
{
    int *dp = malloc((amount + 1) * sizeof(int));
    int *parent = malloc((amount + 1) * sizeof(int));
    if (!dp || !parent)
    {
        free(dp);
        free(parent);
        return -2;
    }

    for (int j = 0; j <= amount; j++)
    {
        dp[j] = INF;
        parent[j] = -1;
    }
    dp[0] = 0;

    for (int i = 0; i < n; i++)
    {
        for (int j = coins[i]; j <= amount; j++)
        {
            if (dp[j - coins[i]] != INF &&
                dp[j - coins[i]] + 1 < dp[j])
            {
                dp[j] = dp[j - coins[i]] + 1;
                parent[j] = coins[i];
            }
        }
    }

    /* Export DP table */
    *dp_table_len = amount + 1;
    *dp_table_out = malloc((amount + 1) * sizeof(int));
    if (*dp_table_out)
        memcpy(*dp_table_out, dp, (amount + 1) * sizeof(int));

    int result = -1;
    *chosen_count = 0;

    if (dp[amount] != INF)
    {
        result = dp[amount];
        int rem = amount;
        while (rem > 0 && parent[rem] != -1 && *chosen_count < MAX_COINS)
        {
            chosen[(*chosen_count)++] = parent[rem];
            rem -= parent[rem];
        }
    }

    free(dp);
    free(parent);
    return result;
}

/* ─── DP: Total Number of Ways ──────────────────────────────────────────────── */
/*
 * Time  Complexity: O(n * amount)
 * Space Complexity: O(amount)
 *
 * dp[j] = number of ways to make amount j (combinations, not permutations)
 * Transition: dp[j] += dp[j - coins[i]]   (outer loop over coins)
 */

static long long dp_total_ways(int *coins, int n, int amount,
                               long long **dp_table_out, int *dp_table_len)
{
    long long *dp = calloc(amount + 1, sizeof(long long));
    if (!dp)
        return -2;
    dp[0] = 1;

    for (int i = 0; i < n; i++)
        for (int j = coins[i]; j <= amount; j++)
            dp[j] += dp[j - coins[i]];

    *dp_table_len = amount + 1;
    *dp_table_out = malloc((amount + 1) * sizeof(long long));
    if (*dp_table_out)
        memcpy(*dp_table_out, dp, (amount + 1) * sizeof(long long));

    long long result = dp[amount];
    free(dp);
    return result;
}

/* ─── JSON Output Builders ──────────────────────────────────────────────────── */

static void print_int_array(const int *a, int n, int cap)
{
    /* Print up to cap elements to keep output size manageable */
    int limit = (n < cap) ? n : cap;
    printf("[");
    for (int i = 0; i < limit; i++)
    {
        printf("%s%d", i ? "," : "", (a[i] == INF) ? -1 : a[i]);
    }
    if (n > cap)
        printf(",...");
    printf("]");
}

static void print_ll_array(const long long *a, int n, int cap)
{
    int limit = (n < cap) ? n : cap;
    printf("[");
    for (int i = 0; i < limit; i++)
        printf("%s%lld", i ? "," : "", a[i]);
    if (n > cap)
        printf(",...");
    printf("]");
}

/* ─── Interactive terminal mode ─────────────────────────────────────────────── */

static void interactive_mode(void)
{
    int coins[MAX_COINS];
    int n, amount;
    char mode[32];

    printf("\n╔══════════════════════════════════════════════╗\n");
    printf("║       COIN CHANGE PROBLEM SOLVER  (DP/C)     ║\n");
    printf("╚══════════════════════════════════════════════╝\n\n");

    /* Number of coins */
    printf(" Enter number of coin denominations (1-%d): ", MAX_COINS);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_COINS)
    {
        fprintf(stderr, "Invalid number of coins.\n");
        return;
    }

    /* Coin values */
    printf(" Enter %d coin value(s) separated by spaces: ", n);
    for (int i = 0; i < n; i++)
    {
        if (scanf("%d", &coins[i]) != 1 || coins[i] <= 0)
        {
            fprintf(stderr, "Invalid coin value.\n");
            return;
        }
    }

    /* Amount */
    printf(" Enter target amount (0-%d): ", MAX_AMOUNT);
    if (scanf("%d", &amount) != 1 || amount < 0 || amount > MAX_AMOUNT)
    {
        fprintf(stderr, "Invalid amount.\n");
        return;
    }

    /* Mode */
    printf(" Select mode:\n");
    printf("   [1] Minimum coins  (min)\n");
    printf("   [2] Total ways     (ways)\n");
    printf("   [3] Both           (both)\n");
    printf(" Your choice (1/2/3): ");
    int choice = 1;
    scanf("%d", &choice);
    if (choice == 2)
        strcpy(mode, "ways");
    else if (choice == 3)
        strcpy(mode, "both");
    else
        strcpy(mode, "min");

    printf("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

    double t0 = get_time_ms();

    /* ── Run DP ── */
    if (strcmp(mode, "min") == 0 || strcmp(mode, "both") == 0)
    {
        int *chosen = malloc(MAX_COINS * 1000 * sizeof(int));
        int chosen_count = 0;
        int *dp_table = NULL;
        int dp_len = 0;
        int result = dp_min_coins(coins, n, amount, chosen, &chosen_count, &dp_table, &dp_len);

        int *g_chosen = malloc(MAX_COINS * 1000 * sizeof(int));
        int g_count = 0;
        int g_result = greedy_min_coins(coins, n, amount, g_chosen, &g_count);

        double elapsed = get_time_ms() - t0;

        printf(" Coins used    : ");
        for (int i = 0; i < chosen_count; i++)
            printf("%s%d", i ? " + " : "", chosen[i]);
        if (chosen_count == 0)
            printf("(none)");
        printf("\n");

        if (result < 0)
            printf(" Min coins (DP): No solution exists\n");
        else
            printf(" Min coins (DP): %d\n", result);

        printf(" Greedy result : %s%d\n",
               (g_result < 0 ? "No solution (" : ""),
               (g_result < 0 ? -1 : g_result));
        if (g_result >= 0 && result >= 0)
        {
            if (g_result == result)
                printf(" Verdict       : Greedy is optimal here!\n");
            else
                printf(" Verdict       : DP saves %d coin(s) vs Greedy\n", g_result - result);
        }

        if (dp_table && dp_len <= 51)
        {
            printf("\n DP Table (dp[0..%d]):\n ", amount);
            for (int i = 0; i <= amount; i++)
                printf("[%2d]%-3d ", i, dp_table[i] == INF ? -1 : dp_table[i]);
            printf("\n");
        }

        printf(" Time          : %.4f ms\n", elapsed);
        free(chosen);
        free(g_chosen);
        free(dp_table);
    }

    if (strcmp(mode, "ways") == 0 || strcmp(mode, "both") == 0)
    {
        long long *dp_table = NULL;
        int dp_len = 0;
        long long result = dp_total_ways(coins, n, amount, &dp_table, &dp_len);
        double elapsed = get_time_ms() - t0;

        printf(" Total ways    : %lld\n", result);

        if (dp_table && dp_len <= 51)
        {
            printf("\n DP Ways Table (dp[0..%d]):\n ", amount);
            for (int i = 0; i <= amount; i++)
                printf("[%2d]%-5lld ", i, dp_table[i]);
            printf("\n");
        }

        printf(" Time          : %.4f ms\n", elapsed);
        free(dp_table);
    }

    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
}

/* ─── main ──────────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[])
{
    /* Command-line: coinchange <coins> <amount> [mode]
       Example: coinchange "1 5 10" 27 min
       Or just:  coinchange (interactive) */
    if (argc > 1)
    {
        int coins[MAX_COINS];
        int n = 0;

        /* Parse coins from argument */
        char coins_str[256];
        strncpy(coins_str, argv[1], sizeof(coins_str) - 1);
        coins_str[sizeof(coins_str) - 1] = 0;

        char *ptr = coins_str;
        while (*ptr && n < MAX_COINS)
        {
            if (*ptr >= '0' && *ptr <= '9')
            {
                coins[n++] = atoi(ptr);
                while (*ptr >= '0' && *ptr <= '9')
                    ptr++;
            }
            else
            {
                ptr++;
            }
        }

        int amount = argc > 2 ? atoi(argv[2]) : 0;
        char mode[32] = "min";
        if (argc > 3)
            strncpy(mode, argv[3], sizeof(mode) - 1);

        if (n <= 0 || amount < 0 || amount > MAX_AMOUNT)
        {
            fprintf(stderr, "Usage: coinchange \"<coins>\" <amount> [min|ways|both]\n");
            fprintf(stderr, "Example: coinchange \"1 5 10\" 27 min\n");
            return 1;
        }

        /* Run solver with formatted terminal output */
        printf("\n╔══════════════════════════════════════════════╗\n");
        printf("║       COIN CHANGE PROBLEM SOLVER  (DP/C)     ║\n");
        printf("╚══════════════════════════════════════════════╝\n\n");

        printf(" Coin values   : ");
        for (int i = 0; i < n; i++)
            printf("%s%d", i ? ", " : "", coins[i]);
        printf("\n Target amount : %d\n Mode          : %s\n\n", amount, mode);
        printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");

        double t0 = get_time_ms();

        if (strcmp(mode, "min") == 0 || strcmp(mode, "both") == 0)
        {
            int *chosen = malloc(MAX_COINS * 1000 * sizeof(int));
            int chosen_count = 0;
            int *dp_table = NULL;
            int dp_len = 0;
            int result = dp_min_coins(coins, n, amount, chosen, &chosen_count, &dp_table, &dp_len);

            int *g_chosen = malloc(MAX_COINS * 1000 * sizeof(int));
            int g_count = 0;
            int g_result = greedy_min_coins(coins, n, amount, g_chosen, &g_count);

            double elapsed = get_time_ms() - t0;

            printf(" Coins used    : ");
            for (int i = 0; i < chosen_count; i++)
                printf("%s%d", i ? " + " : "", chosen[i]);
            if (chosen_count == 0)
                printf("(none)");
            printf("\n");

            if (result < 0)
                printf(" Min coins (DP): No solution exists\n");
            else
                printf(" Min coins (DP): %d\n", result);

            printf(" Greedy result : %s%d\n",
                   (g_result < 0 ? "No solution (" : ""),
                   (g_result < 0 ? -1 : g_result));
            if (g_result >= 0 && result >= 0)
            {
                if (g_result == result)
                    printf(" Verdict       : Greedy is optimal here!\n");
                else
                    printf(" Verdict       : DP saves %d coin(s) vs Greedy\n", g_result - result);
            }

            if (dp_table && dp_len <= 51)
            {
                printf("\n DP Table (dp[0..%d]):\n ", amount);
                for (int i = 0; i <= amount; i++)
                    printf("[%2d]%-3d ", i, dp_table[i] == INF ? -1 : dp_table[i]);
                printf("\n");
            }

            printf(" Time          : %.4f ms\n", elapsed);
            free(chosen);
            free(g_chosen);
            free(dp_table);
        }

        if (strcmp(mode, "ways") == 0 || strcmp(mode, "both") == 0)
        {
            long long *dp_table = NULL;
            int dp_len = 0;
            long long result = dp_total_ways(coins, n, amount, &dp_table, &dp_len);
            double elapsed = get_time_ms() - t0;

            printf(" Total ways    : %lld\n", result);

            if (dp_table && dp_len <= 51)
            {
                printf("\n DP Ways Table (dp[0..%d]):\n ", amount);
                for (int i = 0; i <= amount; i++)
                    printf("[%2d]%-5lld ", i, dp_table[i]);
                printf("\n");
            }

            printf(" Time          : %.4f ms\n", elapsed);
            free(dp_table);
        }

        printf("\n");
        return 0;
    }

    /* Interactive mode if no arguments */
    if (IS_TTY())
    {
        interactive_mode();
        return 0;
    }

    /* Otherwise (piped from Flask/app.py): read JSON from stdin */
    char buf[8192] = {0};
    int ch, idx = 0;
    while ((ch = getchar()) != EOF && idx < (int)sizeof(buf) - 1)
        buf[idx++] = (char)ch;
    buf[idx] = 0;

    /* Parse input */
    int coins[MAX_COINS];
    int n = parse_int_array(buf, "coins", coins, MAX_COINS);
    int amount = parse_int_value(buf, "amount");
    char mode[32];
    parse_string_value(buf, "mode", mode, sizeof mode);

    /* Validate */
    if (n <= 0 || amount < 0 || amount > MAX_AMOUNT)
    {
        printf("{\"error\":\"Invalid input: n=%d, amount=%d\"}\n", n, amount);
        return 1;
    }

    double t0, t1; /* millisecond timestamps */
    t0 = get_time_ms();

    /* ── MODE: min ─────────────────────────────────────────── */
    if (strcmp(mode, "min") == 0)
    {
        int *chosen = malloc(MAX_COINS * 1000 * sizeof(int));
        if (!chosen)
        {
            printf("{\"error\":\"Memory allocation failed\"}");
            return 1;
        }
        int chosen_count = 0;
        int *dp_table = NULL;
        int dp_len = 0;

        int result = dp_min_coins(coins, n, amount,
                                  chosen, &chosen_count,
                                  &dp_table, &dp_len);

        /* Greedy for comparison — heap-allocated to avoid stack overflow */
        int *g_chosen = malloc(MAX_COINS * 1000 * sizeof(int));
        if (!g_chosen)
        {
            printf("{\"error\":\"Memory allocation failed\"}");
            free(chosen);
            free(dp_table);
            return 1;
        }
        int g_count = 0;
        int g_result = greedy_min_coins(coins, n, amount, g_chosen, &g_count);

        t1 = get_time_ms();
        double elapsed_ms = t1 - t0;

        printf("{");
        printf("\"mode\":\"min\",");
        printf("\"amount\":%d,", amount);
        printf("\"n\":%d,", n);
        printf("\"minCoins\":%d,", result);
        printf("\"chosenCoins\":[");
        for (int i = 0; i < chosen_count; i++)
            printf("%s%d", i ? "," : "", chosen[i]);
        printf("],");
        printf("\"greedyCoins\":%d,", g_result);
        printf("\"greedyChosen\":[");
        for (int i = 0; i < g_count; i++)
            printf("%s%d", i ? "," : "", g_chosen[i]);
        printf("],");
        printf("\"dpTable\":");
        if (dp_table)
        {
            print_int_array(dp_table, dp_len, 201);
            free(dp_table);
        }
        else
            printf("[]");
        printf(",");
        printf("\"timeMs\":%.4f,", elapsed_ms);
        printf("\"timeComplexity\":\"O(n * amount)\",");
        printf("\"spaceComplexity\":\"O(amount)\"");
        printf("}\n");
        free(chosen);
        free(g_chosen);
    }
    /* ── MODE: ways ────────────────────────────────────────── */
    else if (strcmp(mode, "ways") == 0)
    {
        long long *dp_table = NULL;
        int dp_len = 0;

        long long result = dp_total_ways(coins, n, amount, &dp_table, &dp_len);

        t1 = get_time_ms();
        double elapsed_ms = t1 - t0;

        printf("{");
        printf("\"mode\":\"ways\",");
        printf("\"amount\":%d,", amount);
        printf("\"n\":%d,", n);
        printf("\"totalWays\":%lld,", result);
        printf("\"dpTable\":");
        if (dp_table)
        {
            print_ll_array(dp_table, dp_len, 201);
            free(dp_table);
        }
        else
            printf("[]");
        printf(",");
        printf("\"timeMs\":%.4f,", elapsed_ms);
        printf("\"timeComplexity\":\"O(n * amount)\",");
        printf("\"spaceComplexity\":\"O(amount)\"");
        printf("}\n");
    }
    /* ── MODE: both ────────────────────────────────────────── */
    else
    {
        int *chosen = malloc(MAX_COINS * 1000 * sizeof(int));
        if (!chosen)
        {
            printf("{\"error\":\"Memory allocation failed\"}");
            return 1;
        }
        int chosen_count = 0;
        int *dp_min_tbl = NULL;
        int dp_min_len = 0;

        int min_result = dp_min_coins(coins, n, amount,
                                      chosen, &chosen_count,
                                      &dp_min_tbl, &dp_min_len);

        long long *dp_ways_tbl = NULL;
        int dp_ways_len = 0;
        long long ways_result = dp_total_ways(coins, n, amount,
                                              &dp_ways_tbl, &dp_ways_len);

        /* Heap-allocated to avoid stack overflow */
        int *g_chosen = malloc(MAX_COINS * 1000 * sizeof(int));
        if (!g_chosen)
        {
            printf("{\"error\":\"Memory allocation failed\"}");
            free(chosen);
            free(dp_min_tbl);
            free(dp_ways_tbl);
            return 1;
        }
        int g_count = 0;
        int g_result = greedy_min_coins(coins, n, amount, g_chosen, &g_count);

        t1 = get_time_ms();
        double elapsed_ms = t1 - t0;

        printf("{");
        printf("\"mode\":\"both\",");
        printf("\"amount\":%d,", amount);
        printf("\"n\":%d,", n);
        printf("\"minCoins\":%d,", min_result);
        printf("\"chosenCoins\":[");
        for (int i = 0; i < chosen_count; i++)
            printf("%s%d", i ? "," : "", chosen[i]);
        printf("],");
        printf("\"totalWays\":%lld,", ways_result);
        printf("\"greedyCoins\":%d,", g_result);
        printf("\"greedyChosen\":[");
        for (int i = 0; i < g_count; i++)
            printf("%s%d", i ? "," : "", g_chosen[i]);
        printf("],");
        printf("\"dpMinTable\":");
        if (dp_min_tbl)
        {
            print_int_array(dp_min_tbl, dp_min_len, 201);
            free(dp_min_tbl);
        }
        else
            printf("[]");
        printf(",\"dpWaysTable\":");
        if (dp_ways_tbl)
        {
            print_ll_array(dp_ways_tbl, dp_ways_len, 201);
            free(dp_ways_tbl);
        }
        else
            printf("[]");
        printf(",");
        printf("\"timeMs\":%.4f,", elapsed_ms);
        printf("\"timeComplexity\":\"O(n * amount)\",");
        printf("\"spaceComplexity\":\"O(amount)\"");
        printf("}\n");
        free(chosen);
        free(g_chosen);
    }

    return 0;
}
