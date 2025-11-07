#include "sched.h"
#include <linux/sched.h>
#include <linux/list.h>

static inline bool oven_is_rr(const struct task_struct *p)
{
	return p->oven.weight == OVEN_MAX_WEIGHT;
}

static inline u32 oven_head_weight(struct oven_rq *orq)
{
    if (list_empty(&orq->w_q))
        return OVEN_MAX_WEIGHT;
    struct sched_oven_entity *se =
        list_first_entry(&orq->w_q, struct sched_oven_entity, run_list);
    struct task_struct *p = container_of(se, struct task_struct, oven);
    return p->oven.weight;
}

void oven_set_weight(struct task_struct *p, u32 weight)
{
	if (weight < OVEN_MIN_VALID_WEIGHT || weight > OVEN_MAX_WEIGHT)
		weight = OVEN_MAX_WEIGHT;
	p->oven.weight = weight;
}

void init_oven_rq(struct oven_rq *oven_rq)
{
    INIT_LIST_HEAD(&oven_rq->rr_q);
	INIT_LIST_HEAD(&oven_rq->w_q);
    oven_rq->oven_nr_running = 0;
}

static void wq_insert_sorted(struct oven_rq *orq, struct task_struct *p)
{
	struct sched_oven_entity *pos, *se = &p->oven;

	list_for_each_entry(pos, &orq->w_q, run_list) {
		struct task_struct *q = container_of(pos, struct task_struct, oven);
		if (p->oven.weight < q->oven.weight) {
			__list_add(&se->run_list, pos->run_list.prev, &pos->run_list);
			return;
		}
	}
	list_add_tail(&se->run_list, &orq->w_q);
}

static void enqueue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
    struct oven_rq *orq = &rq->oven;
    struct sched_oven_entity *se = &p->oven;

    if (!list_empty(&se->run_list)) {
        WARN_ON_ONCE(1);
        return;
    }

    if (oven_is_rr(p))
		list_add_tail(&se->run_list, &orq->rr_q);
	else
		wq_insert_sorted(orq, p);

    orq->oven_nr_running++;
    add_nr_running(rq, 1);

    if (flags & ENQUEUE_WAKEUP)
        p->oven.time_slice = 1;

    p->se.exec_start = rq_clock_task(rq);

    if (rq->curr) {
		if (rq->curr->sched_class != &oven_sched_class &&
		    rq->curr->sched_class != &rt_sched_class &&
		    rq->curr->sched_class != &dl_sched_class) {
			resched_curr(rq);
		} else if (rq->curr->sched_class == &oven_sched_class) {
			struct task_struct *c = rq->curr;
			if (oven_is_rr(c) && !oven_is_rr(p))
				resched_curr(rq);
			else if (!oven_is_rr(c)){
				u32 minw = oven_head_weight(&rq->oven);
            	if (minw < c->oven.weight)
                	resched_curr(rq);
			}
		}
	}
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

	if (!list_empty(&orq->w_q)) {
		se = list_first_entry(&orq->w_q, struct sched_oven_entity, run_list);
		return container_of(se, struct task_struct, oven);
	}
	if (!list_empty(&orq->rr_q)) {
		se = list_first_entry(&orq->rr_q, struct sched_oven_entity, run_list);
		return container_of(se, struct task_struct, oven);
	}
	return NULL;
}

static void set_next_task_oven(struct rq *rq, struct task_struct *p, bool first)
{
    p->se.exec_start = rq_clock_task(rq);
    if (!p->oven.time_slice)
        p->oven.time_slice = 1;
}

static void yield_task_oven(struct rq *rq)
{
	struct task_struct *curr = rq->curr;
	if (curr && curr->sched_class == &oven_sched_class && oven_is_rr(curr)) {
		if (!list_empty(&curr->oven.run_list))
			list_move_tail(&curr->oven.run_list, &rq->oven.rr_q);
	}
}

static void task_tick_oven(struct rq *rq, struct task_struct *curr, int queued)
{
    if (curr->sched_class != &oven_sched_class)
        return;

    update_curr_common(rq);

	if (oven_is_rr(curr)) {
		if (--curr->oven.time_slice > 0)
			return;
		curr->oven.time_slice = 1;

		if (rq->oven.oven_nr_running > 1 && !list_empty(&curr->oven.run_list)) {
			list_move_tail(&curr->oven.run_list, &rq->oven.rr_q);
			resched_curr(rq);
		}
		return;
	} 

	if (!list_empty(&rq->oven.w_q)) {
        u32 headw = oven_head_weight(&rq->oven);
        if (headw < curr->oven.weight)
            resched_curr(rq);
    }

	curr->oven.time_slice = 1;
	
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
    if (list_empty(&p->oven.run_list))
		return;

	if (oven_is_rr(p)) {
		list_move_tail(&p->oven.run_list, &rq->oven.rr_q);
	} else {
		list_del_init(&p->oven.run_list);
		wq_insert_sorted(&rq->oven, p);
	}
}

static void wakeup_preempt_oven(struct rq *rq, struct task_struct *p, int flags)
{
    if (rq->curr->sched_class != &oven_sched_class) {
		resched_curr(rq);
		return;
	}
	if (oven_is_rr(rq->curr) && !oven_is_rr(p))
		resched_curr(rq);
	else if (!oven_is_rr(rq->curr) && !oven_is_rr(p) &&
	         p->oven.weight < rq->curr->oven.weight)
		resched_curr(rq);
}

static struct task_struct *pick_pushable_oven_task(struct rq *rq, int cpu)
{
	struct oven_rq *orq = &rq->oven;
	
	if (!list_empty(&orq->w_q)) {
		struct sched_oven_entity *pos;
		list_for_each_entry_reverse(pos, &orq->w_q, run_list) {
			struct task_struct *p = container_of(pos, struct task_struct, oven);
			if (task_is_pushable(rq, p, cpu))
				return p;
		}
	}

	if (!list_empty(&orq->rr_q)) {
		struct sched_oven_entity *pos;
		list_for_each_entry(pos, &orq->rr_q, run_list) {
			struct task_struct *p = container_of(pos, struct task_struct, oven);
			if (task_is_pushable(rq, p, cpu))
				return p;
		}
	}

	return NULL;
}

static void pull_oven_task(struct rq *rq)
{
    int this_cpu = rq->cpu, cpu;
	struct task_struct *p;
	struct rq *src_rq;

	if (num_online_cpus() < 2)
		return;

	for_each_online_cpu(cpu) {
		if (cpu == this_cpu)
			continue;

		src_rq = cpu_rq(cpu);
		double_lock_balance(rq, src_rq);

		if (src_rq->oven.oven_nr_running < 2) {
			double_unlock_balance(rq, src_rq);
			continue;
		}

		p = pick_pushable_oven_task(src_rq, this_cpu);
		if (p)
        {
            move_queued_task_locked(src_rq, rq, p);
            resched_curr(rq);
            double_unlock_balance(rq, src_rq);
            break;
        }

		double_unlock_balance(rq, src_rq);
	}
}

static int balance_oven(struct rq *rq, struct task_struct *p, struct rq_flags *rf)
{
    if (!rq->oven.oven_nr_running) {
        rq_unpin_lock(rq, rf);
        pull_oven_task(rq);
        rq_repin_lock(rq, rf);
    }
    return rq->oven.oven_nr_running > 0;
}

#ifdef CONFIG_SMP
static int select_task_rq_oven(struct task_struct *p, int cpu, int flags)
{
	int best = cpu;
	int best_nr = cpu_rq(cpu)->oven.oven_nr_running;

	for_each_cpu(cpu, p->cpus_ptr) {
		int nr = cpu_rq(cpu)->oven.oven_nr_running;
		if (nr < best_nr) {
			best = cpu;
			best_nr = nr;
			if (best_nr == 0)
				break;
		}
	}
	return best;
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
    .balance          = balance_oven,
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

    //.prio_changed        = prio_changed_oven,
    .switched_to         = switched_to_oven,

    //.update_curr         = update_curr_oven,

#ifdef CONFIG_SCHED_CORE
    // .task_is_throttled = task_is_throttled_oven,
#endif

#ifdef CONFIG_UCLAMP_TASK
    .uclamp_enabled      = 1,
#endif
};