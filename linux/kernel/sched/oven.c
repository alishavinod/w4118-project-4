#include "sched.h"
#include <linux/sched.h>
#include <linux/list.h>

void init_oven_rq(struct oven_rq *oven_rq)
{
    INIT_LIST_HEAD(&oven_rq->queue);
    oven_rq->oven_nr_running = 0;
    pr_info("OVEN: Initialized oven_rq\n");
}

static void update_curr_oven(struct rq *rq)
{
    struct task_struct *curr = rq->curr;
    u64 now, delta_exec;

    if (curr->sched_class != &oven_sched_class)
        return;

    now = rq_clock_task(rq);
    delta_exec = now - curr->se.exec_start;

    if (unlikely((s64)delta_exec <= 0))
        return;

    curr->se.exec_start = now;
    curr->se.sum_exec_runtime += delta_exec;
    cpuacct_charge(curr, delta_exec);

    pr_debug("OVEN: update_curr_oven pid=%d delta=%llu\n",
             curr->pid, delta_exec);
}

static void enqueue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
    struct oven_rq *oven_rq = &rq->oven;
    struct sched_oven_entity *oven_se = &p->oven;

    if (list_empty(&oven_se->run_list))
        INIT_LIST_HEAD(&oven_se->run_list);

    list_add_tail(&oven_se->run_list, &oven_rq->queue);
    oven_rq->oven_nr_running++;

    if (flags & ENQUEUE_WAKEUP)
        p->oven.time_slice = 1;
    p->se.exec_start = rq_clock_task(rq);

    pr_info("OVEN: enqueue pid=%d flags=0x%x nr_running=%u\n",
            p->pid, flags, oven_rq->oven_nr_running);
}


static bool dequeue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
    struct oven_rq *oven_rq = &rq->oven;
    struct sched_oven_entity *oven_se = &p->oven;

    update_curr_oven(rq);

    if (list_empty(&oven_se->run_list)) {
        pr_info("OVEN: dequeue_task_oven: pid=%d not on rq flags=0x%x\n", p->pid, flags);
        return false;
    }

    list_del_init(&oven_se->run_list);
    oven_rq->oven_nr_running--;
    p->oven.time_slice = 0;

    pr_info("OVEN: dequeue pid=%d flags=0x%x nr_running=%u\n",
            p->pid, flags, oven_rq->oven_nr_running);
    return true;
}

static struct task_struct *pick_task_oven(struct rq *rq)
{
    struct oven_rq *oven_rq = &rq->oven;
    struct sched_oven_entity *oven_se;
    struct task_struct *p;

    if (list_empty(&oven_rq->queue))
        return NULL;

    oven_se = list_first_entry(&oven_rq->queue,
                               struct sched_oven_entity,
                               run_list);
    p = container_of(oven_se, struct task_struct, oven);
    p->se.exec_start = rq_clock_task(rq);
    return p;
}

static void set_next_task_oven(struct rq *rq,
                               struct task_struct *p,
                               bool first)
{
    p->se.exec_start = rq_clock_task(rq);
    p->oven.time_slice = 1;
    pr_info("OVEN: set_next_task_oven next pid=%d first=%d\n",
            p->pid, first ? 1 : 0);

}

static void yield_task_oven(struct rq *rq)
{
	pr_info("OVEN: yield_task_oven\n");
}

static void task_tick_oven(struct rq *rq,
                           struct task_struct *curr,
                           int queued)
{
    struct oven_rq *oven_rq = &rq->oven;

    update_curr_oven(rq);
    
    if (curr->sched_class != &oven_sched_class)
        return;

    if (--curr->oven.time_slice > 0)
        return;

    curr->oven.time_slice = 1;

    if (oven_rq->oven_nr_running > 1) {
        if (!list_empty(&curr->oven.run_list))
            list_move_tail(&curr->oven.run_list, &oven_rq->queue);

        pr_info("OVEN: Time slice expired, pid=%d (rotating)\n",
                curr->pid);

        resched_curr(rq);
    } else {
        pr_info("OVEN: Time slice expired, pid=%d (solo)\n",
                 curr->pid);
    }
}

static void prio_changed_oven(struct rq *rq, struct task_struct *p, int oldprio)
{
	
}


static void put_prev_task_oven(struct rq *rq,
                               struct task_struct *prev,
                               struct task_struct *next)
{
    if (prev->sched_class != &oven_sched_class)
        return;

    update_curr_oven(rq);

    pr_debug("OVEN: put_prev_task_oven prev=%d next=%d\n",
             prev->pid,
             next ? next->pid : -1);
}

static void switched_to_oven(struct rq *rq, struct task_struct *p)
{
    if (list_empty(&p->oven.run_list))
        INIT_LIST_HEAD(&p->oven.run_list);
    p->oven.time_slice = 1;
    pr_info("OVEN: switched_to_oven pid=%d curr=%d\n",
            p->pid,
            rq->curr ? rq->curr->pid : -1);

    if (task_current(rq, p)) {
        p->se.exec_start = rq_clock_task(rq);
        p->oven.time_slice = 1;
        resched_curr(rq);
        return;
    }

    if (task_on_rq_queued(p))
        resched_curr(rq);
}

static void task_woken_oven(struct rq *rq, struct task_struct *p)
{
    if (!list_empty(&p->oven.run_list))
        list_move_tail(&p->oven.run_list, &rq->oven.queue);
    pr_info("OVEN: task_woken pid=%d\n", p->pid);
}

static void wakeup_preempt_oven(struct rq *rq, struct task_struct *p, int flags)
{
    if (rq->curr->sched_class != &oven_sched_class)
        resched_curr(rq);

    pr_info("OVEN: wakeup_preempt_oven new=%d curr=%d\n", p->pid, rq->curr->pid);
}

#ifdef CONFIG_SMP
static int select_task_rq_oven(struct task_struct *p, int cpu, int flags)
{
    return task_cpu(p);
}
#endif

DEFINE_SCHED_CLASS(oven) = {

    .enqueue_task        = enqueue_task_oven,
    .dequeue_task        = dequeue_task_oven,
    .yield_task          = yield_task_oven,

    .wakeup_preempt   = wakeup_preempt_oven,

    .pick_task           = pick_task_oven,
    .put_prev_task       = put_prev_task_oven,
    .set_next_task       = set_next_task_oven,

#ifdef CONFIG_SMP
    // .balance          = balance_oven,
    .select_task_rq   = select_task_rq_oven,
    .set_cpus_allowed    = set_cpus_allowed_common,
    // .rq_online        = rq_online_oven,
    // .rq_offline       = rq_offline_oven,
    // .switched_from    = switched_from_oven,
    // .find_lock_rq     = find_lock_lowest_rq,  
#endif

    .task_tick           = task_tick_oven,
    .task_woken       = task_woken_oven,
    // .get_rr_interval  = get_rr_interval_oven,

    .prio_changed        = prio_changed_oven,
    .switched_to         = switched_to_oven,

    .update_curr         = update_curr_oven,

#ifdef CONFIG_SCHED_CORE
    // .task_is_throttled = task_is_throttled_oven,
#endif

#ifdef CONFIG_UCLAMP_TASK
    .uclamp_enabled      = 1,
#endif
};