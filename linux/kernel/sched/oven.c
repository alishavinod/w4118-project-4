#include "sched.h"
#include <linux/sched.h>
#include <linux/list.h>

void init_oven_rq(struct oven_rq *oven_rq)
{
	pr_info("OVEN: 1 Initialized oven_rq\n");
	INIT_LIST_HEAD(&oven_rq->queue);
	oven_rq->oven_nr_running = 0;
	pr_info("OVEN: 2 Initialized oven_rq\n");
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

	pr_debug("OVEN: update_curr_oven pid=%d delta=%llu\n", curr->pid, delta_exec);
}

static void enqueue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
	if (!rq) {
		pr_err("OVEN: enqueue rq is NULL\n");
		return;
	}
	if (!p) {
		pr_err("OVEN: enqueue p is NULL\n");
		return;
	}

	struct oven_rq *oven_rq = &rq->oven;
	struct sched_oven_entity *oven_se = &p->oven;

	if (!oven_rq) {
		pr_err("OVEN: rq->oven is NULL\n");
		return;
	}

	p->se.exec_start = rq_clock_task(rq);

	pr_info("OVEN: enqueue_task_oven START - pid=%d, exec_start=%llu\n",
        p->pid, (unsigned long long)p->se.exec_start);

	list_add_tail(&oven_se->run_list, &oven_rq->queue);
	oven_rq->oven_nr_running++;
	add_nr_running(rq, 1);

	pr_info("OVEN: enqueue_task_oven DONE - pid=%d, nr_running=%d\n",
        p->pid, oven_rq->oven_nr_running);
}

static bool dequeue_task_oven(struct rq *rq, struct task_struct *p, int flags)
{
	update_curr_oven(rq);

	struct oven_rq *oven_rq = &rq->oven;
	struct sched_oven_entity *oven_se = &p->oven;

	if (list_empty(&oven_se->run_list)) {
		pr_warn("OVEN: WARNING: dequeue_task_oven called but run_list already empty for pid=%d\n", p->pid);
		return false;
	}

	list_del_init(&oven_se->run_list);
	oven_rq->oven_nr_running--;
	sub_nr_running(rq, 1);

	pr_info("OVEN: Dequeued task %d, nr_running=%u\n", p->pid, oven_rq->oven_nr_running);
	return true;
}

static struct task_struct *pick_next_task_oven(struct rq *rq, struct task_struct *prev)
{
	struct oven_rq *oven_rq = &rq->oven;
	if (list_empty(&oven_rq->queue)) {
		pr_info("OVEN: pick_next_task_oven - queue empty\n");
		return NULL;
	}

	struct sched_oven_entity *oven_se =
		list_first_entry(&oven_rq->queue, struct sched_oven_entity, run_list);
	return container_of(oven_se, struct task_struct, oven);
}

static void yield_task_oven(struct rq *rq)
{
	pr_info("OVEN: yield_task_oven\n");
}

static void task_tick_oven(struct rq *rq, struct task_struct *curr, int queued)
{
	update_curr_oven(rq);

}


static void prio_changed_oven(struct rq *rq, struct task_struct *p, int oldprio)
{
	
}

static void put_prev_task_oven(struct rq *rq, struct task_struct *prev, struct task_struct *next)
{
	update_curr_oven(rq);
	pr_info("OVEN: put_prev_task_oven - pid=%d\n", prev->pid);
}

static void switched_to_oven(struct rq *rq, struct task_struct *p)
{
	pr_info("OVEN: 1 switched_to_oven ENTRY for pid=%d\n", p->pid);
	enqueue_task_oven(rq, p, 0);
	pr_info("OVEN: 2 switched_to_oven - pid=%d\n", p->pid);
}

DEFINE_SCHED_CLASS(oven) = {
    .enqueue_task        = enqueue_task_oven,
	.dequeue_task		= dequeue_task_oven,
    .yield_task         = yield_task_oven,
	.pick_next_task		= pick_next_task_oven,
	.task_tick			= task_tick_oven,
	.prio_changed		= prio_changed_oven,
	.put_prev_task   = put_prev_task_oven, 
	.switched_to     = switched_to_oven,  
	.update_curr		= update_curr_oven,
};