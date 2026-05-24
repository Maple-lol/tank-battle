#include <stdio.h>
#include <string.h>

typedef enum {
    STATE_INIT,
    STATE_MISF,
    STATE_STOPMISF,
    STATE_COUNT
} State;

typedef enum {
    EVENT_START_MISF,    // init -> Misf
    EVENT_STOP_MISF,     // Misf -> StopMisf
    EVENT_RESET,         // StopMisf -> init
    EVENT_ABORT,         // Misf -> init
    EVENT_COUNT
} Event;

static const char *state_names[STATE_COUNT] = {
    [STATE_INIT]     = "init",
    [STATE_MISF]     = "Misf",
    [STATE_STOPMISF] = "Stopmisf",
};

typedef struct {
    State next_state;
    void (*action)(void);
} Transition;

// --- 状态转移表 ---
// state_transitions[current_state][event] = transition
static Transition state_table[STATE_COUNT][EVENT_COUNT];

// --- action 函数 ---
static void on_enter_misf(void)     { printf("  -> action: 进入 Misf 状态\n"); }
static void on_enter_stopmisf(void) { printf("  -> action: 进入 Stopmisf 状态\n"); }
static void on_enter_init(void)     { printf("  -> action: 回到 init 状态\n"); }
static void no_action(void)         { /* 空动作 */ }

static void init_state_table(void)
{
    // 全部初始化为不变不动作
    for (int s = 0; s < STATE_COUNT; s++) {
        for (int e = 0; e < EVENT_COUNT; e++) {
            state_table[s][e] = (Transition){ s, no_action };
        }
    }

    // init --EVENT_START_MISF--> Misf
    state_table[STATE_INIT][EVENT_START_MISF] =
        (Transition){ STATE_MISF, on_enter_misf };

    // Misf --EVENT_STOP_MISF--> Stopmisf
    state_table[STATE_MISF][EVENT_STOP_MISF] =
        (Transition){ STATE_STOPMISF, on_enter_stopmisf };

    // Stopmisf --EVENT_RESET--> init
    state_table[STATE_STOPMISF][EVENT_RESET] =
        (Transition){ STATE_INIT, on_enter_init };

    // Misf --EVENT_ABORT--> init (直接回到 init)
    state_table[STATE_MISF][EVENT_ABORT] =
        (Transition){ STATE_INIT, on_enter_init };
}

static State dispatch(State current, Event event)
{
    Transition t = state_table[current][event];
    if (t.action) t.action();
    return t.next_state;
}

static const char *event_name(Event e)
{
    static const char *names[] = {
        [EVENT_START_MISF] = "START_MISF",
        [EVENT_STOP_MISF]  = "STOP_MISF",
        [EVENT_RESET]      = "RESET",
        [EVENT_ABORT]      = "ABORT",
    };
    return names[e];
}

int main(void)
{
    init_state_table();

    State current = STATE_INIT;
    printf("初始状态: %s\n\n", state_names[current]);

    // 走一次完整路径: init -> Misf -> Stopmisf -> init
    printf("[事件: %s]\n", event_name(EVENT_START_MISF));
    current = dispatch(current, EVENT_START_MISF);
    printf("当前状态: %s\n\n", state_names[current]);

    printf("[事件: %s]\n", event_name(EVENT_STOP_MISF));
    current = dispatch(current, EVENT_STOP_MISF);
    printf("当前状态: %s\n\n", state_names[current]);

    printf("[事件: %s]\n", event_name(EVENT_RESET));
    current = dispatch(current, EVENT_RESET);
    printf("当前状态: %s\n\n", state_names[current]);

    // 再演示 abort 路径: init -> Misf -(abort)-> init
    printf("[事件: %s]\n", event_name(EVENT_START_MISF));
    current = dispatch(current, EVENT_START_MISF);
    printf("当前状态: %s\n\n", state_names[current]);

    printf("[事件: %s]\n", event_name(EVENT_ABORT));
    current = dispatch(current, EVENT_ABORT);
    printf("当前状态: %s\n\n", state_names[current]);

    // 无效事件: init 下不允许 STOP_MISF
    printf("[事件: %s] (无效转移)\n", event_name(EVENT_STOP_MISF));
    current = dispatch(current, EVENT_STOP_MISF);
    printf("当前状态: %s (保持不变)\n", state_names[current]);

    return 0;
}
