#include "sched.h"
#include <linux/sched.h>
#include <linux/list.h>

void init_oven_rq(struct oven_rq *oven_rq)
{
    INIT_LIST_HEAD(&oven_rq->queue);
    oven_rq->oven_nr_running = 0;
}

static void enqueue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
    struct oven_rq *orq = &rq->oven;
    struct sched_oven_entity *se = &p->oven;

    if (!list_empty(&se->run_list)) {
        WARN_ON_ONCE(1);
        return;
    }

    list_add_tail(&se->run_list, &orq->queue);
    orq->oven_nr_running++;
    add_nr_running(rq, 1);

    if (flags & ENQUEUE_WAKEUP)
        p->oven.time_slice = 1;

    p->se.exec_start = rq_clock_task(rq);
}

static bool dequeue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
    struct oven_rq *orq = &rq->oven;
    struct sched_oven_entity *se = &p->oven;

    if (list_empty(&se->run_list))
        return false;

    list_del_init(&se->run_list);
    orq->oven_nr_running--;
    sub_nr_running(rq, 1);
    p->oven.time_slice = 0;
    return true;
}

static struct task_struct *pick_task_oven(struct rq *rq)
{
    struct oven_rq *orq = &rq->oven;
    struct sched_oven_entity *se;

    if (list_empty(&orq->queue))
        return NULL;

    se = list_first_entry(&orq->queue, struct sched_oven_entity, run_list);
    return container_of(se, struct task_struct, oven);
}

static void set_next_task_oven(struct rq *rq, struct task_struct *p, bool first)
{
    p->se.exec_start = rq_clock_task(rq);
    if (!p->oven.time_slice)
        p->oven.time_slice = 1;
}

static void yield_task_oven(struct rq *rq)
{

}

static void task_tick_oven(struct rq *rq, struct task_struct *curr, int queued)
{
    if (curr->sched_class != &oven_sched_class)
        return;

    update_curr_common(rq);

    if (--curr->oven.time_slice > 0)
        return;

    curr->oven.time_slice = 1;

    if (rq->oven.oven_nr_running > 1 && !list_empty(&curr->oven.run_list)) {
        list_move_tail(&curr->oven.run_list, &rq->oven.queue);
        resched_curr(rq);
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
    update_curr_common(rq);
}

static void switched_to_oven(struct rq *rq, struct task_struct *p)
{
    if (task_current(rq, p)) {
        p->se.exec_start = rq_clock_task(rq);
        p->oven.time_slice = 1;
        return;
    }
    if (task_on_rq_queued(p))
        resched_curr(rq);
}

static void task_woken_oven(struct rq *rq, struct task_struct *p)
{
    if (!list_empty(&p->oven.run_list))
        list_move_tail(&p->oven.run_list, &rq->oven.queue);
}

static void wakeup_preempt_oven(struct rq *rq, struct task_struct *p, int flags)
{
    
}

#ifdef CONFIG_SMP
static int select_task_rq_oven(struct task_struct *p, int cpu, int flags)
{
    if (cpumask_test_cpu(cpu, p->cpus_ptr))
        return cpu;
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

    //.update_curr         = update_curr_oven,

#ifdef CONFIG_SCHED_CORE
    // .task_is_throttled = task_is_throttled_oven,
#endif

#ifdef CONFIG_UCLAMP_TASK
    .uclamp_enabled      = 1,
#endif
};